#include "native_bridge_internal.h"

#include "formats/mp4/mp4_atoms.h"
#include "mp4/mp4properties.h"

#include <algorithm>
#include <limits>
#include <string>
#include <vector>

namespace taglib_android::internal {
namespace {

[[noreturn]] void throwMp4PropertyScanFailure(
        const char *operation,
        const Mp4AtomScanException &failure,
        const taglib_android::CheckedFdIOStream &stream
) {
    if (stream.hasError()) {
        throwStreamFailure(operation, stream);
    }
    if (failure.isResourceLimit()) {
        throw NativeFailure(kResourceLimit, operation, failure.what(), 0,
                failure.resourceName(),
                static_cast<jlong>(failure.actualValue()),
                static_cast<jlong>(failure.maximumValue()));
    }
    throw NativeFailure(kParserIncomplete, operation, failure.what());
}

std::vector<NativeMp4AtomRecord> scanCurrentMp4Atoms(
        taglib_android::CheckedFdIOStream &stream,
        unsigned int maxDepth,
        unsigned int maxItemsPerLevel,
        unsigned int maxTotalItems,
        uint64_t maxTextFields,
        size_t maxSingleReadBytes,
        const char *operation
) {
    const Mp4AtomScanLimits limits{
            maxDepth,
            maxItemsPerLevel,
            maxTotalItems,
            maxTextFields,
            maxSingleReadBytes
    };
    try {
        return scanMp4Atoms(stream, limits);
    } catch (const Mp4AtomScanException &failure) {
        throwMp4PropertyScanFailure(operation, failure, stream);
    } catch (const std::bad_alloc &) {
        throw NativeFailure(kResourceLimit, operation,
                "Unable to allocate a bounded MP4 atom validation snapshot.");
    }
}

bool isDirectChild(
        const NativeMp4AtomRecord &candidate,
        const NativeMp4AtomRecord &parent
) {
    return candidate.path.size() == parent.path.size() + 1U
            && std::equal(parent.path.begin(), parent.path.end(), candidate.path.begin());
}

std::vector<const NativeMp4AtomRecord *> directChildren(
        const std::vector<NativeMp4AtomRecord> &records,
        const NativeMp4AtomRecord &parent,
        const std::string &type
) {
    std::vector<const NativeMp4AtomRecord *> result;
    for (const NativeMp4AtomRecord &record : records) {
        if (record.type == type && isDirectChild(record, parent)) {
            result.push_back(&record);
        }
    }
    return result;
}

std::vector<const NativeMp4AtomRecord *> rootAtoms(
        const std::vector<NativeMp4AtomRecord> &records,
        const std::string &type
) {
    std::vector<const NativeMp4AtomRecord *> result;
    for (const NativeMp4AtomRecord &record : records) {
        if (record.path.size() == 1U && record.type == type) {
            result.push_back(&record);
        }
    }
    return result;
}

[[noreturn]] void throwUnsafeStrip(const char *detail) {
    throw NativeFailure(kSaveRejected, "stripTag", detail);
}

} // namespace

bool NativeSession::mp4AudioProperties(NativeMp4AudioPropertiesRecord *result) {
    ensureOpen("mp4AudioProperties");
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, "mp4AudioProperties",
                "The MP4 audio-properties output record is missing.");
    }
    if (format_ != Format::MP4) {
        verifyStream("mp4AudioProperties");
        return false;
    }

    auto *file = dynamic_cast<TagLib::MP4::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, "mp4AudioProperties",
                "The MP4 session does not contain a valid MP4 file object.");
    }
    TagLib::MP4::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream("mp4AudioProperties");
        return false;
    }

    const std::string codecId = properties->codecId().to8Bit(true);
    if (codecId.size() > maxTextFieldBytes_) {
        throw NativeFailure(kResourceLimit, "mp4AudioProperties",
                "The MP4 codec identifier exceeds maxTextFieldBytes.", 0,
                "maxTextFieldBytes", static_cast<jlong>(codecId.size()),
                static_cast<jlong>(maxTextFieldBytes_));
    }
    if (codecId.size() > maxMetadataBytes_) {
        throw NativeFailure(kResourceLimit, "mp4AudioProperties",
                "The MP4 codec identifier exceeds maxMetadataBytes.", 0,
                "maxMetadataBytes", static_cast<jlong>(codecId.size()),
                static_cast<jlong>(maxMetadataBytes_));
    }

    const int rawCodec = static_cast<int>(properties->codec());
    result->durationMillis = properties->lengthInMilliseconds();
    result->bitrateKbps = properties->bitrate();
    result->sampleRateHz = properties->sampleRate();
    result->channels = properties->channels();
    result->bitsPerSample = properties->bitsPerSample();
    result->isEncrypted = properties->isEncrypted();
    result->codec = rawCodec >= 0 && rawCodec <= static_cast<int>(TagLib::MP4::Properties::Opus)
            ? rawCodec : static_cast<jint>(TagLib::MP4::Properties::Unknown);
    result->codecId = codecId;
    verifyStream("mp4AudioProperties");
    return true;
}

bool NativeSession::hasMp4Tag() {
    ensureOpen("hasMp4Tag");
    if (format_ != Format::MP4) {
        throw NativeFailure(kInvalidArgument, "hasMp4Tag",
                "MP4 tag-presence inspection is available only for MP4 sessions.");
    }
    auto *file = dynamic_cast<TagLib::MP4::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, "hasMp4Tag",
                "The MP4 session does not contain a valid MP4 file object.");
    }
    const bool present = file->hasMP4Tag();
    verifyStream("hasMp4Tag");
    return present;
}

void NativeSession::validateMp4TagStrip() {
    ensureOpen("stripTag");
    if (format_ != Format::MP4 || dynamic_cast<TagLib::MP4::File *>(file_.get()) == nullptr) {
        throw NativeFailure(kInvalidArgument, "stripTag",
                "MP4 item-list stripping is available only for MP4 sessions.");
    }
    verifyBudgetState("stripTag");
    verifySourceUnchanged("stripTag");

    const std::vector<NativeMp4AtomRecord> records = scanCurrentMp4Atoms(
            *stream_, maxContainerDepth(), maxContainerItemsPerLevel(),
            maxTotalContainerItems(), maxTextFields_, maxSingleReadBytes_, "stripTag");
    const auto moovAtoms = rootAtoms(records, "moov");
    if (moovAtoms.size() != 1U) {
        throwUnsafeStrip("The MP4 movie atom is ambiguous; TagLib's path-based metadata removal cannot be proven safe.");
    }

    const auto udtaAtoms = directChildren(records, *moovAtoms.front(), "udta");
    if (udtaAtoms.size() > 1U) {
        throwUnsafeStrip("The MP4 movie contains multiple udta atoms; TagLib's metadata removal path is ambiguous.");
    }
    if (udtaAtoms.empty()) {
        auto *file = dynamic_cast<TagLib::MP4::File *>(file_.get());
        if (file != nullptr && file->hasMP4Tag()) {
            throwUnsafeStrip("TagLib reports an MP4 ilst tag that the bounded atom scanner could not locate.");
        }
        verifyStream("stripTag");
        return;
    }

    const auto stemAtoms = directChildren(records, *udtaAtoms.front(), "stem");
    if (stemAtoms.size() > 1U) {
        throwUnsafeStrip("The MP4 user-data container contains multiple stem atoms; safe removal cannot be established.");
    }

    const auto metaAtoms = directChildren(records, *udtaAtoms.front(), "meta");
    if (metaAtoms.size() > 1U) {
        throwUnsafeStrip("The MP4 user-data container contains multiple meta atoms; TagLib's metadata removal path is ambiguous.");
    }
    if (!metaAtoms.empty()) {
        const auto hdlrAtoms = directChildren(records, *metaAtoms.front(), "hdlr");
        const auto keysAtoms = directChildren(records, *metaAtoms.front(), "keys");
        const auto ilstAtoms = directChildren(records, *metaAtoms.front(), "ilst");
        if (ilstAtoms.size() != 1U || hdlrAtoms.size() > 1U || keysAtoms.size() > 1U) {
            throwUnsafeStrip("The MP4 meta container does not have one unambiguous ilst structure.");
        }

        for (const NativeMp4AtomRecord &record : records) {
            if (!isDirectChild(record, *metaAtoms.front())) continue;
            if (record.type != "hdlr" && record.type != "keys"
                    && record.type != "ilst" && record.type != "free") {
                throwUnsafeStrip("The MP4 meta container has an unrecognized direct child that TagLib would remove together with ilst.");
            }
        }
    } else if (auto *file = dynamic_cast<TagLib::MP4::File *>(file_.get());
            file != nullptr && file->hasMP4Tag()) {
        throwUnsafeStrip("TagLib reports an MP4 ilst tag that the bounded atom scanner could not locate.");
    }

    verifyStream("stripTag");
}

bool NativeSession::verifyMp4TagStripped() {
    ensureOpen("verifyMp4TagStrip");
    if (format_ != Format::MP4) return false;
    auto *file = dynamic_cast<TagLib::MP4::File *>(file_.get());
    if (file == nullptr || file->hasMP4Tag()) return false;

    const std::vector<NativeMp4AtomRecord> records = scanCurrentMp4Atoms(
            *stream_, maxContainerDepth(), maxContainerItemsPerLevel(),
            maxTotalContainerItems(), maxTextFields_, maxSingleReadBytes_, "verifyMp4TagStrip");
    const auto moovAtoms = rootAtoms(records, "moov");
    if (moovAtoms.size() != 1U) return false;
    const auto udtaAtoms = directChildren(records, *moovAtoms.front(), "udta");
    if (udtaAtoms.size() > 1U) return false;
    if (udtaAtoms.empty()) {
        verifyStream("verifyMp4TagStrip");
        return true;
    }
    const auto stemAtoms = directChildren(records, *udtaAtoms.front(), "stem");
    const auto metaAtoms = directChildren(records, *udtaAtoms.front(), "meta");
    verifyStream("verifyMp4TagStrip");
    return stemAtoms.empty() && metaAtoms.empty();
}

void NativeSession::markMp4TagModified() {
    mp4TagStripPending_ = false;
}

} // namespace taglib_android::internal
