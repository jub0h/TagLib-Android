#include "native_bridge_internal.h"

namespace taglib_android::internal {

NativeTagFamilyRecord NativeSession::tagFamilySnapshot(
        const std::string &typeName,
        const char *operation
) {
    ensureOpen(operation);
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);
    NativeTagFamilyRecord record;
    record.typeName = typeName;
    record.presentInSource = std::find(
            sourcePresentTagTypes_.begin(), sourcePresentTagTypes_.end(), typeName
    ) != sourcePresentTagTypes_.end();
    TagLib::Tag *tag = nullptr;
    try {
        tag = tagForType(typeName, false, operation);
    } catch (const NativeFailure &) {
        // A family may be supported but absent; expose an empty snapshot.
    }
    if (tag != nullptr) {
        const TagLib::PropertyMap properties = tag->properties();
        uint64_t totalBytes = 0U;
        uint64_t fieldCount = 0U;
        auto addText = [&](const TagLib::String &value) -> std::string {
            const std::string utf8 = value.to8Bit(true);
            const uint64_t size = static_cast<uint64_t>(utf8.size());
            if (size > maxTextFieldBytes_) {
                throw NativeFailure(kResourceLimit, operation,
                        "A tag-family text value exceeded maxTextFieldBytes.", 0,
                        "maxTextFieldBytes", static_cast<jlong>(size),
                        static_cast<jlong>(maxTextFieldBytes_));
            }
            if (size > maxMetadataBytes_ - std::min(totalBytes, maxMetadataBytes_)) {
                const uint64_t attempted = size > std::numeric_limits<uint64_t>::max() - totalBytes
                        ? std::numeric_limits<uint64_t>::max() : totalBytes + size;
                throw NativeFailure(kResourceLimit, operation,
                        "A tag-family snapshot exceeded maxMetadataBytes.", 0,
                        "maxMetadataBytes", static_cast<jlong>(attempted),
                        static_cast<jlong>(maxMetadataBytes_));
            }
            totalBytes += size;
            if (++fieldCount > maxTextFields_) {
                throw NativeFailure(kResourceLimit, operation,
                        "A tag-family snapshot exceeded maxTextFields.", 0,
                        "maxTextFields", static_cast<jlong>(fieldCount),
                        static_cast<jlong>(maxTextFields_));
            }
            return utf8;
        };
        for (auto it = properties.cbegin(); it != properties.cend(); ++it) {
            record.metadata.keys.push_back(addText(it->first));
            std::vector<std::string> row;
            for (const TagLib::String &value : it->second) row.push_back(addText(value));
            record.metadata.values.push_back(std::move(row));
        }
        for (const TagLib::String &value : properties.unsupportedData()) {
            record.metadata.unsupported.push_back(addText(value));
        }
        const TagLib::StringList complexKeys = tag->complexPropertyKeys();
        if (static_cast<uint64_t>(complexKeys.size()) > maxContainerItemsPerLevel()) {
            throw NativeFailure(kResourceLimit, operation,
                    "Tag-family complex-property keys exceed maxContainerItemsPerLevel.", 0,
                    "maxContainerItemsPerLevel", static_cast<jlong>(complexKeys.size()),
                    static_cast<jlong>(maxContainerItemsPerLevel()));
        }
        for (const TagLib::String &key : complexKeys) {
            record.complexPropertyKeys.push_back(addText(key));
        }
    }
    verifyStream(operation);
    return record;
}


std::vector<NativeTagFamilyRecord> NativeSession::tagFamilySnapshots() {
    ensureOpen("tagSnapshots");
    std::vector<NativeTagFamilyRecord> result;
    const std::vector<std::string> available = availableTagTypes();
    result.reserve(available.size());
    uint64_t totalBytes = 0U;
    uint64_t totalFields = 0U;
    for (const std::string &typeName : available) {
        NativeTagFamilyRecord record = tagFamilySnapshot(typeName, "tagSnapshots");
        auto account = [&](const std::string &value) {
            const uint64_t size = static_cast<uint64_t>(value.size());
            if (size > maxMetadataBytes_ - std::min(totalBytes, maxMetadataBytes_)) {
                const uint64_t attempted = size > std::numeric_limits<uint64_t>::max() - totalBytes
                        ? std::numeric_limits<uint64_t>::max() : totalBytes + size;
                throw NativeFailure(kResourceLimit, "tagSnapshots",
                        "The combined tag-family snapshots exceeded maxMetadataBytes.", 0,
                        "maxMetadataBytes", static_cast<jlong>(attempted),
                        static_cast<jlong>(maxMetadataBytes_));
            }
            totalBytes += size;
            if (++totalFields > maxTextFields_) {
                throw NativeFailure(kResourceLimit, "tagSnapshots",
                        "The combined tag-family snapshots exceeded maxTextFields.", 0,
                        "maxTextFields", static_cast<jlong>(totalFields),
                        static_cast<jlong>(maxTextFields_));
            }
        };
        for (const std::string &key : record.metadata.keys) account(key);
        for (const auto &row : record.metadata.values) for (const std::string &value : row) account(value);
        for (const std::string &value : record.metadata.unsupported) account(value);
        for (const std::string &value : record.complexPropertyKeys) account(value);
        result.push_back(std::move(record));
    }
    return result;
}


TagLib::PropertyMap NativeSession::mutateTagProperties(
        const std::string &typeName,
        const char *operation,
        int mode,
        const TagLib::PropertyMap &input,
        const TagLib::StringList &removeKeys
) {
    ensureWritable(operation);
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);
    TagLib::Tag *tag = tagForType(typeName, false, operation);
    if (typeName == "TRACKER_METADATA") {
        validateTrackerNameMutation(input, removeKeys, operation);
    }
    if ((mode == 1 && input.isEmpty()) || (mode == 3 && removeKeys.isEmpty())) {
        return TagLib::PropertyMap();
    }
    auto *id3v1Tag = typeName == "ID3V1"
            ? dynamic_cast<TagLib::ID3v1::Tag *>(tag) : nullptr;
    const unsigned int originalId3v1Genre = id3v1Tag != nullptr
            ? id3v1Tag->genreNumber() : 255U;
    bool explicitlyChangesId3v1Genre = mode == 0;
    if (id3v1Tag != nullptr && mode == 1) {
        for (auto iterator = input.cbegin(); iterator != input.cend(); ++iterator) {
            if (iterator->first.upper() == "GENRE") {
                explicitlyChangesId3v1Genre = true;
                break;
            }
        }
    } else if (id3v1Tag != nullptr && mode == 2) {
        for (auto iterator = input.cbegin(); iterator != input.cend(); ++iterator) {
            if (iterator->first.upper() == "GENRE" && !iterator->second.isEmpty()) {
                explicitlyChangesId3v1Genre = true;
                break;
            }
        }
    } else if (id3v1Tag != nullptr && mode == 3) {
        for (const TagLib::String &key : removeKeys) {
            if (key.upper() == "GENRE") {
                explicitlyChangesId3v1Genre = true;
                break;
            }
        }
    }
    const bool preserveId3v1Genre = id3v1Tag != nullptr
            && !explicitlyChangesId3v1Genre;
    if (mode == 2) {
        bool hasValues = false;
        for (auto it = input.cbegin(); it != input.cend(); ++it) {
            if (!it->second.isEmpty()) { hasValues = true; break; }
        }
        if (!hasValues) return TagLib::PropertyMap();
    }
    TagLib::PropertyMap updated = input;
    if (mode != 0) {
        updated = tag->properties();
        verifyStream(operation);
        if (mode == 1) {
            for (auto it = input.cbegin(); it != input.cend(); ++it) {
                if (it->second.isEmpty()) updated.erase(it->first);
                else updated.replace(it->first, it->second);
            }
        } else if (mode == 2) {
            for (auto it = input.cbegin(); it != input.cend(); ++it) {
                if (!it->second.isEmpty()) updated.insert(it->first, it->second);
            }
        } else if (mode == 3) {
            for (const TagLib::String &key : removeKeys) updated.erase(key);
        }
    }
    if (typeName == "TRACKER_METADATA") {
        preserveDerivedTrackerName(updated);
    }
    validatePropertyMap(updated, operation);
    if (typeName == "ID3V1") {
        validateId3v1PropertyMap(updated, operation);
    }
    saved_ = false;
    hasMutations_ = true;
    try {
        TagLib::PropertyMap unhandled = tag->setProperties(updated);
        if (format_ == Format::MP4 && typeName == "MP4_ITEM_LIST"
                && mode != 3 && !tag->properties().isEmpty()) {
            markMp4TagModified();
        }
        if (preserveId3v1Genre) {
            id3v1Tag->setGenreNumber(originalId3v1Genre);
        }
        verifyStream(operation);
        return unhandled;
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}


void NativeSession::removeTagUnsupportedProperties(
        const std::string &typeName,
        const TagLib::StringList &keys
) {
    ensureWritable("removeTagUnsupportedProperties");
    TagLib::Tag *tag = tagForType(typeName, false, "removeTagUnsupportedProperties");
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("removeTagUnsupportedProperties");
    if (keys.isEmpty()) return;
    const TagLib::PropertyMap current = tag->properties();
    verifyStream("removeTagUnsupportedProperties");
    for (const TagLib::String &key : keys) {
        bool found = false;
        for (const TagLib::String &unsupported : current.unsupportedData()) {
            if (unsupported == key) { found = true; break; }
        }
        if (!found) throw NativeFailure(kInvalidArgument, "removeTagUnsupportedProperties",
                "Every requested identifier must exist in this tag family's unsupported-data snapshot.");
    }
    saved_ = false;
    hasMutations_ = true;
    try {
        tag->removeUnsupportedProperties(keys);
        const TagLib::PropertyMap updated = tag->properties();
        verifyStream("removeTagUnsupportedProperties");
        for (const TagLib::String &key : keys) {
            for (const TagLib::String &unsupported : updated.unsupportedData()) {
                if (unsupported == key) throw NativeFailure(kNativeException,
                        "removeTagUnsupportedProperties",
                        "TagLib did not remove a requested unsupported metadata entry.");
            }
        }
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}


TagLib::StringList NativeSession::tagComplexPropertyKeys(const std::string &typeName) {
    ensureOpen("tagComplexPropertyKeys");
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("tagComplexPropertyKeys");
    TagLib::Tag *tag = tagForTypeIfPresent(typeName, "tagComplexPropertyKeys");
    if (tag == nullptr) return TagLib::StringList();
    const TagLib::StringList result = tag->complexPropertyKeys();
    verifyStream("tagComplexPropertyKeys");
    if (static_cast<uint64_t>(result.size()) > maxContainerItemsPerLevel()) {
        throw NativeFailure(kResourceLimit, "tagComplexPropertyKeys",
                "Tag-family complex-property keys exceed maxContainerItemsPerLevel.", 0,
                "maxContainerItemsPerLevel", static_cast<jlong>(result.size()),
                static_cast<jlong>(maxContainerItemsPerLevel()));
    }
    return result;
}


TagLib::List<TagLib::VariantMap> NativeSession::tagComplexProperties(
        const std::string &typeName, const TagLib::String &key
) {
    ensureOpen("tagComplexProperties");
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("tagComplexProperties");
    ensureSupportedComplexKey(key, "tagComplexProperties");
    TagLib::Tag *tag = tagForTypeIfPresent(typeName, "tagComplexProperties");
    if (tag == nullptr) return TagLib::List<TagLib::VariantMap>();
    const TagLib::List<TagLib::VariantMap> result = tag->complexProperties(key);
    verifyStream("tagComplexProperties");
    if (static_cast<uint64_t>(result.size()) > maxContainerItemsPerLevel()) {
        throw NativeFailure(kResourceLimit, "tagComplexProperties",
                "Tag-family complex-property records exceed maxContainerItemsPerLevel.", 0,
                "maxContainerItemsPerLevel", static_cast<jlong>(result.size()),
                static_cast<jlong>(maxContainerItemsPerLevel()));
    }
    if (key.upper() == "PICTURE") {
        validateArtworkRecords(result, "tagComplexProperties");
    }
    return result;
}


bool NativeSession::setTagComplexProperties(
        const std::string &typeName,
        const TagLib::String &key,
        const TagLib::List<TagLib::VariantMap> &values
) {
    ensureWritable("setTagComplexProperties");
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("setTagComplexProperties");
    ensureSupportedComplexKey(key, "setTagComplexProperties");
    TagLib::Tag *tag = tagForType(typeName, false, "setTagComplexProperties");
    validateComplexPropertiesSnapshot(values, *this, "setTagComplexProperties");
    if (key.upper() == "PICTURE") {
        validateArtworkRecords(values, "setTagComplexProperties", true);
    }
    saved_ = false;
    hasMutations_ = true;
    try {
        const bool applied = tag->setComplexProperties(key, values);
        if (applied && !values.isEmpty() && format_ == Format::MP4
                && typeName == "MP4_ITEM_LIST") {
            markMp4TagModified();
        }
        verifyStream("setTagComplexProperties");
        return applied;
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

} // namespace taglib_android::internal
