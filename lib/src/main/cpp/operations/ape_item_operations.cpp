#include "native_bridge_internal.h"
#include "formats/ape/ape_items.h"

#include "ape/apefooter.h"

#include <algorithm>
#include <limits>
#include <string>

namespace taglib_android::internal {
namespace {

bool addWithin(uint64_t amount, uint64_t maximum, uint64_t *total) {
    if (amount > maximum || *total > maximum - amount) return false;
    *total += amount;
    return true;
}

TagLib::APE::Tag *apeTag(NativeSession *session, bool create, const char *operation) {
    TagLib::Tag *base = create
            ? session->tagForType("APE_V2", true, operation)
            : session->tagForTypeIfPresent("APE_V2", operation);
    if (base == nullptr) return nullptr;
    auto *tag = dynamic_cast<TagLib::APE::Tag *>(base);
    if (tag == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The detected format did not expose a compatible APE tag.");
    }
    return tag;
}

void validateApeKey(
        const std::string &key,
        uint64_t maxTextFieldBytes,
        const char *operation
) {
    if (key.find('\0') != std::string::npos
            || static_cast<uint64_t>(key.size()) > maxTextFieldBytes) {
        throw NativeFailure(kResourceLimit, operation,
                "The APE item key contains NUL or exceeds maxTextFieldBytes.");
    }
    const TagLib::String value(key, TagLib::String::UTF8);
    if (!TagLib::APE::Tag::checkKey(value)) {
        throw NativeFailure(kInvalidArgument, operation,
                "APE item keys must contain 2..255 printable ASCII characters and must not be reserved.");
    }
}

uint64_t recordTextFieldCount(const NativeApeItemRecord &record) {
    return record.typeCode == 0
            ? static_cast<uint64_t>(record.textValues.size())
            : 1U;
}

uint64_t recordByteCount(const NativeApeItemRecord &record) {
    uint64_t total = static_cast<uint64_t>(record.key.size());
    auto add = [&total](uint64_t value) {
        if (value > std::numeric_limits<uint64_t>::max() - total) {
            total = std::numeric_limits<uint64_t>::max();
        } else {
            total += value;
        }
    };
    if (record.typeCode == 0) {
        for (const std::string &value : record.textValues) add(value.size());
        if (record.textValues.size() > 1U) add(record.textValues.size() - 1U);
    } else {
        add(record.binaryData.size());
    }
    return total;
}

void accountSourceItem(
        const TagLib::APE::Item &item,
        uint64_t maxTextFieldBytes,
        uint64_t maxMetadataBytes,
        uint64_t maxTextFields,
        uint64_t *totalBytes,
        uint64_t *totalFields,
        const char *operation
) {
    const std::string key = item.key().to8Bit(true);
    validateApeKey(key, maxTextFieldBytes, operation);
    uint64_t itemBytes = 0U;
    if (!addWithin(static_cast<uint64_t>(key.size()), maxMetadataBytes, &itemBytes)) {
        throw NativeFailure(kResourceLimit, operation,
                "APE item snapshots exceed maxMetadataBytes.");
    }

    uint64_t itemFields = 0U;
    const int typeCode = static_cast<int>(item.type());
    if (typeCode == 0) {
        const TagLib::StringList values = item.values();
        itemFields = static_cast<uint64_t>(values.size());
        if (itemFields > maxTextFields) {
            throw NativeFailure(kResourceLimit, operation,
                    "APE text values exceed maxTextFields.");
        }
        for (const TagLib::String &value : values) {
            const TagLib::ByteVector encoded = value.data(TagLib::String::UTF8);
            const uint64_t size = static_cast<uint64_t>(encoded.size());
            if (size > maxTextFieldBytes
                    || !addWithin(size, maxMetadataBytes, &itemBytes)) {
                throw NativeFailure(kResourceLimit, operation,
                        "An APE text value exceeds the configured metadata limits.");
            }
        }
        if (values.size() > 1U
                && !addWithin(static_cast<uint64_t>(values.size() - 1U),
                        maxMetadataBytes, &itemBytes)) {
            throw NativeFailure(kResourceLimit, operation,
                    "APE text separators exceed maxMetadataBytes.");
        }
    } else if (typeCode >= 1 && typeCode <= 3) {
        itemFields = 1U;
        const TagLib::ByteVector data = item.binaryData();
        const uint64_t size = static_cast<uint64_t>(data.size());
        if (!addWithin(size, maxMetadataBytes, &itemBytes)) {
            throw NativeFailure(kResourceLimit, operation,
                    "APE item data exceeds maxMetadataBytes.");
        }
    } else {
        throw NativeFailure(kInvalidArgument, operation,
                "TagLib returned an unsupported APE item type.");
    }

    if (!addWithin(itemBytes, maxMetadataBytes, totalBytes)
            || !addWithin(itemFields, maxTextFields, totalFields)) {
        throw NativeFailure(kResourceLimit, operation,
                "APE item snapshots exceed the configured metadata limits.");
    }
}

void validateRecord(
        const NativeApeItemRecord &record,
        uint64_t maxTextFieldBytes,
        uint64_t maxMetadataBytes,
        uint64_t maxTextFields,
        const char *operation,
        bool forWrite
) {
    validateApeKey(record.key, maxTextFieldBytes, operation);
    if (record.typeCode < 0 || record.typeCode > 3) {
        throw NativeFailure(kInvalidArgument, operation, "The APE item type code must be 0..3.");
    }
    if (record.typeCode == 0) {
        if (!record.binaryData.empty()) {
            throw NativeFailure(kInvalidArgument, operation,
                    "APE text items must not contain a binary payload.");
        }
        if (forWrite && (record.textValues.empty()
                || (record.textValues.size() == 1U && record.textValues.front().empty()))) {
            throw NativeFailure(kInvalidArgument, operation,
                    "APE text items must contain at least one non-empty text value.");
        }
        if (static_cast<uint64_t>(record.textValues.size()) > maxTextFields) {
            throw NativeFailure(kResourceLimit, operation,
                    "APE text values exceed maxTextFields.");
        }
        for (const std::string &value : record.textValues) {
            if (value.find('\0') != std::string::npos) {
                throw NativeFailure(kInvalidArgument, operation,
                        "APE text values must not contain embedded NUL characters.");
            }
            if (static_cast<uint64_t>(value.size()) > maxTextFieldBytes) {
                throw NativeFailure(kResourceLimit, operation,
                        "An APE text value exceeds maxTextFieldBytes.");
            }
        }
    } else if (record.typeCode == 1 || record.typeCode == 2) {
        if (!record.textValues.empty()) {
            throw NativeFailure(kInvalidArgument, operation,
                    "APE binary and locator items must not contain text values.");
        }
        if (forWrite && record.binaryData.empty()) {
            throw NativeFailure(kInvalidArgument, operation,
                    "APE binary and locator items must contain at least one byte.");
        }
        if (static_cast<uint64_t>(record.binaryData.size()) > maxMetadataBytes) {
            throw NativeFailure(kResourceLimit, operation,
                    "APE item data exceeds maxMetadataBytes.");
        }
    } else {
        if (!record.textValues.empty()) {
            throw NativeFailure(kInvalidArgument, operation,
                    "APE reserved items must not contain text values.");
        }
        if (static_cast<uint64_t>(record.binaryData.size()) > maxMetadataBytes) {
            throw NativeFailure(kResourceLimit, operation,
                    "APE reserved item data exceeds maxMetadataBytes.");
        }
    }
    if (recordByteCount(record) > maxMetadataBytes) {
        throw NativeFailure(kResourceLimit, operation,
                "APE item data exceeds maxMetadataBytes.");
    }
}

void validateSnapshotBudgets(
        const std::vector<NativeApeItemRecord> &items,
        uint64_t maxTextFieldBytes,
        uint64_t maxMetadataBytes,
        uint64_t maxTextFields,
        uint64_t maxContainerItemsPerLevel,
        uint64_t maxTotalContainerItems,
        const char *operation
) {
    const uint64_t count = static_cast<uint64_t>(items.size());
    if (count > maxContainerItemsPerLevel || count > maxTotalContainerItems) {
        throw NativeFailure(kResourceLimit, operation,
                "APE item count exceeds the configured container limits.");
    }
    uint64_t totalBytes = 0U;
    uint64_t totalFields = 0U;
    for (const NativeApeItemRecord &item : items) {
        validateRecord(item, maxTextFieldBytes, maxMetadataBytes, maxTextFields,
                operation, false);
        if (!addWithin(recordByteCount(item), maxMetadataBytes, &totalBytes)) {
            throw NativeFailure(kResourceLimit, operation,
                    "APE item snapshots exceed maxMetadataBytes.");
        }
        if (!addWithin(recordTextFieldCount(item), maxTextFields, &totalFields)) {
            throw NativeFailure(kResourceLimit, operation,
                    "APE item values exceed maxTextFields.");
        }
    }
}

std::vector<NativeApeItemRecord> snapshotItems(
        const TagLib::APE::Tag &tag,
        uint64_t maxTextFieldBytes,
        uint64_t maxMetadataBytes,
        uint64_t maxTextFields,
        uint64_t maxContainerItemsPerLevel,
        uint64_t maxTotalContainerItems,
        const char *operation
) {
    const TagLib::APE::ItemListMap &map = tag.itemListMap();
    if (static_cast<uint64_t>(map.size()) > maxContainerItemsPerLevel
            || static_cast<uint64_t>(map.size()) > maxTotalContainerItems) {
        throw NativeFailure(kResourceLimit, operation,
                "APE item count exceeds the configured container limits.");
    }
    std::vector<NativeApeItemRecord> result;
    result.reserve(map.size());
    uint64_t totalBytes = 0U;
    uint64_t totalFields = 0U;
    for (const auto &[key, item] : map) {
        (void) key;
        accountSourceItem(item, maxTextFieldBytes, maxMetadataBytes, maxTextFields,
                &totalBytes, &totalFields, operation);
        result.push_back(toNativeApeItemRecord(item));
    }
    validateSnapshotBudgets(result, maxTextFieldBytes, maxMetadataBytes, maxTextFields,
            maxContainerItemsPerLevel, maxTotalContainerItems, operation);
    return result;
}

} // namespace

std::vector<NativeApeItemRecord> NativeSession::apeItems() {
    ensureOpen("apeItems");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("apeItems");
    TagLib::APE::Tag *tag = apeTag(this, false, "apeItems");
    std::vector<NativeApeItemRecord> result;
    if (tag != nullptr) {
        result = snapshotItems(*tag, maxTextFieldBytes_, maxMetadataBytes_, maxTextFields_,
                maxContainerItemsPerLevel(), maxTotalContainerItems(), "apeItems");
    }
    verifyStream("apeItems");
    return result;
}

bool NativeSession::apeItem(const std::string &key, NativeApeItemRecord *result) {
    ensureOpen("apeItem");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("apeItem");
    validateApeKey(key, maxTextFieldBytes_, "apeItem");
    TagLib::APE::Tag *tag = apeTag(this, false, "apeItem");
    if (tag == nullptr) {
        verifyStream("apeItem");
        return false;
    }
    const TagLib::String normalizedKey = TagLib::String(key, TagLib::String::UTF8).upper();
    const auto &items = tag->itemListMap();
    const auto found = items.find(normalizedKey);
    if (found == items.end()) {
        verifyStream("apeItem");
        return false;
    }
    uint64_t totalBytes = 0U;
    uint64_t totalFields = 0U;
    accountSourceItem(found->second, maxTextFieldBytes_, maxMetadataBytes_, maxTextFields_,
            &totalBytes, &totalFields, "apeItem");
    *result = toNativeApeItemRecord(found->second);
    validateRecord(*result, maxTextFieldBytes_, maxMetadataBytes_, maxTextFields_,
            "apeItem", false);
    verifyStream("apeItem");
    return true;
}

void NativeSession::setApeItem(const NativeApeItemRecord &item) {
    ensureWritable("setApeItem");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("setApeItem");
    validateRecord(item, maxTextFieldBytes_, maxMetadataBytes_, maxTextFields_,
            "setApeItem", true);

    TagLib::APE::Tag *existingTag = apeTag(this, false, "setApeItem");
    const TagLib::APE::ItemListMap *current = existingTag != nullptr
            ? &existingTag->itemListMap() : nullptr;
    const TagLib::String key(item.key, TagLib::String::UTF8);
    const TagLib::String normalizedKey = key.upper();
    bool replacing = false;
    if (current != nullptr) {
        const auto old = current->find(normalizedKey);
        replacing = old != current->end();
        if (replacing && old->second.isReadOnly()) {
            throw NativeFailure(kInvalidArgument, "setApeItem",
                    "A read-only APE item cannot be replaced.");
        }
    }

    std::vector<NativeApeItemRecord> candidate;
    if (existingTag != nullptr) {
        candidate = snapshotItems(*existingTag, maxTextFieldBytes_, maxMetadataBytes_,
                maxTextFields_, maxContainerItemsPerLevel(), maxTotalContainerItems(),
                "setApeItem");
        candidate.erase(std::remove_if(candidate.begin(), candidate.end(),
                [&normalizedKey](const NativeApeItemRecord &existingItem) {
                    return TagLib::String(existingItem.key, TagLib::String::UTF8).upper()
                            == normalizedKey;
                }), candidate.end());
    }
    candidate.push_back(item);
    validateSnapshotBudgets(candidate, maxTextFieldBytes_, maxMetadataBytes_, maxTextFields_,
            maxContainerItemsPerLevel(), maxTotalContainerItems(), "setApeItem");

    TagLib::APE::Tag *tag = existingTag;
    bool mutationStarted = false;
    try {
        if (tag == nullptr) {
            mutationStarted = true;
            tag = apeTag(this, true, "setApeItem");
        }
        mutationStarted = true;
        tag->setItem(key, fromNativeApeItemRecord(item));
        const auto &updated = tag->itemListMap();
        const auto inserted = updated.find(normalizedKey);
        if (inserted == updated.end()) {
            throw NativeFailure(kNativeUnknown, "setApeItem",
                    "TagLib did not retain the requested APE item.");
        }
        const NativeApeItemRecord actual = toNativeApeItemRecord(inserted->second);
        if (actual.typeCode != item.typeCode || actual.readOnly != item.readOnly
                || actual.textValues != item.textValues || actual.binaryData != item.binaryData) {
            throw NativeFailure(kNativeUnknown, "setApeItem",
                    "TagLib did not preserve the requested APE item value.");
        }
        saved_ = false;
        hasMutations_ = true;
        verifyStream("setApeItem");
    } catch (...) {
        if (mutationStarted) writeFailed_ = true;
        throw;
    }
}

void NativeSession::removeApeItem(const std::string &key) {
    ensureWritable("removeApeItem");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("removeApeItem");
    validateApeKey(key, maxTextFieldBytes_, "removeApeItem");
    TagLib::APE::Tag *tag = apeTag(this, false, "removeApeItem");
    if (tag == nullptr) {
        throw NativeFailure(kInvalidArgument, "removeApeItem",
                "The requested APE item does not exist.");
    }
    const TagLib::String normalizedKey = TagLib::String(key, TagLib::String::UTF8).upper();
    const auto &current = tag->itemListMap();
    const auto found = current.find(normalizedKey);
    if (found == current.end()) {
        throw NativeFailure(kInvalidArgument, "removeApeItem",
                "The requested APE item does not exist.");
    }
    if (found->second.isReadOnly()) {
        throw NativeFailure(kInvalidArgument, "removeApeItem",
                "A read-only APE item cannot be removed individually.");
    }
    try {
        tag->removeItem(normalizedKey);
        if (tag->itemListMap().find(normalizedKey) != tag->itemListMap().end()) {
            throw NativeFailure(kNativeUnknown, "removeApeItem",
                    "TagLib did not remove the requested APE item.");
        }
        saved_ = false;
        hasMutations_ = true;
        verifyStream("removeApeItem");
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

bool NativeSession::apeTagInfo(NativeApeTagInfoRecord *result) {
    ensureOpen("apeTagInfo");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("apeTagInfo");
    const std::vector<std::string> available = availableTagTypes();
    if (std::find(available.begin(), available.end(), "APE_V2") == available.end()) {
        verifyStream("apeTagInfo");
        return false;
    }
    result->presentInSource = hasTag("APE_V2");
    TagLib::APE::Tag *tag = apeTag(this, false, "apeTagInfo");
    if (tag != nullptr) {
        const TagLib::APE::ItemListMap &items = tag->itemListMap();
        if (static_cast<uint64_t>(items.size()) > maxContainerItemsPerLevel()
                || static_cast<uint64_t>(items.size()) > maxTotalContainerItems()) {
            throw NativeFailure(kResourceLimit, "apeTagInfo",
                    "APE item count exceeds the configured container limits.");
        }
        if (items.size() > static_cast<size_t>(std::numeric_limits<jint>::max())) {
            throw NativeFailure(kResourceLimit, "apeTagInfo", "APE item count exceeds JNI limits.");
        }
        result->parsedItemCount = static_cast<jint>(items.size());
        const TagLib::APE::Footer *footer = tag->footer();
        if (footer != nullptr && result->presentInSource && footer->version() > 0U) {
            result->footerVersion = static_cast<jint>(footer->version());
            result->headerPresent = footer->headerPresent() ? 1 : 0;
            result->footerPresent = footer->footerPresent() ? 1 : 0;
            const unsigned int declaredItemCount = footer->itemCount();
            result->declaredItemCount = declaredItemCount
                    <= static_cast<unsigned int>(std::numeric_limits<jint>::max())
                    ? static_cast<jint>(declaredItemCount) : -1;
            result->tagSizeBytes = static_cast<jlong>(footer->tagSize());
            result->completeTagSizeBytes = static_cast<jlong>(footer->completeTagSize());
        }
    }
    verifyStream("apeTagInfo");
    return true;
}

} // namespace taglib_android::internal
