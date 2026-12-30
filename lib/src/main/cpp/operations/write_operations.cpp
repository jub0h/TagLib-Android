#include "native_bridge_internal.h"

namespace taglib_android::internal {

TagLib::PropertyMap NativeSession::setProperties(const TagLib::PropertyMap &properties) {
    ensureWritable("setProperties");
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("setProperties");
    return applyProperties("setProperties", properties);
}


TagLib::PropertyMap NativeSession::updateProperties(const TagLib::PropertyMap &properties) {
    ensureWritable("updateProperties");
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("updateProperties");
    validateTrackerNameMutation(properties, TagLib::StringList(), "updateProperties");
    if (properties.isEmpty()) return TagLib::PropertyMap();
    ensureUnambiguousPropertyView("updateProperties");
    TagLib::PropertyMap updated = file_->properties();
    verifyStream("updateProperties");
    for (auto iterator = properties.cbegin(); iterator != properties.cend(); ++iterator) {
        if (iterator->second.isEmpty()) {
            updated.erase(iterator->first);
        } else {
            updated.replace(iterator->first, iterator->second);
        }
    }
    validatePropertyMap(updated, "updateProperties");
    return applyProperties("updateProperties", updated);
}


TagLib::PropertyMap NativeSession::mergeProperties(const TagLib::PropertyMap &properties) {
    ensureWritable("mergeProperties");
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("mergeProperties");
    validateTrackerNameMutation(properties, TagLib::StringList(), "mergeProperties");
    bool hasValues = false;
    for (auto iterator = properties.cbegin(); iterator != properties.cend(); ++iterator) {
        if (!iterator->second.isEmpty()) {
            hasValues = true;
            break;
        }
    }
    if (!hasValues) return TagLib::PropertyMap();
    ensureUnambiguousPropertyView("mergeProperties");
    TagLib::PropertyMap updated = file_->properties();
    verifyStream("mergeProperties");
    for (auto iterator = properties.cbegin(); iterator != properties.cend(); ++iterator) {
        if (!iterator->second.isEmpty()) {
            updated.insert(iterator->first, iterator->second);
        }
    }
    validatePropertyMap(updated, "mergeProperties");
    return applyProperties("mergeProperties", updated);
}


TagLib::PropertyMap NativeSession::removeProperties(const TagLib::StringList &keys) {
    ensureWritable("removeProperties");
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("removeProperties");
    validateTrackerNameMutation(TagLib::PropertyMap(), keys, "removeProperties");
    if (keys.isEmpty()) return TagLib::PropertyMap();
    ensureUnambiguousPropertyView("removeProperties");
    TagLib::PropertyMap updated = file_->properties();
    verifyStream("removeProperties");
    bool changed = false;
    for (const TagLib::String &key : keys) {
        if (updated.contains(key)) {
            updated.erase(key);
            changed = true;
        }
    }
    if (!changed) return TagLib::PropertyMap();
    validatePropertyMap(updated, "removeProperties");
    return applyProperties("removeProperties", updated);
}


void NativeSession::validateArtworkRecords(
        const TagLib::List<TagLib::VariantMap> &pictures,
        const char *operation,
        bool validateForWrite
) const {
    if (static_cast<uint64_t>(pictures.size()) > maxArtworkCount_) {
        throw NativeFailure(kResourceLimit, operation,
                "Artwork records exceed maxArtworkCount.", 0,
                "maxArtworkCount", static_cast<jlong>(pictures.size()),
                static_cast<jlong>(maxArtworkCount_));
    }
    uint64_t totalBytes = 0U;
    for (const TagLib::VariantMap &picture : pictures) {
        bool valid = false;
        const TagLib::ByteVector data = picture.value("data").toByteVector(&valid);
        if (!valid) {
            throw NativeFailure(kInvalidArgument, operation,
                    "Every PICTURE record must contain binary data.");
        }
        const uint64_t size = static_cast<uint64_t>(data.size());
        if (validateForWrite && size == 0U) {
            throw NativeFailure(kInvalidArgument, operation,
                    "Artwork data must not be empty.");
        }
        if (size > maxArtworkBytes_) {
            throw NativeFailure(kResourceLimit, operation,
                    "An artwork record exceeds maxArtworkBytes.", 0,
                    "maxArtworkBytes", static_cast<jlong>(size),
                    static_cast<jlong>(maxArtworkBytes_));
        }
        if (size > maxTotalArtworkBytes_ - std::min(totalBytes, maxTotalArtworkBytes_)) {
            const uint64_t attempted = size > std::numeric_limits<uint64_t>::max() - totalBytes
                    ? std::numeric_limits<uint64_t>::max() : totalBytes + size;
            throw NativeFailure(kResourceLimit, operation,
                    "Artwork records exceed maxTotalArtworkBytes.", 0,
                    "maxTotalArtworkBytes", static_cast<jlong>(attempted),
                    static_cast<jlong>(maxTotalArtworkBytes_));
        }
        totalBytes += size;

        auto readText = [&](const char *key, bool required) -> std::string {
            if (!picture.contains(key)) {
                if (required) {
                    throw NativeFailure(kInvalidArgument, operation,
                            std::string("Every PICTURE record must contain ") + key + ".");
                }
                return {};
            }
            bool textValid = false;
            const TagLib::String text = picture.value(key).toString(&textValid);
            if (!textValid) {
                throw NativeFailure(kInvalidArgument, operation,
                        std::string("A PICTURE ") + key + " must be a string.");
            }
            return text.to8Bit(true);
        };

        const std::string mimeType = readText("mimeType", false);
        const std::string description = readText("description", false);
        const std::string pictureType = readText("pictureType", false);
        if (mimeType.size() > maxArtworkMimeBytes_) {
            throw NativeFailure(kResourceLimit, operation,
                    "An artwork MIME type exceeds maxArtworkMimeBytes.", 0,
                    "maxArtworkMimeBytes", static_cast<jlong>(mimeType.size()),
                    static_cast<jlong>(maxArtworkMimeBytes_));
        }
        if (description.size() > maxArtworkDescriptionBytes_) {
            throw NativeFailure(kResourceLimit, operation,
                    "An artwork description exceeds maxArtworkDescriptionBytes.", 0,
                    "maxArtworkDescriptionBytes", static_cast<jlong>(description.size()),
                    static_cast<jlong>(maxArtworkDescriptionBytes_));
        }
        if (mimeType.size() > maxTextFieldBytes_
                || description.size() > maxTextFieldBytes_
                || pictureType.size() > maxTextFieldBytes_) {
            const size_t actual = std::max({mimeType.size(), description.size(), pictureType.size()});
            throw NativeFailure(kResourceLimit, operation,
                    "Embedded picture metadata exceeded maxTextFieldBytes.", 0,
                    "maxTextFieldBytes", static_cast<jlong>(actual),
                    static_cast<jlong>(maxTextFieldBytes_));
        }
        if (validateForWrite) {
            if (mimeType.find('\0') != std::string::npos
                    || description.find('\0') != std::string::npos
                    || pictureType.find('\0') != std::string::npos) {
                throw NativeFailure(kInvalidArgument, operation,
                        "Artwork text fields must not contain NUL characters.");
            }
        }
    }
}


void NativeSession::validatePropertyMap(
        const TagLib::PropertyMap &properties,
        const char *operation
) const {
    uint64_t totalBytes = 0U;
    uint64_t fieldCount = 0U;
    auto validateText = [&](const TagLib::String &value) {
        const std::string utf8 = value.to8Bit(true);
        const uint64_t size = static_cast<uint64_t>(utf8.size());
        if (size > maxTextFieldBytes_) {
            throw NativeFailure(kResourceLimit, operation,
                    "A metadata text value exceeded maxTextFieldBytes.", 0,
                    "maxTextFieldBytes", static_cast<jlong>(size),
                    static_cast<jlong>(maxTextFieldBytes_));
        }
        if (size > maxMetadataBytes_ - std::min(totalBytes, maxMetadataBytes_)) {
            const uint64_t attempted = size > std::numeric_limits<uint64_t>::max() - totalBytes
                    ? std::numeric_limits<uint64_t>::max() : totalBytes + size;
            throw NativeFailure(kResourceLimit, operation,
                    "The metadata map exceeded maxMetadataBytes.", 0,
                    "maxMetadataBytes", static_cast<jlong>(attempted),
                    static_cast<jlong>(maxMetadataBytes_));
        }
        totalBytes += size;
        ++fieldCount;
        if (fieldCount > maxTextFields_) {
            throw NativeFailure(kResourceLimit, operation,
                    "The metadata map exceeded maxTextFields.", 0,
                    "maxTextFields", static_cast<jlong>(fieldCount),
                    static_cast<jlong>(maxTextFields_));
        }
    };

    for (auto iterator = properties.cbegin(); iterator != properties.cend(); ++iterator) {
        validateText(iterator->first);
        for (const TagLib::String &value : iterator->second) {
            validateText(value);
        }
    }
    for (const TagLib::String &unsupported : properties.unsupportedData()) {
        validateText(unsupported);
    }
}


void NativeSession::ensureUnambiguousPropertyView(const char *operation) const {
    const auto *tagUnion = dynamic_cast<const TagLib::TagUnion *>(file_->tag());
    if (tagUnion == nullptr) return;

    unsigned int nonEmptyTags = 0U;
    for (int index = 0; index < 3; ++index) {
        const TagLib::Tag *tag = tagUnion->tag(index);
        if (tag != nullptr && !tag->isEmpty()) {
            ++nonEmptyTags;
        }
    }
    if (nonEmptyTags > 1U) {
        throw NativeFailure(
                kInvalidArgument,
                operation,
                "Partial PropertyMap operations are unavailable when multiple tag families contain metadata; use the tag-family-aware API when it becomes available."
        );
    }
}


TagLib::PropertyMap NativeSession::applyProperties(
        const char *operation,
        const TagLib::PropertyMap &properties
) {
    // TagLib updates its in-memory tag model here; persistence is a separate phase.
    validateTrackerNameMutation(properties, TagLib::StringList(), operation);
    TagLib::PropertyMap effective = properties;
    preserveDerivedTrackerName(effective);
    saved_ = false;
    hasMutations_ = true;
    if (format_ == Format::MATROSKA) matroskaTagsModified_ = true;
    try {
        TagLib::PropertyMap unhandled = file_->setProperties(effective);
        verifyStream(operation);
        return unhandled;
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}


void NativeSession::removeUnsupportedProperties(const TagLib::StringList &keys) {
    ensureWritable("removeUnsupportedProperties");
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("removeUnsupportedProperties");

    const TagLib::PropertyMap current = file_->properties();
    verifyStream("removeUnsupportedProperties");
    for (const TagLib::String &key : keys) {
        bool found = false;
        for (const TagLib::String &unsupported : current.unsupportedData()) {
            if (unsupported == key) {
                found = true;
                break;
            }
        }
        if (!found) {
            throw NativeFailure(
                    kInvalidArgument,
                    "removeUnsupportedProperties",
                    "Every requested identifier must exist in the current unsupported-data snapshot."
            );
        }
    }

    saved_ = false;
    hasMutations_ = true;
    if (format_ == Format::MATROSKA) matroskaTagsModified_ = true;
    try {
        file_->removeUnsupportedProperties(keys);
        const TagLib::PropertyMap updated = file_->properties();
        verifyStream("removeUnsupportedProperties");
        for (const TagLib::String &key : keys) {
            for (const TagLib::String &unsupported : updated.unsupportedData()) {
                if (unsupported == key) {
                    throw NativeFailure(
                            kNativeException,
                            "removeUnsupportedProperties",
                            "TagLib did not remove a requested unsupported metadata entry."
                    );
                }
            }
        }
        verifyStream("removeUnsupportedProperties");
        saved_ = false;
        hasMutations_ = true;
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

} // namespace taglib_android::internal
