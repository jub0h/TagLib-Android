#include "formats/mp4/mp4_chapters.h"

#include <algorithm>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "common/error_codes.h"
#include "common/native_failure.h"
#include "mp4/mp4atom.h"
#include "mp4/mp4chapter.h"
#include "mp4/mp4qtchapterlist.h"

namespace taglib_android::internal {
namespace {

constexpr jint kNero = 0;
constexpr jint kQuickTime = 1;
constexpr jint kAbsent = 0;
constexpr jint kPresent = 1;
constexpr jint kMalformed = 2;
constexpr uint64_t kNeroMaximumChapters = 255U;
constexpr uint64_t kNeroMaximumTitleBytes = 255U;
constexpr uint64_t kQuickTimeMaximumTitleBytes = 65535U;
constexpr uint64_t kQuickTimeSampleOverheadBytes = 14U;

struct ChapterTrackLocation {
    TagLib::MP4::Atom *audioTrack = nullptr;
    TagLib::MP4::Atom *chapterTrack = nullptr;
    bool referencePresent = false;
    bool malformed = false;
};

struct QuickTimeSampleTable {
    uint32_t timescale = 0U;
    uint32_t sampleCount = 0U;
    std::vector<uint32_t> sampleSizes;
    std::vector<uint64_t> sampleOffsets;
};

bool validSystem(jint system) {
    return system == kNero || system == kQuickTime;
}

void requireSystem(jint system, const char *operation) {
    if (!validSystem(system)) {
        throw NativeFailure(kInvalidArgument, operation,
                "The MP4 chapter system must be NERO or QUICKTIME.");
    }
}

bool readBytes(
        TagLib::File &file,
        TagLib::offset_t offset,
        uint64_t size,
        uint64_t maximum,
        const char *operation,
        TagLib::ByteVector *result
) {
    if (result == nullptr || offset < 0 || size > maximum
            || size > static_cast<uint64_t>(std::numeric_limits<unsigned int>::max())) {
        throw NativeFailure(kResourceLimit, operation,
                "The MP4 chapter data exceeds the configured metadata budget.", 0,
                "maxMetadataBytes", static_cast<jlong>(size),
                static_cast<jlong>(maximum));
    }
    const TagLib::offset_t fileLength = file.length();
    if (fileLength < 0 || offset > fileLength
            || size > static_cast<uint64_t>(fileLength - offset)) {
        return false;
    }
    file.seek(offset);
    *result = file.readBlock(static_cast<unsigned int>(size));
    return static_cast<uint64_t>(result->size()) == size;
}

bool validateAtomHeader(
        TagLib::File &file,
        const TagLib::MP4::Atom *atom,
        const TagLib::ByteVector &expectedName,
        const char *operation
) {
    if (atom == nullptr || atom->offset() < 0 || atom->length() < 8
            || atom->length() > std::numeric_limits<unsigned int>::max()
            || atom->offset() > std::numeric_limits<TagLib::offset_t>::max()
                    - atom->length()) {
        return false;
    }
    const uint64_t fileLength = file.length() < 0
            ? 0U : static_cast<uint64_t>(file.length());
    if (static_cast<uint64_t>(atom->offset()) > fileLength
            || static_cast<uint64_t>(atom->length())
                    > fileLength - static_cast<uint64_t>(atom->offset())) {
        return false;
    }
    TagLib::ByteVector header;
    return readBytes(file, atom->offset(), 8U, 8U, operation, &header)
            && header.size() == 8U
            && header.mid(4, 4) == expectedName
            && header.mid(4, 4) == atom->name()
            && header.toUInt() == static_cast<unsigned int>(atom->length());
}

bool readAtomBody(
        TagLib::File &file,
        const TagLib::MP4::Atom *atom,
        uint64_t maximum,
        const char *operation,
        TagLib::ByteVector *body
) {
    if (atom == nullptr || atom->length() < 8
            || !validateAtomHeader(file, atom, atom->name(), operation)) return false;
    const uint64_t bodySize = static_cast<uint64_t>(atom->length() - 8);
    return readBytes(file, atom->offset() + 8, bodySize, maximum, operation, body);
}

bool validateNeroMutationLocation(
        TagLib::File &file,
        const TagLib::MP4::Atoms &atoms,
        const char *operation
) {
    TagLib::MP4::Atom *moov = atoms.find("moov");
    size_t moovCount = 0U;
    for (const auto *rootAtom : atoms.atoms()) {
        if (rootAtom != nullptr && rootAtom->name() == "moov") ++moovCount;
    }
    if (moovCount != 1U
            || !validateAtomHeader(file, moov, TagLib::ByteVector("moov", 4), operation)) {
        return false;
    }
    const TagLib::MP4::AtomList userDataAtoms = moov->findall("udta");
    const TagLib::MP4::AtomList chapterAtoms = moov->findall("chpl", true);
    if (userDataAtoms.size() > 1U || chapterAtoms.size() > 1U) return false;
    TagLib::MP4::Atom *udta = userDataAtoms.isEmpty() ? nullptr : userDataAtoms.front();
    if (udta == nullptr) return chapterAtoms.isEmpty();
    if (!validateAtomHeader(file, udta, TagLib::ByteVector("udta", 4), operation)) return false;
    TagLib::MP4::Atom *chpl = udta->find("chpl");
    if (chapterAtoms.isEmpty()) return chpl == nullptr;
    if (chpl == nullptr || chpl != chapterAtoms.front()) return false;
    return validateAtomHeader(file, chpl, TagLib::ByteVector("chpl", 4), operation);
}

std::optional<int64_t> movieDurationMillis(
        TagLib::File &file,
        const TagLib::MP4::Atoms &atoms,
        uint64_t maxMetadataBytes,
        const char *operation
) {
    TagLib::MP4::Atom *moov = atoms.find("moov");
    TagLib::MP4::Atom *mvhd = moov == nullptr ? nullptr : moov->find("mvhd");
    if (mvhd == nullptr || mvhd->length() < 8
            || static_cast<uint64_t>(mvhd->length() - 8) > maxMetadataBytes) {
        return std::nullopt;
    }
    TagLib::ByteVector body;
    if (!readAtomBody(file, mvhd, maxMetadataBytes, operation, &body) || body.size() < 16U) {
        return std::nullopt;
    }
    const auto version = static_cast<unsigned char>(body[0]);
    uint64_t timescale = 0U;
    uint64_t duration = 0U;
    if (version == 0U && body.size() >= 20U) {
        timescale = body.toUInt(12U);
        duration = body.toUInt(16U);
    } else if (version == 1U && body.size() >= 32U) {
        timescale = body.toUInt(20U);
        const int64_t signedDuration = body.toLongLong(24U);
        if (signedDuration < 0) return std::nullopt;
        duration = static_cast<uint64_t>(signedDuration);
    } else {
        return std::nullopt;
    }
    if (timescale == 0U || duration == 0U) return std::nullopt;
    const uint64_t wholeUnits = duration / timescale;
    const uint64_t remainder = duration % timescale;
    const uint64_t maximum = static_cast<uint64_t>(std::numeric_limits<int64_t>::max());
    if (wholeUnits > maximum / 1000U) return std::nullopt;
    const uint64_t wholeMillis = wholeUnits * 1000U;
    const uint64_t fractionalMillis = (remainder * 1000U + timescale / 2U) / timescale;
    if (wholeMillis > maximum - fractionalMillis) return std::nullopt;
    const uint64_t millis = wholeMillis + fractionalMillis;
    if (millis == 0U) return std::nullopt;
    return static_cast<int64_t>(millis);
}


bool movieDurationFitsQuickTimeWriter(
        TagLib::File &file,
        const TagLib::MP4::Atoms &atoms,
        uint64_t maxMetadataBytes,
        const char *operation
) {
    TagLib::MP4::Atom *moov = atoms.find("moov");
    TagLib::MP4::Atom *mvhd = moov == nullptr ? nullptr : moov->find("mvhd");
    TagLib::ByteVector body;
    if (!readAtomBody(file, mvhd, maxMetadataBytes, operation, &body) || body.isEmpty()) {
        return false;
    }
    const auto version = static_cast<unsigned char>(body[0]);
    if (version == 0U) {
        return body.size() >= 20U && body.toUInt(12U) != 0U && body.toUInt(16U) != 0U;
    }
    if (version == 1U && body.size() >= 32U) {
        const int64_t duration = body.toLongLong(24U);
        return body.toUInt(20U) != 0U && duration > 0
                && static_cast<uint64_t>(duration) <= std::numeric_limits<uint32_t>::max();
    }
    return false;
}

bool readTrackId(
        TagLib::File &file,
        TagLib::MP4::Atom *track,
        uint32_t *trackId,
        uint64_t maxMetadataBytes,
        const char *operation
) {
    TagLib::MP4::Atom *tkhd = track == nullptr ? nullptr : track->find("tkhd");
    TagLib::ByteVector body;
    if (!readAtomBody(file, tkhd, maxMetadataBytes, operation, &body) || body.size() < 16U) {
        return false;
    }
    const auto version = static_cast<unsigned char>(body[0]);
    const unsigned int idOffset = version == 1U ? 20U : 12U;
    if ((version != 0U && version != 1U) || body.size() < idOffset + 4U) return false;
    *trackId = body.toUInt(idOffset);
    return *trackId != 0U;
}

bool isTrackHandler(
        TagLib::File &file,
        TagLib::MP4::Atom *track,
        const char *handlerType,
        uint64_t maxMetadataBytes,
        const char *operation
) {
    TagLib::MP4::Atom *hdlr = track == nullptr ? nullptr : track->find("mdia", "hdlr");
    TagLib::ByteVector body;
    return readAtomBody(file, hdlr, maxMetadataBytes, operation, &body)
            && body.size() >= 12U && body.mid(8, 4) == handlerType;
}

ChapterTrackLocation locateQuickTimeChapterTrack(
        TagLib::File &file,
        const TagLib::MP4::Atoms &atoms,
        uint64_t maxMetadataBytes,
        const char *operation
) {
    ChapterTrackLocation result;
    TagLib::MP4::Atom *moov = atoms.find("moov");
    size_t moovCount = 0U;
    for (const auto *rootAtom : atoms.atoms()) {
        if (rootAtom != nullptr && rootAtom->name() == "moov") ++moovCount;
    }
    if (moovCount != 1U
            || !validateAtomHeader(file, moov, TagLib::ByteVector("moov", 4), operation)) {
        result.malformed = true;
        return result;
    }
    const TagLib::MP4::AtomList tracks = moov->findall("trak");
    uint32_t audioTrackId = 0U;
    for (const auto &track : tracks) {
        if (isTrackHandler(file, track, "soun", maxMetadataBytes, operation)
                && readTrackId(file, track, &audioTrackId, maxMetadataBytes, operation)) {
            result.audioTrack = track;
            break;
        }
    }
    if (result.audioTrack == nullptr) return result;
    TagLib::ByteVector audioTrackHeader;
    if (result.audioTrack->offset() < 0 || result.audioTrack->length() < 8
            || !readBytes(file, result.audioTrack->offset(), 8U, 8U,
                    operation, &audioTrackHeader)
            || audioTrackHeader.mid(4, 4) != "trak"
            || result.audioTrack->length() > std::numeric_limits<unsigned int>::max()
            || audioTrackHeader.toUInt() != static_cast<unsigned int>(result.audioTrack->length())) {
        result.malformed = true;
        return result;
    }

    uint32_t chapterTrackId = 0U;
    uint32_t trefCount = 0U;
    for (const auto &child : result.audioTrack->children()) {
        if (child->name() != "tref") continue;
        if (++trefCount > 1U) {
            result.malformed = true;
            return result;
        }
        if (!validateAtomHeader(file, child, TagLib::ByteVector("tref", 4), operation)) {
            result.malformed = true;
            return result;
        }
        const uint64_t trefEnd = static_cast<uint64_t>(child->offset() + child->length());
        uint64_t cursor = static_cast<uint64_t>(child->offset() + 8);
        while (cursor < trefEnd) {
            if (trefEnd - cursor < 8U) {
                result.malformed = true;
                return result;
            }
            TagLib::ByteVector header;
            if (!readBytes(file, static_cast<TagLib::offset_t>(cursor), 8U, 8U,
                    operation, &header)) {
                result.malformed = true;
                return result;
            }
            const uint32_t boxSize = header.toUInt();
            if (boxSize < 8U || static_cast<uint64_t>(boxSize) > trefEnd - cursor) {
                result.malformed = true;
                return result;
            }
            if (header.mid(4, 4) == "chap") {
                // TagLib 2.3.2 resolves the first track ID only. Refuse lists or
                // duplicate references rather than silently selecting one.
                if (result.referencePresent || boxSize != 12U) {
                    result.malformed = true;
                    return result;
                }
                result.referencePresent = true;
                TagLib::ByteVector trackIdBytes;
                if (!readBytes(file, static_cast<TagLib::offset_t>(cursor + 8U), 4U,
                        4U, operation, &trackIdBytes)) {
                    result.malformed = true;
                    return result;
                }
                chapterTrackId = trackIdBytes.toUInt();
                if (chapterTrackId == 0U) {
                    result.malformed = true;
                    return result;
                }
            }
            cursor += boxSize;
        }
    }

    if (result.referencePresent) {
        for (const auto &candidate : tracks) {
            uint32_t candidateId = 0U;
            if (!readTrackId(file, candidate, &candidateId, maxMetadataBytes, operation)
                    || candidateId != chapterTrackId) {
                continue;
            }
            if (result.chapterTrack != nullptr) {
                result.malformed = true;
                result.chapterTrack = nullptr;
                return result;
            }
            TagLib::ByteVector chapterTrackHeader;
            if (!isTrackHandler(file, candidate, "text", maxMetadataBytes, operation)
                    || candidate->offset() < 0 || candidate->length() < 8
                    || candidate->length() > std::numeric_limits<unsigned int>::max()
                    || !readBytes(file, candidate->offset(), 8U, 8U,
                            operation, &chapterTrackHeader)
                    || chapterTrackHeader.mid(4, 4) != "trak"
                    || chapterTrackHeader.toUInt() != static_cast<unsigned int>(candidate->length())) {
                result.malformed = true;
                return result;
            }
            result.chapterTrack = candidate;
        }
        if (result.chapterTrack == nullptr) result.malformed = true;
    }
    (void) audioTrackId;
    return result;
}

bool readBoundedTable(
        TagLib::File &file,
        const TagLib::MP4::Atom *atom,
        uint64_t maximum,
        uint64_t *totalBytes,
        const char *operation,
        TagLib::ByteVector *body
) {
    if (atom == nullptr || atom->length() < 8) return false;
    const uint64_t size = static_cast<uint64_t>(atom->length() - 8);
    if (size > maximum || *totalBytes > maximum - size) {
        throw NativeFailure(kResourceLimit, operation,
                "The QuickTime chapter sample tables exceed maxMetadataBytes.", 0,
                "maxMetadataBytes", static_cast<jlong>(*totalBytes + size),
                static_cast<jlong>(maximum));
    }
    if (!readAtomBody(file, atom, maximum, operation, body)) return false;
    *totalBytes += size;
    return true;
}

bool validateChunkOffsetTables(
        TagLib::File &file,
        const TagLib::MP4::Atoms &atoms,
        uint64_t maxMetadataBytes,
        uint64_t maxTextFields,
        const char *operation
) {
    const TagLib::MP4::Atom *moov = atoms.find("moov");
    if (file.length() <= 0 || moov == nullptr
            || !validateAtomHeader(file, moov, TagLib::ByteVector("moov", 4), operation)) {
        return false;
    }
    size_t moovCount = 0U;
    for (const auto *rootAtom : atoms.atoms()) {
        if (rootAtom != nullptr && rootAtom->name() == "moov") ++moovCount;
    }
    if (moovCount != 1U) return false;
    uint64_t totalBytes = 0U;
    uint64_t totalEntries = 0U;
    const auto validateTables = [&](const TagLib::MP4::AtomList &tables,
                                    uint64_t entryWidth) -> bool {
        for (const auto *atom : tables) {
            if (atom == nullptr || atom->length() < 16) return false;
            const uint64_t bodySize = static_cast<uint64_t>(atom->length() - 8);
            if (bodySize > maxMetadataBytes || totalBytes > maxMetadataBytes - bodySize) {
                throw NativeFailure(kResourceLimit, operation,
                        "MP4 chunk-offset tables exceed maxMetadataBytes.", 0,
                        "maxMetadataBytes", static_cast<jlong>(totalBytes + bodySize),
                        static_cast<jlong>(maxMetadataBytes));
            }
            TagLib::ByteVector body;
            if (!readAtomBody(file, atom, maxMetadataBytes, operation, &body)
                    || body.size() < 8U) return false;
            const uint32_t count = body.toUInt(4U);
            if (static_cast<uint64_t>(count) > maxTextFields
                    || totalEntries > maxTextFields - static_cast<uint64_t>(count)) {
                throw NativeFailure(kResourceLimit, operation,
                        "MP4 chunk-offset entry count exceeds maxTextFields.", 0,
                        "maxTextFields", static_cast<jlong>(totalEntries + count),
                        static_cast<jlong>(maxTextFields));
            }
            const uint64_t required = 8U + static_cast<uint64_t>(count) * entryWidth;
            if (static_cast<uint64_t>(body.size()) != required) return false;
            for (uint32_t index = 0; index < count; ++index) {
                uint64_t offset = 0U;
                if (entryWidth == 4U) {
                    offset = body.toUInt(8U + index * 4U);
                } else {
                    const int64_t signedOffset = body.toLongLong(8U + index * 8U);
                    if (signedOffset < 0) return false;
                    offset = static_cast<uint64_t>(signedOffset);
                }
                if (offset >= static_cast<uint64_t>(file.length())) return false;
            }
            totalBytes += bodySize;
            totalEntries += count;
        }
        return true;
    };

    if (!validateTables(moov->findall("stco", true), 4U)
            || !validateTables(moov->findall("co64", true), 8U)) {
        return false;
    }

    // TagLib's chapter writers update stco/co64 and a limited tfhd layout, but
    // do not rewrite every fragmented-MP4 trun data_offset. Reject fragmented
    // files for chapter mutations rather than risk leaving media offsets stale.
    for (const auto *rootAtom : atoms.atoms()) {
        if (rootAtom != nullptr && rootAtom->name() == "moof") return false;
    }
    return true;
}

bool validateQuickTimeSampleTable(
        TagLib::File &file,
        TagLib::MP4::Atom *chapterTrack,
        uint64_t maxMetadataBytes,
        uint64_t maxTextFieldBytes,
        uint64_t maxTextFields,
        QuickTimeSampleTable *table,
        const char *operation,
        bool validateTextSamples = true
) {
    if (table == nullptr || file.length() <= 0) return false;
    uint64_t totalTableBytes = 0U;
    TagLib::MP4::Atom *stbl = chapterTrack == nullptr
            ? nullptr : chapterTrack->find("mdia", "minf", "stbl");
    if (stbl == nullptr) return false;

    if (stbl->findall("stts").size() != 1U
            || stbl->findall("stsz").size() != 1U
            || stbl->findall("stsc").size() != 1U
            || stbl->findall("stco").size() != 1U
            || !stbl->findall("co64").isEmpty()) {
        return false;
    }

    TagLib::ByteVector stts;
    TagLib::ByteVector stsz;
    TagLib::ByteVector stsc;
    TagLib::ByteVector stco;
    if (!readBoundedTable(file, stbl->find("stts"), maxMetadataBytes,
                &totalTableBytes, operation, &stts)
            || !readBoundedTable(file, stbl->find("stsz"), maxMetadataBytes,
                &totalTableBytes, operation, &stsz)
            || !readBoundedTable(file, stbl->find("stsc"), maxMetadataBytes,
                &totalTableBytes, operation, &stsc)
            || !readBoundedTable(file, stbl->find("stco"), maxMetadataBytes,
                &totalTableBytes, operation, &stco)) {
        return false;
    }

    const TagLib::MP4::Atom *mdhd = chapterTrack->find("mdia", "mdhd");
    TagLib::ByteVector mediaHeader;
    if (!readAtomBody(file, mdhd, maxMetadataBytes, operation, &mediaHeader)
            || mediaHeader.size() < 20U) return false;
    const auto mdhdVersion = static_cast<unsigned char>(mediaHeader[0]);
    if (mdhdVersion == 0U && mediaHeader.size() >= 24U) {
        table->timescale = mediaHeader.toUInt(12U);
    } else if (mdhdVersion == 1U && mediaHeader.size() >= 32U) {
        table->timescale = mediaHeader.toUInt(20U);
    } else {
        return false;
    }
    if (table->timescale == 0U) return false;

    if (stts.size() < 8U || stsz.size() < 12U || stsc.size() < 8U || stco.size() < 8U) {
        return false;
    }
    const uint32_t sttsCount = stts.toUInt(4U);
    const uint32_t defaultSampleSize = stsz.toUInt(4U);
    const uint32_t sampleCount = stsz.toUInt(8U);
    const uint32_t stscCount = stsc.toUInt(4U);
    const uint32_t chunkCount = stco.toUInt(4U);
    if (sampleCount == 0U || sttsCount == 0U || stscCount == 0U || chunkCount == 0U) {
        return false;
    }
    // TagLib inserts one leading empty sample when the first user chapter
    // starts after zero. That storage marker is not a public chapter entry.
    const uint64_t maximumStoredSamples = maxTextFields == std::numeric_limits<uint64_t>::max()
            ? maxTextFields : maxTextFields + 1U;
    if (static_cast<uint64_t>(sampleCount) > maximumStoredSamples
            || static_cast<uint64_t>(sttsCount) > maxTextFields
            || static_cast<uint64_t>(stscCount) > maxTextFields
            || static_cast<uint64_t>(chunkCount) > maxTextFields) {
        const uint64_t measured = std::max({static_cast<uint64_t>(sampleCount),
                static_cast<uint64_t>(sttsCount), static_cast<uint64_t>(stscCount),
                static_cast<uint64_t>(chunkCount)});
        throw NativeFailure(kResourceLimit, operation,
                "The QuickTime chapter sample tables exceed maxTextFields.", 0,
                "maxTextFields", static_cast<jlong>(measured),
                static_cast<jlong>(maximumStoredSamples));
    }
    if (static_cast<uint64_t>(stts.size()) != 8U + static_cast<uint64_t>(sttsCount) * 8U
            || static_cast<uint64_t>(stsc.size()) != 8U + static_cast<uint64_t>(stscCount) * 12U
            || static_cast<uint64_t>(stco.size()) != 8U + static_cast<uint64_t>(chunkCount) * 4U) {
        return false;
    }
    const uint64_t expectedStszSize = defaultSampleSize == 0U
            ? 12U + static_cast<uint64_t>(sampleCount) * 4U : 12U;
    if (static_cast<uint64_t>(stsz.size()) != expectedStszSize) return false;

    table->sampleCount = sampleCount;
    table->sampleSizes.reserve(sampleCount);
    uint64_t totalSampleBytes = 0U;
    for (uint32_t index = 0; index < sampleCount; ++index) {
        const uint32_t size = defaultSampleSize != 0U
                ? defaultSampleSize : stsz.toUInt(12U + index * 4U);
        if (size < 2U || static_cast<uint64_t>(size)
                > maxTextFieldBytes + kQuickTimeSampleOverheadBytes) {
            if (static_cast<uint64_t>(size) > maxTextFieldBytes + kQuickTimeSampleOverheadBytes) {
                throw NativeFailure(kResourceLimit, operation,
                        "A QuickTime chapter text sample exceeds maxTextFieldBytes.", 0,
                        "maxTextFieldBytes", static_cast<jlong>(size),
                        static_cast<jlong>(maxTextFieldBytes));
            }
            return false;
        }
        if (static_cast<uint64_t>(size) > maxMetadataBytes
                || totalSampleBytes > maxMetadataBytes - static_cast<uint64_t>(size)) {
            throw NativeFailure(kResourceLimit, operation,
                    "The QuickTime chapter samples exceed maxMetadataBytes.", 0,
                    "maxMetadataBytes", static_cast<jlong>(totalSampleBytes + size),
                    static_cast<jlong>(maxMetadataBytes));
        }
        totalSampleBytes += size;
        table->sampleSizes.push_back(size);
    }
    if (totalSampleBytes > maxMetadataBytes
            || totalTableBytes > maxMetadataBytes - totalSampleBytes) {
        throw NativeFailure(kResourceLimit, operation,
                "The QuickTime chapter tables and samples exceed maxMetadataBytes.", 0,
                "maxMetadataBytes", static_cast<jlong>(totalTableBytes + totalSampleBytes),
                static_cast<jlong>(maxMetadataBytes));
    }

    uint64_t timedSamples = 0U;
    uint64_t accumulatedDuration = 0U;
    for (uint32_t index = 0; index < sttsCount; ++index) {
        const uint32_t sampleRun = stts.toUInt(8U + index * 8U);
        const uint32_t delta = stts.toUInt(12U + index * 8U);
        if (sampleRun == 0U || timedSamples > std::numeric_limits<uint64_t>::max() - sampleRun
                || accumulatedDuration > std::numeric_limits<uint64_t>::max()
                        - static_cast<uint64_t>(sampleRun) * delta) {
            return false;
        }
        timedSamples += sampleRun;
        accumulatedDuration += static_cast<uint64_t>(sampleRun) * delta;
    }
    if (timedSamples != sampleCount) return false;
    const uint64_t maximumMillis = static_cast<uint64_t>(std::numeric_limits<int64_t>::max());
    const uint64_t wholeTimeUnits = accumulatedDuration / table->timescale;
    const uint64_t remainingTimeUnits = accumulatedDuration % table->timescale;
    if (wholeTimeUnits > maximumMillis / 1000U) return false;
    const uint64_t wholeMillis = wholeTimeUnits * 1000U;
    const uint64_t fractionalMillis =
            (remainingTimeUnits * 1000U + table->timescale / 2U) / table->timescale;
    if (wholeMillis > maximumMillis - fractionalMillis) return false;

    struct StscEntry {
        uint32_t firstChunk;
        uint32_t samplesPerChunk;
    };
    std::vector<StscEntry> stscEntries;
    stscEntries.reserve(stscCount);
    for (uint32_t index = 0; index < stscCount; ++index) {
        const uint32_t offset = 8U + index * 12U;
        const uint32_t firstChunk = stsc.toUInt(offset);
        const uint32_t samplesPerChunk = stsc.toUInt(offset + 4U);
        const uint32_t descriptionIndex = stsc.toUInt(offset + 8U);
        if (firstChunk == 0U || samplesPerChunk == 0U || descriptionIndex == 0U
                || (index == 0U && firstChunk != 1U)
                || (index > 0U && firstChunk <= stscEntries.back().firstChunk)) {
            return false;
        }
        stscEntries.push_back({firstChunk, samplesPerChunk});
    }
    if (stscEntries.back().firstChunk > chunkCount) return false;

    std::vector<uint32_t> chunkOffsets;
    chunkOffsets.reserve(chunkCount);
    for (uint32_t index = 0; index < chunkCount; ++index) {
        chunkOffsets.push_back(stco.toUInt(8U + index * 4U));
    }
    table->sampleOffsets.reserve(sampleCount);
    uint32_t sampleIndex = 0U;
    size_t stscIndex = 0U;
    for (uint32_t chunkIndex = 0; chunkIndex < chunkCount; ++chunkIndex) {
        const uint32_t chunkNumber = chunkIndex + 1U;
        while (stscIndex + 1U < stscEntries.size()
                && stscEntries[stscIndex + 1U].firstChunk <= chunkNumber) {
            ++stscIndex;
        }
        const uint32_t samplesInChunk = stscEntries[stscIndex].samplesPerChunk;
        if (sampleIndex >= sampleCount) break;
        const uint32_t countInChunk = std::min(samplesInChunk, sampleCount - sampleIndex);
        uint64_t offset = chunkOffsets[chunkIndex];
        for (uint32_t sample = 0; sample < countInChunk; ++sample) {
            if (offset > static_cast<uint64_t>(file.length())
                    || table->sampleSizes[sampleIndex] > static_cast<uint64_t>(file.length()) - offset
                    || offset > std::numeric_limits<uint32_t>::max()) {
                return false;
            }
            table->sampleOffsets.push_back(offset);
            offset += table->sampleSizes[sampleIndex];
            ++sampleIndex;
        }
    }
    if (sampleIndex != sampleCount) return false;

    TagLib::MP4::Atoms atoms(&file);
    const TagLib::MP4::Atom *chapterMdat = nullptr;
    for (uint32_t index = 0; index < sampleCount; ++index) {
        const uint64_t offset = table->sampleOffsets[index];
        const uint32_t sampleSize = table->sampleSizes[index];
        if (index + 1U < sampleCount) {
            const uint64_t nextOffset = table->sampleOffsets[index + 1U];
            if (nextOffset <= offset || sampleSize > nextOffset - offset) return false;
        }

        const TagLib::MP4::Atom *containingMdat = nullptr;
        for (const auto *rootAtom : atoms.atoms()) {
            if (rootAtom == nullptr || rootAtom->name() != "mdat"
                    || rootAtom->offset() < 0 || rootAtom->length() < 8) {
                continue;
            }
            const uint64_t dataStart = static_cast<uint64_t>(rootAtom->offset()) + 8U;
            const uint64_t atomEnd = static_cast<uint64_t>(rootAtom->offset())
                    + static_cast<uint64_t>(rootAtom->length());
            if (offset >= dataStart && offset <= atomEnd
                    && static_cast<uint64_t>(sampleSize) <= atomEnd - offset) {
                TagLib::ByteVector mdatHeader;
                if (!readBytes(file, rootAtom->offset(), 8U, 8U,
                        operation, &mdatHeader)
                        || mdatHeader.mid(4, 4) != "mdat"
                        || mdatHeader.toUInt() != static_cast<unsigned int>(rootAtom->length())) {
                    return false;
                }
                containingMdat = rootAtom;
                break;
            }
        }
        if (containingMdat == nullptr
                || (chapterMdat != nullptr && containingMdat != chapterMdat)) {
            return false;
        }
        chapterMdat = containingMdat;

        if (validateTextSamples) {
            TagLib::ByteVector textLengthBytes;
            if (!readBytes(file, static_cast<TagLib::offset_t>(offset), 2U, 2U,
                    operation, &textLengthBytes)) return false;
            const uint32_t textLength = textLengthBytes.toUShort();
            if (textLength > maxTextFieldBytes) {
                throw NativeFailure(kResourceLimit, operation,
                        "A QuickTime chapter title exceeds maxTextFieldBytes.", 0,
                        "maxTextFieldBytes", static_cast<jlong>(textLength),
                        static_cast<jlong>(maxTextFieldBytes));
            }
            if (textLength + 2U > sampleSize) return false;
        }
    }
    return chapterMdat != nullptr;
}

NativeMp4ChapterListRecord malformedRecord(jint system) {
    NativeMp4ChapterListRecord result;
    result.system = system;
    result.state = kMalformed;
    return result;
}

NativeMp4ChapterListRecord absentRecord(jint system) {
    NativeMp4ChapterListRecord result;
    result.system = system;
    result.state = kAbsent;
    return result;
}

void assignDurations(
        NativeMp4ChapterListRecord *result,
        const std::optional<int64_t> &movieDuration
) {
    if (result == nullptr) return;
    for (size_t index = 0; index + 1U < result->chapters.size(); ++index) {
        const int64_t current = result->chapters[index].startTimeMillis;
        const int64_t next = result->chapters[index + 1U].startTimeMillis;
        if (next > current) result->chapters[index].durationMillis = next - current;
    }
    if (!result->chapters.empty() && movieDuration.has_value()) {
        const int64_t start = result->chapters.back().startTimeMillis;
        if (*movieDuration > start) {
            result->chapters.back().durationMillis = *movieDuration - start;
        }
    }
}

bool validateChapterOrder(const std::vector<int64_t> &starts) {
    for (size_t index = 0; index < starts.size(); ++index) {
        if (starts[index] < 0 || (index > 0U && starts[index] <= starts[index - 1U])) {
            return false;
        }
    }
    return true;
}

void forceClearNero(TagLib::MP4::File &file) {
    TagLib::MP4::ChapterList marker;
    marker.append(TagLib::MP4::Chapter(TagLib::String(), 0));
    file.setNeroChapters(marker);
    file.setNeroChapters(TagLib::MP4::ChapterList());
}

void forceClearQuickTime(TagLib::MP4::File &file) {
    TagLib::MP4::ChapterList marker;
    marker.append(TagLib::MP4::Chapter(TagLib::String(), 0));
    file.setQtChapters(marker);
    file.setQtChapters(TagLib::MP4::ChapterList());
}

} // namespace

void deriveMp4ChapterDurations(
        TagLib::MP4::File &file,
        NativeMp4ChapterListRecord *result,
        uint64_t maxMetadataBytes
) {
    if (result == nullptr) return;
    TagLib::MP4::Atoms atoms(&file);
    const auto duration = movieDurationMillis(
            file, atoms, maxMetadataBytes, "mp4Chapters");
    assignDurations(result, duration);
}

NativeMp4ChapterListRecord readMp4Chapters(
        TagLib::MP4::File &file,
        jint system,
        uint64_t maxMetadataBytes,
        uint64_t maxTextFieldBytes,
        uint64_t maxTextFields
) {
    requireSystem(system, "mp4Chapters");
    TagLib::MP4::Atoms atoms(&file);
    const auto duration = movieDurationMillis(file, atoms, maxMetadataBytes, "mp4Chapters");
    if (system == kNero) {
        TagLib::MP4::Atom *moov = atoms.find("moov");
        if (moov == nullptr) return absentRecord(system);
        if (!validateNeroMutationLocation(file, atoms, "mp4Chapters")) {
            return malformedRecord(system);
        }
        const TagLib::MP4::Atom *chpl = atoms.find("moov", "udta", "chpl");
        if (chpl == nullptr) return absentRecord(system);
        TagLib::ByteVector payload;
        if (chpl->length() < 8
                || !readAtomBody(file, chpl, maxMetadataBytes, "mp4Chapters", &payload)) {
            return malformedRecord(system);
        }
        if (payload.size() < 5U) return malformedRecord(system);
        const unsigned int version = static_cast<unsigned char>(payload[0]);
        if (version > 1U) return malformedRecord(system);
        const unsigned int countOffset = version == 0U ? 4U : 8U;
        if (payload.size() <= countOffset) return malformedRecord(system);
        const uint32_t count = static_cast<unsigned char>(payload[countOffset]);
        if (static_cast<uint64_t>(count) > maxTextFields) {
            throw NativeFailure(kResourceLimit, "mp4Chapters",
                    "The Nero chapter count exceeds maxTextFields.", 0,
                    "maxTextFields", static_cast<jlong>(count),
                    static_cast<jlong>(maxTextFields));
        }
        uint64_t position = countOffset + 1U;
        uint64_t totalTitleBytes = 0U;
        std::vector<int64_t> starts;
        NativeMp4ChapterListRecord result;
        result.system = system;
        result.state = kPresent;
        result.chapters.reserve(count);
        starts.reserve(count);
        for (uint32_t index = 0; index < count; ++index) {
            if (position > payload.size() || payload.size() - position < 9U) {
                return malformedRecord(system);
            }
            const int64_t time100ns = payload.toLongLong(static_cast<unsigned int>(position));
            position += 8U;
            if (time100ns < 0) return malformedRecord(system);
            const uint32_t titleLength = static_cast<unsigned char>(payload[position++]);
            if (titleLength > maxTextFieldBytes) {
                throw NativeFailure(kResourceLimit, "mp4Chapters",
                        "A Nero chapter title exceeds maxTextFieldBytes.", 0,
                        "maxTextFieldBytes", static_cast<jlong>(titleLength),
                        static_cast<jlong>(maxTextFieldBytes));
            }
            if (payload.size() - position < titleLength
                    || static_cast<uint64_t>(titleLength) > maxMetadataBytes
                    || totalTitleBytes > maxMetadataBytes - static_cast<uint64_t>(titleLength)) {
                return malformedRecord(system);
            }
            totalTitleBytes += titleLength;
            const TagLib::String title(payload.mid(static_cast<unsigned int>(position), titleLength),
                    TagLib::String::UTF8);
            position += titleLength;
            if (title.to8Bit(true).find('\0') != std::string::npos) {
                return malformedRecord(system);
            }
            const int64_t startMillis = time100ns / 10000LL;
            if (!starts.empty() && startMillis <= starts.back()) return malformedRecord(system);
            starts.push_back(startMillis);
            result.chapters.push_back({title.to8Bit(true), startMillis, -1});
        }
        if (position != payload.size()) return malformedRecord(system);
        assignDurations(&result, duration);
        return result;
    }

    ChapterTrackLocation location = locateQuickTimeChapterTrack(
            file, atoms, maxMetadataBytes, "mp4Chapters");
    if (location.malformed) return malformedRecord(system);
    if (!location.referencePresent) return absentRecord(system);
    if (location.chapterTrack == nullptr) return malformedRecord(system);

    QuickTimeSampleTable sampleTable;
    if (!validateQuickTimeSampleTable(file, location.chapterTrack, maxMetadataBytes,
            maxTextFieldBytes, maxTextFields, &sampleTable, "mp4Chapters")) {
        return malformedRecord(system);
    }
    TagLib::MP4::QtChapterList reader;
    if (!reader.read(&file)) return malformedRecord(system);
    const TagLib::MP4::ChapterList parsed = reader.chapters();
    if (static_cast<uint64_t>(parsed.size()) > maxTextFields) {
        throw NativeFailure(kResourceLimit, "mp4Chapters",
                "The QuickTime chapter count exceeds maxTextFields.", 0,
                "maxTextFields", static_cast<jlong>(parsed.size()),
                static_cast<jlong>(maxTextFields));
    }
    if (parsed.size() != sampleTable.sampleCount
            && !(sampleTable.sampleCount > 1U
                && parsed.size() == sampleTable.sampleCount - 1U)) {
        return malformedRecord(system);
    }
    NativeMp4ChapterListRecord result;
    result.system = system;
    result.state = kPresent;
    result.chapters.reserve(parsed.size());
    int64_t previousStart = -1;
    uint64_t totalTitleBytes = 0U;
    for (const auto &chapter : parsed) {
        const int64_t start = chapter.startTime();
        const std::string title = chapter.title().to8Bit(true);
        if (start < 0 || (previousStart >= 0 && start <= previousStart)) {
            return malformedRecord(system);
        }
        if (static_cast<uint64_t>(title.size()) > maxTextFieldBytes) {
            throw NativeFailure(kResourceLimit, "mp4Chapters",
                    "A QuickTime chapter title exceeds maxTextFieldBytes.", 0,
                    "maxTextFieldBytes", static_cast<jlong>(title.size()),
                    static_cast<jlong>(maxTextFieldBytes));
        }
        if (title.find('\0') != std::string::npos
                || static_cast<uint64_t>(title.size()) > maxMetadataBytes
                || totalTitleBytes > maxMetadataBytes - static_cast<uint64_t>(title.size())) {
            return malformedRecord(system);
        }
        totalTitleBytes += title.size();
        result.chapters.push_back({title, start, -1});
        previousStart = start;
    }
    assignDurations(&result, duration);
    return result;
}

void stageMp4Chapters(
        TagLib::MP4::File &file,
        jint system,
        const std::vector<std::string> &titles,
        const std::vector<int64_t> &startTimesMillis,
        uint64_t maxMetadataBytes,
        uint64_t maxTextFieldBytes,
        uint64_t maxTextFields,
        bool *mutationStarted
) {
    if (mutationStarted != nullptr) *mutationStarted = false;
    requireSystem(system, "setMp4Chapters");
    if (titles.size() != startTimesMillis.size()) {
        throw NativeFailure(kInvalidArgument, "setMp4Chapters",
                "MP4 chapter title and start-time counts do not match.");
    }
    if (static_cast<uint64_t>(titles.size()) > maxTextFields) {
        throw NativeFailure(kResourceLimit, "setMp4Chapters",
                "The MP4 chapter count exceeds maxTextFields.", 0,
                "maxTextFields", static_cast<jlong>(titles.size()),
                static_cast<jlong>(maxTextFields));
    }
    if (system == kNero && static_cast<uint64_t>(titles.size()) > kNeroMaximumChapters) {
        throw NativeFailure(kInvalidArgument, "setMp4Chapters",
                "Nero chapter lists cannot contain more than 255 chapters.");
    }
    if (!validateChapterOrder(startTimesMillis)) {
        throw NativeFailure(kInvalidArgument, "setMp4Chapters",
                "MP4 chapter start times must be non-negative and strictly increasing.");
    }

    const uint64_t titleLimit = system == kNero
            ? kNeroMaximumTitleBytes : kQuickTimeMaximumTitleBytes;
    uint64_t totalBytes = 0U;
    TagLib::MP4::ChapterList nativeChapters;
    for (size_t index = 0; index < titles.size(); ++index) {
        const std::string &title = titles[index];
        const uint64_t titleBytes = static_cast<uint64_t>(title.size());
        if (title.find('\0') != std::string::npos) {
            throw NativeFailure(kInvalidArgument, "setMp4Chapters",
                    "MP4 chapter titles must not contain NUL.");
        }
        if (titleBytes > titleLimit || titleBytes > maxTextFieldBytes) {
            throw NativeFailure(kResourceLimit, "setMp4Chapters",
                    "An MP4 chapter title exceeds the selected chapter system or maxTextFieldBytes limit.",
                    0, "maxTextFieldBytes", static_cast<jlong>(titleBytes),
                    static_cast<jlong>(std::min(titleLimit, maxTextFieldBytes)));
        }
        const uint64_t additionalBytes = titleBytes + (system == kNero ? 9U : kQuickTimeSampleOverheadBytes);
        if (additionalBytes > maxMetadataBytes
                || totalBytes > maxMetadataBytes - additionalBytes) {
            throw NativeFailure(kResourceLimit, "setMp4Chapters",
                    "The MP4 chapter data exceeds maxMetadataBytes.", 0,
                    "maxMetadataBytes", static_cast<jlong>(totalBytes + additionalBytes),
                    static_cast<jlong>(maxMetadataBytes));
        }
        totalBytes += additionalBytes;
        if (system == kNero
                && startTimesMillis[index] > std::numeric_limits<int64_t>::max() / 10000LL) {
            throw NativeFailure(kInvalidArgument, "setMp4Chapters",
                    "A Nero chapter start time cannot be represented in 100-nanosecond units.");
        }
        if (system == kQuickTime
                && static_cast<uint64_t>(startTimesMillis[index])
                        > std::numeric_limits<uint32_t>::max()) {
            throw NativeFailure(kInvalidArgument, "setMp4Chapters",
                    "A QuickTime chapter start time exceeds the 32-bit millisecond time scale.");
        }
        nativeChapters.append(TagLib::MP4::Chapter(
                TagLib::String(title, TagLib::String::UTF8), startTimesMillis[index]));
    }

    if (titles.empty()) {
        (void) removeMp4Chapters(file, system, maxMetadataBytes, maxTextFieldBytes,
                maxTextFields, mutationStarted);
        return;
    }

    TagLib::MP4::Atoms atoms(&file);
    if (!validateChunkOffsetTables(file, atoms, maxMetadataBytes, maxTextFields,
            "setMp4Chapters")) {
        throw NativeFailure(kSaveRejected, "setMp4Chapters",
                "The MP4 chunk-offset tables are malformed and cannot be updated safely.");
    }
    if (system == kNero && !validateNeroMutationLocation(file, atoms, "setMp4Chapters")) {
        throw NativeFailure(kSaveRejected, "setMp4Chapters",
                "The Nero chapter atom or its parent structure cannot be located safely.");
    }
    if (system == kQuickTime) {
        const ChapterTrackLocation chapterLocation = locateQuickTimeChapterTrack(
                file, atoms, maxMetadataBytes, "setMp4Chapters");
        if (chapterLocation.malformed || chapterLocation.audioTrack == nullptr
                || (chapterLocation.referencePresent && chapterLocation.chapterTrack == nullptr)) {
            throw NativeFailure(kSaveRejected, "setMp4Chapters",
                    "The QuickTime audio/reference structure cannot be located safely for replacement.");
        }
        if (chapterLocation.referencePresent) {
            QuickTimeSampleTable existingTable;
            if (!validateQuickTimeSampleTable(file, chapterLocation.chapterTrack,
                    maxMetadataBytes, maxTextFieldBytes, maxTextFields,
                    &existingTable, "setMp4Chapters", false)) {
                throw NativeFailure(kSaveRejected, "setMp4Chapters",
                        "The existing QuickTime chapter sample tables or media offsets cannot be removed safely.");
            }
        }
        const auto duration = movieDurationMillis(file, atoms, maxMetadataBytes,
                "setMp4Chapters");
        if (!duration.has_value() || *duration <= 0
                || static_cast<uint64_t>(*duration) > std::numeric_limits<uint32_t>::max()
                || !movieDurationFitsQuickTimeWriter(file, atoms, maxMetadataBytes,
                        "setMp4Chapters")) {
            throw NativeFailure(kSaveRejected, "setMp4Chapters",
                    "QuickTime chapters require a known movie duration representable in the 32-bit millisecond time scale.");
        }
        if (startTimesMillis.back() >= *duration) {
            throw NativeFailure(kInvalidArgument, "setMp4Chapters",
                    "Every QuickTime chapter must start before the end of the movie.");
        }
    }

    if (mutationStarted != nullptr) *mutationStarted = true;
    if (system == kNero) {
        file.setNeroChapters(nativeChapters);
    } else {
        file.setQtChapters(nativeChapters);
    }
}

bool removeMp4Chapters(
        TagLib::MP4::File &file,
        jint system,
        uint64_t maxMetadataBytes,
        uint64_t maxTextFieldBytes,
        uint64_t maxTextFields,
        bool *mutationStarted
) {
    if (mutationStarted != nullptr) *mutationStarted = false;
    requireSystem(system, "removeMp4Chapters");
    TagLib::MP4::Atoms atoms(&file);
    if (!validateChunkOffsetTables(file, atoms, maxMetadataBytes, maxTextFields,
            "removeMp4Chapters")) {
        throw NativeFailure(kSaveRejected, "removeMp4Chapters",
                "The MP4 chunk-offset tables are malformed and cannot be updated safely.");
    }
    if (system == kNero && !validateNeroMutationLocation(file, atoms, "removeMp4Chapters")) {
        throw NativeFailure(kSaveRejected, "removeMp4Chapters",
                "The Nero chapter atom or its parent structure cannot be located safely.");
    }
    if (system == kQuickTime) {
        const ChapterTrackLocation location = locateQuickTimeChapterTrack(
                file, atoms, maxMetadataBytes, "removeMp4Chapters");
        if (location.malformed || (location.referencePresent
                && (location.audioTrack == nullptr || location.chapterTrack == nullptr))) {
            throw NativeFailure(kSaveRejected, "removeMp4Chapters",
                    "The QuickTime chapter track/reference cannot be located safely and was not removed.");
        }
        if (location.referencePresent) {
            QuickTimeSampleTable existingTable;
            if (!validateQuickTimeSampleTable(file, location.chapterTrack,
                    maxMetadataBytes, maxTextFieldBytes, maxTextFields,
                    &existingTable, "removeMp4Chapters", false)) {
                throw NativeFailure(kSaveRejected, "removeMp4Chapters",
                        "The QuickTime chapter sample tables or media offsets cannot be removed safely.");
            }
        }
    }

    if (mutationStarted != nullptr) *mutationStarted = true;
    if (system == kNero) {
        forceClearNero(file);
    } else {
        forceClearQuickTime(file);
    }
    return true;
}

} // namespace taglib_android::internal
