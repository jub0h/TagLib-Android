#include "native_bridge_internal.h"

#include "matroska/matroskatag.h"

#include <cctype>

namespace taglib_android::internal {

TagLib::AudioProperties *NativeSession::audioProperties(const char *operation) {
    ensureOpen(operation);
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    TagLib::AudioProperties *properties = file_->audioProperties();
    verifyStream(operation);
    return properties;
}


TagLib::StringList NativeSession::complexPropertyKeys(const char *operation) {
    ensureOpen(operation);
    ensureCommonTagRead(operation);
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);
    TagLib::StringList keys;
    if (format_ != Format::MATROSKA) {
        keys = file_->complexPropertyKeys();
    }
    verifyStream(operation);
    TagLib::StringList filteredKeys;
    const TagLib::MP4::ItemMap *mp4Items = nullptr;
    if (format_ == Format::MP4) {
        auto *mp4File = dynamic_cast<TagLib::MP4::File *>(file_.get());
        TagLib::MP4::Tag *mp4Tag = mp4File == nullptr ? nullptr : mp4File->tag();
        if (mp4Tag != nullptr) {
            mp4Items = &mp4Tag->itemMap();
        }
    }
    for (const auto &key : keys) {
        if (mp4Items != nullptr && key.upper() == "PICTURE"
                && mp4Items->contains("covr")
                && mp4Items->value("covr").type() != TagLib::MP4::Item::Type::CoverArtList) {
            continue;
        }
        if (mp4Items != nullptr && key.upper() == "STEM"
                && mp4Items->contains("stem")
                && (mp4Items->value("stem").type() != TagLib::MP4::Item::Type::Stem
                    || Mp4ItemFactory::isOpaque(mp4Items->value("stem")))) {
            continue;
        }
        filteredKeys.append(key);
    }
    if (static_cast<uint64_t>(filteredKeys.size()) > maxContainerItemsPerLevel()) {
        throw NativeFailure(kResourceLimit, operation,
                "Complex-property keys exceed maxContainerItemsPerLevel.", 0,
                "maxContainerItemsPerLevel", static_cast<jlong>(filteredKeys.size()),
                static_cast<jlong>(maxContainerItemsPerLevel()));
    }
    return filteredKeys;
}


NativeSnapshot NativeSession::tagSnapshot() {
    ensureOpen("readTag");
    ensureCommonTagRead("readTag");
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("readTag");
    const TagLib::PropertyMap properties = file_->properties();
    verifyStream("readTag");

    NativeSnapshot snapshot;
    uint64_t totalBytes = 0U;
    uint64_t fieldCount = 0U;

    auto addText = [&](const TagLib::String &value) -> std::string {
        const std::string utf8 = value.to8Bit(true);
        if (utf8.size() > maxTextFieldBytes_) {
            throw NativeFailure(
                    kResourceLimit,
                    "readTag",
                    "A metadata text value exceeded maxTextFieldBytes.",
                    0,
                    "maxTextFieldBytes",
                    static_cast<jlong>(utf8.size()),
                    static_cast<jlong>(maxTextFieldBytes_)
            );
        }

        const uint64_t size = static_cast<uint64_t>(utf8.size());
        if (size > maxMetadataBytes_ - std::min(
                totalBytes,
                maxMetadataBytes_
        )) {
            const uint64_t attemptedTotal = size > std::numeric_limits<uint64_t>::max() - totalBytes
                    ? std::numeric_limits<uint64_t>::max() : totalBytes + size;
            throw NativeFailure(
                    kResourceLimit,
                    "readTag",
                    "The textual metadata snapshot exceeded maxMetadataBytes.",
                    0,
                    "maxMetadataBytes",
                    static_cast<jlong>(attemptedTotal),
                    static_cast<jlong>(maxMetadataBytes_)
            );
        }

        totalBytes += size;
        ++fieldCount;
        if (fieldCount > maxTextFields_) {
            throw NativeFailure(
                    kResourceLimit,
                    "readTag",
                    "The metadata snapshot exceeded maxTextFields.",
                    0,
                    "maxTextFields",
                    static_cast<jlong>(fieldCount),
                    static_cast<jlong>(maxTextFields_)
            );
        }

        return utf8;
    };

    for (auto iterator = properties.cbegin();
         iterator != properties.cend();
         ++iterator) {
        snapshot.keys.push_back(addText(iterator->first));

        std::vector<std::string> row;
        for (auto value = iterator->second.cbegin();
             value != iterator->second.cend();
             ++value) {
            row.push_back(addText(*value));
        }
        snapshot.values.push_back(std::move(row));
    }

    for (auto iterator = properties.unsupportedData().cbegin();
         iterator != properties.unsupportedData().cend();
         ++iterator) {
        snapshot.unsupported.push_back(addText(*iterator));
    }

    verifyStream("readTag");
    return snapshot;
}


NativeSnapshot NativeSession::tagSnapshot(const std::vector<std::string> &propertyKeys) {
    ensureOpen("batchRead");
    ensureCommonTagRead("batchRead");
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("batchRead");
    // TagLib 2.3.2 exposes PropertyMap as a whole; filter before UTF-8 conversion
    // and JNI DTO creation so unrequested values never cross the bridge.
    const TagLib::PropertyMap properties = file_->properties();
    verifyStream("batchRead");

    NativeSnapshot snapshot;
    std::unordered_set<std::string> emittedKeys;
    emittedKeys.reserve(propertyKeys.size());
    uint64_t totalBytes = 0U;
    uint64_t fieldCount = 0U;
    auto addText = [&](const TagLib::String &value) -> std::string {
        const std::string utf8 = value.to8Bit(true);
        if (utf8.size() > maxTextFieldBytes_) {
            throw NativeFailure(kResourceLimit, "batchRead",
                    "A metadata text value exceeded maxTextFieldBytes.", 0,
                    "maxTextFieldBytes", static_cast<jlong>(utf8.size()),
                    static_cast<jlong>(maxTextFieldBytes_));
        }
        const uint64_t size = static_cast<uint64_t>(utf8.size());
        if (size > maxMetadataBytes_ - std::min(totalBytes, maxMetadataBytes_)) {
            const uint64_t attempted = size > std::numeric_limits<uint64_t>::max() - totalBytes
                    ? std::numeric_limits<uint64_t>::max() : totalBytes + size;
            throw NativeFailure(kResourceLimit, "batchRead",
                    "The requested metadata exceeded maxMetadataBytes.", 0,
                    "maxMetadataBytes", static_cast<jlong>(attempted),
                    static_cast<jlong>(maxMetadataBytes_));
        }
        totalBytes += size;
        ++fieldCount;
        if (fieldCount > maxTextFields_) {
            throw NativeFailure(kResourceLimit, "batchRead",
                    "The requested metadata exceeded maxTextFields.", 0,
                    "maxTextFields", static_cast<jlong>(fieldCount),
                    static_cast<jlong>(maxTextFields_));
        }
        return utf8;
    };

    for (const std::string &requestedKey : propertyKeys) {
        const TagLib::String key(requestedKey, TagLib::String::UTF8);
        const auto iterator = properties.find(key);
        if (iterator == properties.end()) continue;
        const std::string canonicalKey = iterator->first.to8Bit(true);
        if (!emittedKeys.emplace(canonicalKey).second) continue;

        snapshot.keys.push_back(addText(iterator->first));
        std::vector<std::string> row;
        row.reserve(static_cast<size_t>(iterator->second.size()));
        for (const TagLib::String &value : iterator->second) {
            row.push_back(addText(value));
        }
        snapshot.values.push_back(std::move(row));
    }

    verifyStream("batchRead");
    return snapshot;
}

NativeBatchReadSnapshot NativeSession::batchReadSnapshot(
        const std::vector<std::string> &propertyKeys,
        bool includeAudioProperties,
        bool includeArtworkInfo,
        bool includeFormatInfo
) {
    ensureOpen("batchRead");
    const std::vector<std::string> formatCaps = formatCapabilities();
    const std::vector<std::string> sessionCaps = sessionCapabilities();
    const auto supportedByBoth = [&](const char *capability) {
        const std::string name(capability);
        return std::find(formatCaps.begin(), formatCaps.end(), name) != formatCaps.end()
                && std::find(sessionCaps.begin(), sessionCaps.end(), name) != sessionCaps.end();
    };

    if (!propertyKeys.empty() && !supportedByBoth("COMMON_TAG_READ")) {
        throw NativeFailure(kUnsupportedFormat, "batchRead",
                "Common PropertyMap reads are not supported by this format and session.");
    }
    if (includeAudioProperties && !supportedByBoth("AUDIO_PROPERTIES_READ")) {
        throw NativeFailure(kUnsupportedFormat, "batchRead",
                "Audio-property reads are not supported by this format and session.");
    }
    if (includeArtworkInfo && !supportedByBoth("EMBEDDED_PICTURES_READ")) {
        throw NativeFailure(kUnsupportedFormat, "batchRead",
                "Artwork metadata reads are not supported by this format and session.");
    }

    NativeBatchReadSnapshot result;
    if (!propertyKeys.empty()) {
        result.properties = tagSnapshot(propertyKeys);
    }
    if (includeAudioProperties) {
        TagLib::AudioProperties *properties = audioProperties("batchRead");
        if (properties != nullptr) {
            const bool hasDuration = format_ != Format::MOD && format_ != Format::IT
                    && format_ != Format::S3M && format_ != Format::XM;
            const bool hasBitrateAndSampleRate = format_ != Format::IT
                    && format_ != Format::S3M && format_ != Format::XM;
            if (hasDuration) {
                const int value = properties->lengthInMilliseconds();
                result.audioProperties.durationMillis = value >= 0 ? value : -1;
            }
            if (hasBitrateAndSampleRate) {
                const int bitrate = properties->bitrate();
                const int sampleRate = properties->sampleRate();
                result.audioProperties.bitrateKbps = bitrate >= 0 ? bitrate : -1;
                result.audioProperties.sampleRateHz = sampleRate >= 0 ? sampleRate : -1;
            }
            const int channels = properties->channels();
            result.audioProperties.channels = channels >= 0 ? channels : -1;
        }
        verifyStream("batchRead");
        result.hasAudioProperties = true;
    }
    if (includeArtworkInfo) {
        result.artworkInfo = artworkSnapshot("batchRead");
        result.hasArtworkInfo = true;
    }
    if (includeFormatInfo) {
        result.formatInfo = formatInfoSnapshot();
        result.hasFormatInfo = true;
    }
    return result;
}


std::vector<NativeArtworkRecord> NativeSession::artworkSnapshot(
        const char *operation,
        int dataIndex
) {
    ensureOpen(operation);
    if (format_ == Format::MATROSKA) {
        const auto attachments = matroskaAttachments();
        std::vector<NativeArtworkRecord> result;
        uint64_t totalBytes = 0U;
        for (const auto &attachment : attachments) {
            if (attachment.mediaType.size() <= 6U) continue;
            std::string mediaPrefix = attachment.mediaType.substr(0U, 6U);
            std::transform(mediaPrefix.begin(), mediaPrefix.end(), mediaPrefix.begin(),
                    [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
            if (mediaPrefix != "image/") continue;
            if (result.size() >= maxArtworkCount_) {
                throw NativeFailure(kResourceLimit, operation,
                        "Matroska image attachment count exceeds maxArtworkCount.",
                        0, "maxArtworkCount", static_cast<jlong>(result.size() + 1U),
                        static_cast<jlong>(maxArtworkCount_));
            }
            if (attachment.sizeBytes > maxArtworkBytes_
                    || attachment.sizeBytes > maxTotalArtworkBytes_ - std::min(totalBytes, maxTotalArtworkBytes_)) {
                throw NativeFailure(kResourceLimit, operation,
                        "Matroska image attachments exceed the configured artwork byte budgets.",
                        0, "maxArtworkBytes", static_cast<jlong>(attachment.sizeBytes),
                        static_cast<jlong>(maxArtworkBytes_));
            }
            totalBytes += attachment.sizeBytes;
            if (attachment.mediaType.size() > maxArtworkMimeBytes_
                    || attachment.description.size() > maxArtworkDescriptionBytes_) {
                throw NativeFailure(kResourceLimit, operation,
                        "Matroska image attachment metadata exceeds artwork text limits.");
            }
            NativeArtworkRecord record;
            record.sizeBytes = attachment.sizeBytes;
            record.mimeType = attachment.mediaType;
            record.description = attachment.description;
            record.pictureType = "Other";
            if (dataIndex >= 0 && static_cast<size_t>(dataIndex) == result.size()) {
                const TagLib::ByteVector payload = readMatroskaAttachment(
                        static_cast<unsigned int>(attachment.index));
                if (static_cast<uint64_t>(payload.size()) != attachment.sizeBytes) {
                    throw NativeFailure(kInvalidFile, operation,
                            "The selected Matroska image attachment changed size during extraction.");
                }
                record.data = payload;
            }
            result.push_back(std::move(record));
        }
        verifyStream(operation);
        return result;
    }
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);

    // TagLib's normalized complex-property API preserves format-specific
    // parsing while giving this bridge one consistent picture contract.
    const TagLib::List<TagLib::VariantMap> pictures =
            complexProperties(TagLib::String("PICTURE"), operation, false);
    verifyStream(operation);

    if (static_cast<uint64_t>(pictures.size()) > maxArtworkCount_) {
        throw NativeFailure(
                kResourceLimit,
                operation,
                "The file contains more embedded pictures than maxArtworkCount.",
                0,
                "maxArtworkCount",
                static_cast<jlong>(pictures.size()),
                static_cast<jlong>(maxArtworkCount_)
        );
    }

    std::vector<NativeArtworkRecord> result;
    result.reserve(static_cast<size_t>(pictures.size()));
    uint64_t totalBytes = 0U;
    uint64_t totalMetadataBytes = 0U;
    uint64_t artworkTextFields = 0U;

    for (const TagLib::VariantMap &picture : pictures) {
        bool dataValid = false;
        TagLib::ByteVector data = picture.value("data").toByteVector(&dataValid);
        if (!dataValid) {
            throw NativeFailure(
                    kInvalidFile,
                    operation,
                    "TagLib returned an embedded picture without binary data."
            );
        }

        const uint64_t dataSize = static_cast<uint64_t>(data.size());
        if (dataSize > maxArtworkBytes_) {
            throw NativeFailure(
                    kResourceLimit,
                    operation,
                    "An embedded picture exceeded maxArtworkBytes.",
                    0,
                    "maxArtworkBytes",
                    static_cast<jlong>(dataSize),
                    static_cast<jlong>(maxArtworkBytes_)
            );
        }
        if (dataSize > maxTotalArtworkBytes_ - std::min(
                totalBytes,
                maxTotalArtworkBytes_
        )) {
            const uint64_t attemptedTotal = dataSize > std::numeric_limits<uint64_t>::max() - totalBytes
                    ? std::numeric_limits<uint64_t>::max() : totalBytes + dataSize;
            throw NativeFailure(
                    kResourceLimit,
                    operation,
                    "Embedded pictures exceeded maxTotalArtworkBytes.",
                    0,
                    "maxTotalArtworkBytes",
                    static_cast<jlong>(attemptedTotal),
                    static_cast<jlong>(maxTotalArtworkBytes_)
            );
        }
        totalBytes += dataSize;
        if (dataSize > maxMetadataBytes_ - std::min(
                totalMetadataBytes,
                maxMetadataBytes_
        )) {
            throw NativeFailure(kResourceLimit, operation,
                    "Artwork payloads exceed maxMetadataBytes.", 0,
                    "maxMetadataBytes", static_cast<jlong>(totalMetadataBytes + dataSize),
                    static_cast<jlong>(maxMetadataBytes_));
        }
        totalMetadataBytes += dataSize;

        NativeArtworkRecord record;
        record.sizeBytes = dataSize;
        if (static_cast<int>(result.size()) == dataIndex) {
            record.data = std::move(data);
        }

        bool valueValid = false;
        const TagLib::String mimeType =
                picture.value("mimeType").toString(&valueValid);
        if (valueValid) {
            record.mimeType = mimeType.to8Bit(true);
        }
        const TagLib::String description =
                picture.value("description").toString(&valueValid);
        if (valueValid) {
            record.description = description.to8Bit(true);
        }
        const TagLib::String pictureType =
                picture.value("pictureType").toString(&valueValid);
        if (valueValid) {
            record.pictureType = pictureType.to8Bit(true);
        }

        auto readDimension = [&](const char *key) -> int {
            bool valid = false;
            const int value = picture.value(key).toInt(&valid);
            return valid && value > 0 ? value : 0;
        };
        record.width = readDimension("width");
        record.height = readDimension("height");
        record.colorDepth = readDimension("colorDepth");
        record.numberOfColors = readDimension("numColors");

        for (const std::string *text : {
                &record.mimeType, &record.description, &record.pictureType
        }) {
            ++artworkTextFields;
            if (artworkTextFields > maxTextFields_) {
                throw NativeFailure(kResourceLimit, operation,
                        "Artwork metadata exceeds maxTextFields.", 0,
                        "maxTextFields", static_cast<jlong>(artworkTextFields),
                        static_cast<jlong>(maxTextFields_));
            }
            const uint64_t textBytes = static_cast<uint64_t>(text->size());
            if (textBytes > maxMetadataBytes_ - std::min(
                    totalMetadataBytes,
                    maxMetadataBytes_
            )) {
                const uint64_t attempted = textBytes > std::numeric_limits<uint64_t>::max()
                        - totalMetadataBytes
                        ? std::numeric_limits<uint64_t>::max()
                        : totalMetadataBytes + textBytes;
                throw NativeFailure(kResourceLimit, operation,
                        "Artwork metadata exceeds maxMetadataBytes.", 0,
                        "maxMetadataBytes", static_cast<jlong>(attempted),
                        static_cast<jlong>(maxMetadataBytes_));
            }
            totalMetadataBytes += textBytes;
        }

        const auto textWithinLimit = [&](const std::string &value) {
            return value.size() <= maxTextFieldBytes_;
        };
        if (record.mimeType.size() > maxArtworkMimeBytes_
                || record.description.size() > maxArtworkDescriptionBytes_) {
            const bool mimeExceeded = record.mimeType.size() > maxArtworkMimeBytes_;
            const size_t actual = mimeExceeded
                    ? record.mimeType.size() : record.description.size();
            const uint64_t maximum = mimeExceeded
                    ? maxArtworkMimeBytes_ : maxArtworkDescriptionBytes_;
            const char *resource = mimeExceeded
                    ? "maxArtworkMimeBytes" : "maxArtworkDescriptionBytes";
            throw NativeFailure(kResourceLimit, operation,
                    mimeExceeded
                            ? "Embedded picture MIME type exceeded maxArtworkMimeBytes."
                            : "Embedded picture description exceeded maxArtworkDescriptionBytes.",
                    0, resource, static_cast<jlong>(actual), static_cast<jlong>(maximum));
        }
        if (!textWithinLimit(record.mimeType)
                || !textWithinLimit(record.description)
                || !textWithinLimit(record.pictureType)) {
            throw NativeFailure(
                    kResourceLimit,
                    operation,
                    "Embedded picture metadata exceeded maxTextFieldBytes.",
                    0,
                    "maxTextFieldBytes",
                    static_cast<jlong>(std::max({record.mimeType.size(), record.description.size(), record.pictureType.size()})),
                    static_cast<jlong>(maxTextFieldBytes_)
            );
        }

        result.push_back(std::move(record));
    }

    verifyStream(operation);
    return result;
}

} // namespace taglib_android::internal
