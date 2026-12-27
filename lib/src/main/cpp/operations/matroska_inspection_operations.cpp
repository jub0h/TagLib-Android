#include "native_bridge_internal.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <unordered_map>

#include "matroska/matroskafile.h"

namespace taglib_android::internal {
namespace {

const TagLib::Variant *mapValue(const TagLib::VariantMap &map, const char *key) {
    const TagLib::String name(key, TagLib::String::UTF8);
    return map.contains(name) ? &map[name] : nullptr;
}

uint64_t unsignedVariantValue(const TagLib::Variant &value, const char *operation) {
    bool ok = false;
    uint64_t result = 0U;
    switch (value.type()) {
        case TagLib::Variant::ULongLong: result = value.toULongLong(&ok); break;
        case TagLib::Variant::UInt: result = value.toUInt(&ok); break;
        case TagLib::Variant::Int: {
            const int number = value.toInt(&ok);
            if (ok && number >= 0) result = static_cast<uint64_t>(number);
            else ok = false;
            break;
        }
        case TagLib::Variant::LongLong: {
            const long long number = value.toLongLong(&ok);
            if (ok && number >= 0) result = static_cast<uint64_t>(number);
            else ok = false;
            break;
        }
        default: break;
    }
    if (!ok) throw NativeFailure(kInvalidFile, operation, "A Matroska inspection field has an invalid unsigned value.");
    return result;
}

uint64_t unsignedValue(const TagLib::VariantMap &map, const char *key, bool *present = nullptr) {
    const TagLib::Variant *value = mapValue(map, key);
    if (present != nullptr) *present = value != nullptr;
    if (value == nullptr) return 0U;
    return unsignedVariantValue(*value, "matroskaInspection");
}

double doubleValue(const TagLib::VariantMap &map, const char *key, bool *present = nullptr,
        bool allowNonFinite = false, bool allowNegative = false) {
    const TagLib::Variant *value = mapValue(map, key);
    if (present != nullptr) *present = value != nullptr;
    if (value == nullptr) return 0.0;
    bool ok = false;
    const double result = value->toDouble(&ok);
    if (!ok || (!allowNonFinite && !std::isfinite(result))
            || (!allowNegative && result < 0.0)) {
        throw NativeFailure(kInvalidFile, "matroskaInspection",
                "A Matroska floating-point field is invalid.");
    }
    return result;
}

bool boolValue(const TagLib::VariantMap &map, const char *key, bool fallback) {
    const TagLib::Variant *value = mapValue(map, key);
    if (value == nullptr) return fallback;
    bool ok = false;
    const bool result = value->toBool(&ok);
    if (!ok) throw NativeFailure(kInvalidFile, "matroskaInspection", "A Matroska boolean field is invalid.");
    return result;
}

std::string stringValue(const TagLib::VariantMap &map, const char *key, NativeSession &session,
        uint64_t *metadataBytes, uint64_t *textFields) {
    const TagLib::Variant *value = mapValue(map, key);
    if (value == nullptr) return {};
    bool ok = false;
    std::string result = value->toString(&ok).to8Bit(true);
    if (!ok || result.size() > session.maxTextFieldBytes()
            || result.size() > session.maxMetadataBytes() - std::min(*metadataBytes, session.maxMetadataBytes())
            || *textFields >= session.maxTextFields()) {
        throw NativeFailure(kResourceLimit, "matroskaInspection", "Matroska track text exceeds the configured metadata limits.");
    }
    *metadataBytes += result.size();
    ++*textFields;
    return result;
}

void validateCount(size_t count, NativeSession &session, const char *operation) {
    const uint64_t maxCount = std::min<uint64_t>(session.maxContainerItemsPerLevel(),
            session.maxTotalContainerItems());
    if (count > maxCount) {
        throw NativeFailure(kResourceLimit, operation,
                "Matroska inspection records exceed the configured container limits.",
                0, "maxContainerItemsPerLevel", static_cast<jlong>(count),
                static_cast<jlong>(maxCount));
    }
}

} // namespace

std::vector<NativeMatroskaTrackRecord> NativeSession::matroskaTracks() {
    constexpr const char *operation = "matroskaTracks";
    ensureOpen(operation);
    if (format_ != Format::MATROSKA) return {};
    taglib_android::ScopedContainerBudget scope(containerBudget_);
    verifyBudgetState(operation);
    auto *file = dynamic_cast<TagLib::Matroska::File *>(file_.get());
    if (file == nullptr) throw NativeFailure(kInvalidFile, operation, "The Matroska file object is unavailable.");
    const auto source = file->trackInfoList();
    validateCount(source.size(), *this, operation);
    std::vector<NativeMatroskaTrackRecord> result;
    result.reserve(source.size());
    uint64_t metadataBytes = 0U;
    uint64_t textFields = 0U;
    for (const auto &item : source) {
        NativeMatroskaTrackRecord record;
        record.trackNumber = unsignedValue(item, "trackNumber", &record.hasTrackNumber);
        record.trackUid = unsignedValue(item, "trackUid", &record.hasTrackUid);
        record.trackType = unsignedValue(item, "trackType", &record.hasTrackType);
        record.codecId = stringValue(item, "codecId", *this, &metadataBytes, &textFields);
        record.name = stringValue(item, "name", *this, &metadataBytes, &textFields);
        record.language = stringValue(item, "language", *this, &metadataBytes, &textFields);
        record.enabled = boolValue(item, "enabled", true);
        record.defaultTrack = boolValue(item, "defaultTrack", true);
        record.forced = boolValue(item, "forced", false);
        record.defaultDurationNanoseconds = unsignedValue(item, "defaultDurationNanoseconds", &record.hasDefaultDurationNanoseconds);
        record.codecDelayNanoseconds = unsignedValue(item, "codecDelayNanoseconds", &record.hasCodecDelayNanoseconds);
        record.seekPreRollNanoseconds = unsignedValue(item, "seekPreRollNanoseconds", &record.hasSeekPreRollNanoseconds);
        record.audioSamplingFrequencyHz = doubleValue(item, "audioSamplingFrequencyHz", &record.hasAudioSamplingFrequencyHz);
        record.audioOutputSamplingFrequencyHz = doubleValue(item, "audioOutputSamplingFrequencyHz", &record.hasAudioOutputSamplingFrequencyHz);
        record.audioChannels = unsignedValue(item, "audioChannels", &record.hasAudioChannels);
        record.audioBitDepth = unsignedValue(item, "audioBitDepth", &record.hasAudioBitDepth);
        record.videoPixelWidth = unsignedValue(item, "videoPixelWidth", &record.hasVideoPixelWidth);
        record.videoPixelHeight = unsignedValue(item, "videoPixelHeight", &record.hasVideoPixelHeight);
        record.videoDisplayWidth = unsignedValue(item, "videoDisplayWidth", &record.hasVideoDisplayWidth);
        record.videoDisplayHeight = unsignedValue(item, "videoDisplayHeight", &record.hasVideoDisplayHeight);
        record.videoDisplayUnit = unsignedValue(item, "videoDisplayUnit", &record.hasVideoDisplayUnit);
        result.push_back(std::move(record));
    }
    verifyStream(operation);
    return result;
}

std::vector<NativeMatroskaCuePointRecord> NativeSession::matroskaCuePoints() {
    constexpr const char *operation = "matroskaCuePoints";
    ensureOpen(operation);
    if (format_ != Format::MATROSKA) return {};
    taglib_android::ScopedContainerBudget scope(containerBudget_);
    verifyBudgetState(operation);
    auto *file = dynamic_cast<TagLib::Matroska::File *>(file_.get());
    if (file == nullptr) throw NativeFailure(kInvalidFile, operation, "The Matroska file object is unavailable.");
    const auto source = file->cuePointInfoList();
    validateCount(source.size(), *this, operation);
    std::vector<NativeMatroskaCuePointRecord> result;
    result.reserve(source.size());
    uint64_t totalItems = source.size();
    for (const auto &item : source) {
        NativeMatroskaCuePointRecord point;
        point.timeTicks = unsignedValue(item, "timeTicks");
        const auto *positionsValue = mapValue(item, "positions");
        if (positionsValue != nullptr) {
            bool ok = false;
            const TagLib::VariantList positions = positionsValue->toList(&ok);
            if (!ok) throw NativeFailure(kInvalidFile, operation, "A Matroska CueTrackPositions list is invalid.");
            validateCount(positions.size(), *this, operation);
            totalItems += positions.size();
            if (totalItems > maxTotalContainerItems()) throw NativeFailure(kResourceLimit, operation, "Matroska cue records exceed maxTotalContainerItems.");
            for (const auto &positionValue : positions) {
                bool mapOk = false;
                const TagLib::VariantMap map = positionValue.toMap(&mapOk);
                if (!mapOk) throw NativeFailure(kInvalidFile, operation, "A Matroska cue position is invalid.");
                NativeMatroskaCuePositionRecord position;
                position.trackNumber = unsignedValue(map, "trackNumber");
                position.clusterPosition = unsignedValue(map, "clusterPosition");
                position.relativePosition = unsignedValue(map, "relativePosition", &position.hasRelativePosition);
                position.blockNumber = unsignedValue(map, "blockNumber", &position.hasBlockNumber);
                position.durationSegmentTicks = unsignedValue(map, "durationSegmentTicks", &position.hasDurationSegmentTicks);
                position.codecStatePosition = unsignedValue(map, "codecStatePosition", &position.hasCodecStatePosition);
                if (const auto *referencesValue = mapValue(map, "referenceTimes")) {
                    bool refsOk = false;
                    const TagLib::VariantList references = referencesValue->toList(&refsOk);
                    if (!refsOk) throw NativeFailure(kInvalidFile, operation, "Matroska cue reference times are invalid.");
                    validateCount(references.size(), *this, operation);
                    for (const auto &reference : references) {
                        position.referenceTimes.push_back(unsignedVariantValue(reference, operation));
                    }
                    totalItems += references.size();
                    if (totalItems > maxTotalContainerItems()) throw NativeFailure(kResourceLimit, operation, "Matroska cue reference records exceed maxTotalContainerItems.");
                }
                point.positions.push_back(std::move(position));
            }
        }
        result.push_back(std::move(point));
    }
    verifyStream(operation);
    return result;
}

std::vector<NativeMatroskaSeekHeadEntryRecord> NativeSession::matroskaSeekHeadEntries() {
    constexpr const char *operation = "matroskaSeekHeadEntries";
    ensureOpen(operation);
    if (format_ != Format::MATROSKA) return {};
    auto *file = dynamic_cast<TagLib::Matroska::File *>(file_.get());
    if (file == nullptr) throw NativeFailure(kInvalidFile, operation, "The Matroska file object is unavailable.");
    const auto source = file->seekHeadEntryInfoList();
    validateCount(source.size(), *this, operation);
    std::vector<NativeMatroskaSeekHeadEntryRecord> result;
    result.reserve(source.size());
    for (const auto &item : source) {
        NativeMatroskaSeekHeadEntryRecord record;
        record.elementId = static_cast<uint32_t>(unsignedValue(item, "elementId"));
        record.relativePosition = unsignedValue(item, "relativePosition");
        record.absolutePosition = unsignedValue(item, "absolutePosition", &record.hasAbsolutePosition);
        result.push_back(record);
    }
    verifyStream(operation);
    return result;
}

bool NativeSession::matroskaEbmlSnapshot(
        std::vector<NativeMatroskaEbmlElementRecord> *elements, bool *complete) {
    constexpr const char *operation = "matroskaEbmlSnapshot";
    ensureOpen(operation);
    if (elements == nullptr || complete == nullptr) throw NativeFailure(kInvalidArgument, operation, "The EBML snapshot output is missing.");
    elements->clear();
    *complete = false;
    if (format_ != Format::MATROSKA) return true;
    taglib_android::ScopedContainerBudget scope(containerBudget_);
    verifyBudgetState(operation);
    auto *file = dynamic_cast<TagLib::Matroska::File *>(file_.get());
    if (file == nullptr) throw NativeFailure(kInvalidFile, operation, "The Matroska file object is unavailable.");
    const auto source = file->ebmlElementInfoList();
    if (source.size() > maxTotalContainerItems()) {
        throw NativeFailure(kResourceLimit, operation, "The EBML snapshot exceeds maxTotalContainerItems.");
    }
    elements->reserve(source.size());
    std::unordered_map<uint32_t, uint64_t> depthCounts;
    uint64_t metadataBytes = 0U;
    uint64_t textFields = 0U;
    const TagLib::offset_t signedFileLength = file->length();
    if (signedFileLength < 0) {
        throw NativeFailure(kInvalidFile, operation, "The Matroska source length is invalid.");
    }
    const uint64_t fileLength = static_cast<uint64_t>(signedFileLength);
    for (const auto &item : source) {
        NativeMatroskaEbmlElementRecord record;
        const uint64_t rawElementId = unsignedValue(item, "elementId");
        const uint64_t rawDepth = unsignedValue(item, "depth");
        const uint64_t rawParentElementId = unsignedValue(item, "parentElementId");
        const uint64_t rawPayloadKind = unsignedValue(item, "payloadKind");
        const uint64_t rawIdLengthBytes = unsignedValue(item, "idLengthBytes");
        const uint64_t rawSizeLengthBytes = unsignedValue(item, "sizeLengthBytes");
        if (rawElementId > std::numeric_limits<uint32_t>::max()
                || rawDepth > std::numeric_limits<uint32_t>::max()
                || rawParentElementId > std::numeric_limits<uint32_t>::max()
                || rawPayloadKind > 7U || rawIdLengthBytes > 4U || rawSizeLengthBytes > 8U) {
            throw NativeFailure(kInvalidFile, operation, "An EBML descriptor contains an out-of-range identifier, depth, kind, or VINT width.");
        }
        record.elementId = static_cast<uint32_t>(rawElementId);
        record.offset = unsignedValue(item, "offset");
        record.headerSize = unsignedValue(item, "headerSize");
        record.dataSize = unsignedValue(item, "dataSize");
        record.totalSize = unsignedValue(item, "totalSize");
        record.depth = static_cast<uint32_t>(rawDepth);
        record.parentElementId = static_cast<uint32_t>(rawParentElementId);
        record.payloadKind = static_cast<uint32_t>(rawPayloadKind);
        record.idLengthBytes = static_cast<uint32_t>(rawIdLengthBytes);
        record.sizeLengthBytes = static_cast<uint32_t>(rawSizeLengthBytes);
        record.valueDecoded = boolValue(item, "valueDecoded", false);
        record.payloadBytesExposed = boolValue(item, "payloadBytesExposed", false);
        record.hasUnknownSize = boolValue(item, "hasUnknownSize", false);
        record.binaryPayloadReadable = boolValue(item, "binaryPayloadReadable", false);
        record.unsignedValue = unsignedValue(item, "unsignedValue", &record.hasUnsignedValue);
        record.floatingValue = doubleValue(item, "floatingValue", &record.hasFloatingValue, true, true);
        record.stringValue = stringValue(item, "stringValue", *this, &metadataBytes, &textFields);
        record.hasStringValue = mapValue(item, "stringValue") != nullptr;

        if (record.depth > maxContainerDepth()) {
            throw NativeFailure(kResourceLimit, operation, "The EBML snapshot exceeds maxContainerDepth.");
        }
        const uint64_t depthCount = ++depthCounts[record.depth];
        if (depthCount > maxContainerItemsPerLevel()) {
            throw NativeFailure(kResourceLimit, operation, "The EBML snapshot exceeds maxContainerItemsPerLevel.");
        }
        if (record.payloadKind > 7U || record.idLengthBytes < 1U || record.idLengthBytes > 4U
                || record.sizeLengthBytes < 1U || record.sizeLengthBytes > 8U
                || record.headerSize != static_cast<uint64_t>(record.idLengthBytes + record.sizeLengthBytes)
                || record.dataSize > std::numeric_limits<uint64_t>::max() - record.headerSize
                || record.totalSize != record.headerSize + record.dataSize
                || record.offset > fileLength || record.totalSize > fileLength - record.offset
                || record.offset > std::numeric_limits<uint64_t>::max() - record.totalSize) {
            throw NativeFailure(kInvalidFile, operation, "An EBML element has an invalid VINT header or file range.");
        }
        if (record.hasUnknownSize && record.payloadKind != 0U) {
            throw NativeFailure(kInvalidFile, operation, "An unknown-sized EBML element is not a Master element.");
        }
        if (record.binaryPayloadReadable && record.payloadKind != 4U && record.payloadKind != 5U) {
            throw NativeFailure(kInvalidFile, operation, "A non-binary EBML element was marked as readable binary data.");
        }
        if (record.elementId == 0x465CU && record.binaryPayloadReadable) {
            throw NativeFailure(kInvalidFile, operation, "Matroska attachment data must use the dedicated attachment reader.");
        }
        if (record.payloadBytesExposed) {
            throw NativeFailure(kInvalidFile, operation, "The EBML structural snapshot must not expose binary payload bytes.");
        }
        elements->push_back(std::move(record));
    }
    *complete = file->ebmlElementSnapshotComplete();
    verifyStream(operation);
    return true;
}

TagLib::ByteVector NativeSession::readMatroskaEbmlBinaryElement(
        unsigned int index, uint64_t maxElementBytes, uint64_t maxTotalBytes) {
    constexpr const char *operation = "readMatroskaEbmlBinaryElement";
    constexpr uint64_t kMaximumElementBytes = 32ULL * 1024ULL * 1024ULL;
    constexpr uint64_t kMaximumTotalBytes = 64ULL * 1024ULL * 1024ULL;
    ensureOpen(operation);
    if (format_ != Format::MATROSKA) throw NativeFailure(kUnsupportedFormat, operation, "EBML binary reads require a Matroska session.");
    if (maxElementBytes == 0U || maxElementBytes > kMaximumElementBytes
            || maxTotalBytes == 0U || maxTotalBytes > kMaximumTotalBytes
            || maxElementBytes > maxTotalBytes
            || maxElementBytes > static_cast<uint64_t>(maxSingleReadBytes_)) {
        throw NativeFailure(kInvalidArgument, operation, "The EBML binary read limits are invalid.");
    }
    taglib_android::ScopedContainerBudget scope(containerBudget_);
    verifyBudgetState(operation);
    auto *file = dynamic_cast<TagLib::Matroska::File *>(file_.get());
    if (file == nullptr) throw NativeFailure(kInvalidFile, operation, "The Matroska file object is unavailable.");
    const auto source = file->ebmlElementInfoList();
    if (index >= source.size()) throw NativeFailure(kInvalidArgument, operation, "The EBML element index is outside the current snapshot.");
    const auto &item = source[index];
    const uint64_t elementId = unsignedValue(item, "elementId");
    const uint64_t payloadKind = unsignedValue(item, "payloadKind");
    const uint64_t offset = unsignedValue(item, "offset");
    const uint64_t headerSize = unsignedValue(item, "headerSize");
    const uint64_t dataSize = unsignedValue(item, "dataSize");
    const uint64_t totalSize = unsignedValue(item, "totalSize");
    const uint64_t idLengthBytes = unsignedValue(item, "idLengthBytes");
    const uint64_t sizeLengthBytes = unsignedValue(item, "sizeLengthBytes");
    const bool unknownSize = boolValue(item, "hasUnknownSize", false);
    const TagLib::offset_t signedFileLength = file->length();
    if (signedFileLength < 0) {
        throw NativeFailure(kInvalidFile, operation, "The Matroska source length is invalid.");
    }
    const uint64_t fileLength = static_cast<uint64_t>(signedFileLength);
    if (elementId > std::numeric_limits<uint32_t>::max()
            || !boolValue(item, "binaryPayloadReadable", false)
            || boolValue(item, "payloadBytesExposed", false) || unknownSize
            || (payloadKind != 4U && payloadKind != 5U) || elementId == 0x465CU
            || idLengthBytes < 1U || idLengthBytes > 4U
            || sizeLengthBytes < 1U || sizeLengthBytes > 8U
            || headerSize != idLengthBytes + sizeLengthBytes
            || headerSize > std::numeric_limits<uint64_t>::max() - dataSize
            || totalSize != headerSize + dataSize
            || offset > fileLength || totalSize > fileLength - offset
            || offset > std::numeric_limits<uint64_t>::max() - headerSize) {
        throw NativeFailure(kUnsupportedFormat, operation, "The selected EBML element is not an eligible binary payload.");
    }
    if (dataSize > maxElementBytes) {
        throw NativeFailure(kResourceLimit, operation, "The selected EBML binary payload exceeds maxEbmlBinaryElementBytes.",
                0, "maxEbmlBinaryElementBytes", static_cast<jlong>(dataSize), static_cast<jlong>(maxElementBytes));
    }
    if (matroskaEbmlBinaryBytesRead_ > maxTotalBytes
            || dataSize > maxTotalBytes - matroskaEbmlBinaryBytesRead_) {
        const uint64_t attempted = dataSize > std::numeric_limits<uint64_t>::max() - matroskaEbmlBinaryBytesRead_
                ? std::numeric_limits<uint64_t>::max()
                : matroskaEbmlBinaryBytesRead_ + dataSize;
        throw NativeFailure(kResourceLimit, operation, "Cumulative EBML binary reads exceed maxTotalEbmlBinaryBytes.",
                0, "maxTotalEbmlBinaryBytes", static_cast<jlong>(attempted),
                static_cast<jlong>(maxTotalBytes));
    }
    TagLib::ByteVector result;
    const uint64_t payloadOffset = offset + headerSize;
    if (!file->readEbmlBinaryPayload(payloadOffset, dataSize, maxElementBytes, &result)) {
        throw NativeFailure(kInvalidFile, operation, "TagLib could not read and restore the selected EBML binary range.");
    }
    matroskaEbmlBinaryBytesRead_ += dataSize;
    verifyStream(operation);
    return result;
}

} // namespace taglib_android::internal
