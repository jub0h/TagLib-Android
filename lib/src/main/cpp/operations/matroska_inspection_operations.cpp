#include "native_bridge_internal.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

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

double doubleValue(const TagLib::VariantMap &map, const char *key, bool *present = nullptr) {
    const TagLib::Variant *value = mapValue(map, key);
    if (present != nullptr) *present = value != nullptr;
    if (value == nullptr) return 0.0;
    bool ok = false;
    const double result = value->toDouble(&ok);
    if (!ok || !std::isfinite(result) || result < 0.0) throw NativeFailure(kInvalidFile, "matroskaInspection", "A Matroska floating-point field is invalid.");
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
    validateCount(source.size(), *this, operation);
    if (source.size() > maxTotalContainerItems()) throw NativeFailure(kResourceLimit, operation, "The EBML snapshot exceeds maxTotalContainerItems.");
    elements->reserve(source.size());
    uint64_t metadataBytes = 0U;
    uint64_t textFields = 0U;
    for (const auto &item : source) {
        NativeMatroskaEbmlElementRecord record;
        record.elementId = static_cast<uint32_t>(unsignedValue(item, "elementId"));
        record.offset = unsignedValue(item, "offset");
        record.headerSize = unsignedValue(item, "headerSize");
        record.dataSize = unsignedValue(item, "dataSize");
        record.totalSize = unsignedValue(item, "totalSize");
        record.depth = static_cast<uint32_t>(unsignedValue(item, "depth"));
        record.parentElementId = static_cast<uint32_t>(unsignedValue(item, "parentElementId"));
        record.payloadKind = static_cast<uint32_t>(unsignedValue(item, "payloadKind"));
        record.valueDecoded = boolValue(item, "valueDecoded", false);
        record.payloadBytesExposed = boolValue(item, "payloadBytesExposed", false);
        record.unsignedValue = unsignedValue(item, "unsignedValue", &record.hasUnsignedValue);
        record.floatingValue = doubleValue(item, "floatingValue", &record.hasFloatingValue);
        record.stringValue = stringValue(item, "stringValue", *this, &metadataBytes, &textFields);
        record.hasStringValue = mapValue(item, "stringValue") != nullptr;
        if (record.depth > maxContainerDepth()) throw NativeFailure(kResourceLimit, operation, "The EBML snapshot exceeds maxContainerDepth.");
        elements->push_back(record);
    }
    *complete = file->ebmlElementSnapshotComplete();
    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
