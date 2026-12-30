#include "native_bridge_internal.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace taglib_android::internal {
namespace {

constexpr int kMp4Bool = 0;
constexpr int kMp4Int = 1;
constexpr int kMp4IntPair = 2;
constexpr int kMp4Byte = 3;
constexpr int kMp4UInt = 4;
constexpr int kMp4LongLong = 5;
constexpr int kMp4StringList = 6;
constexpr int kMp4ByteVectorList = 7;
constexpr int kMp4CoverArtList = 8;
constexpr int kMp4Stem = 9;
constexpr int kMp4Opaque = 10;

TagLib::MP4::Tag *mp4Tag(TagLib::File *nativeFile, Format format, const char *operation) {
    if (format != Format::MP4) {
        throw NativeFailure(kInvalidArgument, operation,
                "The requested operation is available only for MP4 sessions.");
    }
    auto *file = dynamic_cast<TagLib::MP4::File *>(nativeFile);
    if (file == nullptr || file->tag() == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The MP4 parser did not expose an MP4 tag.");
    }
    return file->tag();
}

bool addWithin(uint64_t amount, uint64_t maximum, uint64_t *total) {
    if (amount > maximum || *total > maximum - amount) {
        return false;
    }
    *total += amount;
    return true;
}

uint64_t recordBytes(const NativeMp4ItemRecord &record) {
    uint64_t total = static_cast<uint64_t>(record.key.size());
    for (const auto &value : record.stringValues) {
        if (value.size() > std::numeric_limits<uint64_t>::max() - total) {
            return std::numeric_limits<uint64_t>::max();
        }
        total += static_cast<uint64_t>(value.size());
    }
    for (const auto &value : record.binaryValues) {
        if (value.size() > std::numeric_limits<uint64_t>::max() - total) {
            return std::numeric_limits<uint64_t>::max();
        }
        total += static_cast<uint64_t>(value.size());
    }
    for (const auto &cover : record.coverArts) {
        if (cover.data.size() > std::numeric_limits<uint64_t>::max() - total) {
            return std::numeric_limits<uint64_t>::max();
        }
        total += static_cast<uint64_t>(cover.data.size());
    }
    return total;
}

uint64_t recordArtworkCount(const NativeMp4ItemRecord &record) {
    return static_cast<uint64_t>(record.coverArts.size());
}

bool recordCompatible(const NativeMp4ItemRecord &record, const std::string &handler) {
    switch (record.typeCode) {
        case kMp4Bool: return handler == "BOOL";
        case kMp4Int: return handler == "INT" || handler == "TEXT_OR_INT" || handler == "GNRE";
        case kMp4IntPair: return handler == "INT_PAIR" || handler == "INT_PAIR_NO_TRAILING";
        case kMp4Byte: return handler == "BYTE";
        case kMp4UInt: return handler == "UINT";
        case kMp4LongLong: return handler == "LONG_LONG";
        case kMp4StringList:
            return handler == "TEXT" || handler == "TEXT_IMPLICIT"
                    || handler == "TEXT_OR_INT" || handler == "FREE_FORM";
        case kMp4ByteVectorList: return handler == "FREE_FORM";
        case kMp4CoverArtList: return handler == "COVER_ART";
        case kMp4Stem: return handler == "STEM";
        case kMp4Opaque: return true;
        default: return false;
    }
}

void validateMp4Key(
        const std::string &key,
        uint64_t maxTextFieldBytes,
        const char *operation
) {
    if (key.empty() || key.find('\0') != std::string::npos
            || static_cast<uint64_t>(key.size()) > maxTextFieldBytes) {
        throw NativeFailure(kInvalidArgument, operation,
                "The MP4 item key is empty, contains NUL, or exceeds maxTextFieldBytes.");
    }

    const TagLib::String tagKey(key, TagLib::String::UTF8);
    if (tagKey.startsWith("----:")) {
        const TagLib::StringList parts = TagLib::StringList::split(tagKey, ":");
        if (parts.size() != 3U || parts[1].isEmpty() || parts[2].isEmpty()) {
            throw NativeFailure(kInvalidArgument, operation,
                    "Free-form MP4 keys must use the form ----:mean:name.");
        }
        return;
    }

    if (!tagKey.isLatin1() || tagKey.data(TagLib::String::Latin1).size() != 4U
            || tagKey == "----") {
        throw NativeFailure(kInvalidArgument, operation,
                "MP4 item keys must be four Latin-1 bytes or a valid free-form key.");
    }
}

uint64_t textFieldCount(const NativeMp4ItemRecord &record) {
    return 1U + static_cast<uint64_t>(record.stringValues.size())
            + static_cast<uint64_t>(record.binaryValues.size())
            + static_cast<uint64_t>(record.coverArts.size());
}

void validateTextField(
        const std::string &value,
        uint64_t maximumFieldBytes,
        const char *operation
) {
    if (value.find('\0') != std::string::npos
            || static_cast<uint64_t>(value.size()) > maximumFieldBytes) {
        throw NativeFailure(kResourceLimit, operation,
                "An MP4 item text value contains NUL or exceeds maxTextFieldBytes.", 0,
                "maxTextFieldBytes", static_cast<jlong>(value.size()),
                static_cast<jlong>(maximumFieldBytes));
    }
}

} // namespace

std::vector<NativeMp4ItemRecord> NativeSession::mp4Items() {
    ensureOpen("mp4Items");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("mp4Items");
    TagLib::MP4::Tag *tag = mp4Tag(file_.get(), format_, "mp4Items");
    const TagLib::MP4::ItemMap &items = tag->itemMap();
    if (static_cast<uint64_t>(items.size()) > maxTextFields_) {
        throw NativeFailure(kResourceLimit, "mp4Items",
                "The MP4 item count exceeds maxTextFields.", 0,
                "maxTextFields", static_cast<jlong>(items.size()),
                static_cast<jlong>(maxTextFields_));
    }

    std::vector<NativeMp4ItemRecord> result;
    result.reserve(static_cast<size_t>(items.size()));
    uint64_t totalBytes = 0U;
    uint64_t totalTextFields = 0U;
    uint64_t totalArtworkCount = 0U;
    uint64_t totalArtworkBytes = 0U;
    for (const auto &[key, value] : items) {
        NativeMp4ItemRecord record = toNativeMp4ItemRecord(key, value);
        validateTextField(record.key, maxTextFieldBytes_, "mp4Items");
        if (!addWithin(textFieldCount(record), maxTextFields_, &totalTextFields)) {
            throw NativeFailure(kResourceLimit, "mp4Items",
                    "The MP4 item text-field count exceeds maxTextFields.", 0,
                    "maxTextFields", static_cast<jlong>(totalTextFields + textFieldCount(record)),
                    static_cast<jlong>(maxTextFields_));
        }
        for (const auto &text : record.stringValues) {
            validateTextField(text, maxTextFieldBytes_, "mp4Items");
        }
        const uint64_t bytes = recordBytes(record);
        if (!addWithin(bytes, maxMetadataBytes_, &totalBytes)) {
            throw NativeFailure(kResourceLimit, "mp4Items",
                    "The MP4 item snapshots exceed maxMetadataBytes.", 0,
                    "maxMetadataBytes", static_cast<jlong>(totalBytes + bytes),
                    static_cast<jlong>(maxMetadataBytes_));
        }
        if (!addWithin(recordArtworkCount(record), maxArtworkCount_, &totalArtworkCount)) {
            throw NativeFailure(kResourceLimit, "mp4Items",
                    "The MP4 cover-art count exceeds maxArtworkCount.", 0,
                    "maxArtworkCount", static_cast<jlong>(totalArtworkCount + recordArtworkCount(record)),
                    static_cast<jlong>(maxArtworkCount_));
        }
        for (const auto &cover : record.coverArts) {
            const uint64_t size = static_cast<uint64_t>(cover.data.size());
            if (size > maxArtworkBytes_
                    || !addWithin(size, maxTotalArtworkBytes_, &totalArtworkBytes)) {
                throw NativeFailure(kResourceLimit, "mp4Items",
                        "The MP4 cover-art payload exceeds its configured artwork budget.", 0,
                        "maxTotalArtworkBytes", static_cast<jlong>(totalArtworkBytes + size),
                        static_cast<jlong>(maxTotalArtworkBytes_));
            }
        }
        result.push_back(std::move(record));
    }
    verifyBudgetState("mp4Items");
    verifyStream("mp4Items");
    return result;
}

bool NativeSession::mp4Item(const std::string &key, NativeMp4ItemRecord *result) {
    ensureOpen("mp4Item");
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, "mp4Item", "The MP4 item result is invalid.");
    }
    validateMp4Key(key, maxTextFieldBytes_, "mp4Item");
    const std::vector<NativeMp4ItemRecord> items = mp4Items();
    const auto found = std::find_if(items.begin(), items.end(), [&](const auto &item) {
        return item.key == key;
    });
    if (found == items.end()) {
        return false;
    }
    *result = *found;
    return true;
}

std::string NativeSession::mp4ItemHandler(const std::string &key) {
    ensureOpen("mp4ItemHandler");
    validateMp4Key(key, maxTextFieldBytes_, "mp4ItemHandler");
    if (format_ != Format::MP4) {
        throw NativeFailure(kInvalidArgument, "mp4ItemHandler",
                "The requested operation is available only for MP4 sessions.");
    }
    return Mp4ItemFactory::instance().handlerName(
            TagLib::String(key, TagLib::String::UTF8));
}

void NativeSession::setMp4Item(const NativeMp4ItemRecord &item) {
    ensureWritable("setMp4Item");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("setMp4Item");
    validateMp4Key(item.key, maxTextFieldBytes_, "setMp4Item");
    const TagLib::String key(item.key, TagLib::String::UTF8);
    const std::string handler = Mp4ItemFactory::instance().handlerName(key);
    if (!recordCompatible(item, handler)) {
        throw NativeFailure(kInvalidArgument, "setMp4Item",
                "The MP4 item value type is incompatible with the TagLib ItemFactory handler.");
    }
    if (handler == "FREE_FORM" && item.typeCode == kMp4StringList
            && item.atomDataType != 1 && item.atomDataType != 255) {
        throw NativeFailure(kInvalidArgument, "setMp4Item",
                "Free-form string lists require UTF-8 or an undefined atom data type.");
    }
    if (handler == "FREE_FORM" && item.typeCode == kMp4ByteVectorList
            && item.atomDataType == 1) {
        throw NativeFailure(kInvalidArgument, "setMp4Item",
                "Free-form binary lists cannot use the UTF-8 atom data type.");
    }

    if (item.typeCode == kMp4Int) {
        if (item.numericValues.size() != 1U
                || item.numericValues.front() < -32768 || item.numericValues.front() > 32767) {
            throw NativeFailure(kInvalidArgument, "setMp4Item",
                    "MP4 integer handlers require one signed 16-bit value.");
        }
        if (item.key == "gnre"
                && (item.numericValues.front() < 1 || item.numericValues.front() > 192)) {
            throw NativeFailure(kInvalidArgument, "setMp4Item",
                    "The gnre handler accepts only TagLib 2.3.2 genre indices from 1 through 192.");
        }
    } else if (item.typeCode == kMp4IntPair) {
        if (item.numericValues.size() != 2U
                || std::any_of(item.numericValues.begin(), item.numericValues.end(), [](int64_t value) {
                    return value < -32768 || value > 32767;
                })) {
            throw NativeFailure(kInvalidArgument, "setMp4Item",
                    "MP4 integer pairs require two signed 16-bit values.");
        }
    } else if (item.typeCode == kMp4Byte) {
        if (item.numericValues.size() != 1U
                || item.numericValues.front() < 0 || item.numericValues.front() > 255) {
            throw NativeFailure(kInvalidArgument, "setMp4Item",
                    "MP4 byte items require one unsigned 8-bit value.");
        }
    } else if (item.typeCode == kMp4UInt) {
        if (item.numericValues.size() != 1U
                || item.numericValues.front() < 0
                || static_cast<uint64_t>(item.numericValues.front()) > 0xFFFFFFFFULL) {
            throw NativeFailure(kInvalidArgument, "setMp4Item",
                    "MP4 UInt items require one unsigned 32-bit value.");
        }
    } else if (item.typeCode == kMp4LongLong && item.numericValues.size() != 1U) {
        throw NativeFailure(kInvalidArgument, "setMp4Item",
                "MP4 LongLong items require exactly one signed 64-bit value.");
    } else if (item.typeCode == kMp4StringList) {
        if (item.stringValues.empty()) {
            throw NativeFailure(kInvalidArgument, "setMp4Item",
                    "MP4 string-list items must contain at least one value.");
        }
        for (const auto &value : item.stringValues) {
            validateTextField(value, maxTextFieldBytes_, "setMp4Item");
        }
    } else if (item.typeCode == kMp4ByteVectorList) {
        if (item.binaryValues.empty() || handler != "FREE_FORM") {
            throw NativeFailure(kInvalidArgument, "setMp4Item",
                    "Binary MP4 item lists require a free-form item key and at least one value.");
        }
    } else if (item.typeCode == kMp4CoverArtList) {
        if (item.coverArts.empty() || handler != "COVER_ART") {
            throw NativeFailure(kInvalidArgument, "setMp4Item",
                    "Cover-art values are valid only for the covr item and must not be empty.");
        }
        for (const auto &cover : item.coverArts) {
            if (cover.data.empty()) {
                throw NativeFailure(kInvalidArgument, "setMp4Item",
                        "MP4 cover-art payloads must not be empty.");
            }
            switch (cover.format) {
                case 0: // Unknown
                case 12: // GIF
                case 13: // JPEG
                case 14: // PNG
                case 27: // BMP
                    break;
                default:
                    throw NativeFailure(kInvalidArgument, "setMp4Item",
                            "The MP4 cover-art format is not supported by TagLib 2.3.2.");
            }
        }
    } else if (item.typeCode == kMp4Stem
            && (item.key != "stem" || item.binaryValues.size() != 1U
                || item.atomDataType != 255)) {
        throw NativeFailure(kInvalidArgument, "setMp4Item",
                "STEM values require the stem key, one payload, and the default atom data type.");
    } else if (item.typeCode == kMp4Opaque
            && (item.binaryValues.size() != 1U || item.atomDataType != -1)) {
        throw NativeFailure(kInvalidArgument, "setMp4Item",
                "Opaque MP4 values require one raw payload and atomDataType=-1.");
    }

    NativeMp4ItemRecord normalized = item;
    normalized.handler = handler;
    const uint64_t newBytes = recordBytes(normalized);
    if (newBytes > maxMetadataBytes_) {
        throw NativeFailure(kResourceLimit, "setMp4Item",
                "The MP4 item exceeds maxMetadataBytes.", 0,
                "maxMetadataBytes", static_cast<jlong>(newBytes),
                static_cast<jlong>(maxMetadataBytes_));
    }
    const std::vector<NativeMp4ItemRecord> existing = mp4Items();
    uint64_t existingBytes = 0U;
    uint64_t existingFields = 0U;
    uint64_t existingArtCount = 0U;
    uint64_t existingArtBytes = 0U;
    bool replacing = false;
    for (const auto &current : existing) {
        if (current.key == item.key) {
            replacing = true;
            continue;
        }
        addWithin(recordBytes(current), std::numeric_limits<uint64_t>::max(), &existingBytes);
        addWithin(textFieldCount(current), std::numeric_limits<uint64_t>::max(), &existingFields);
        addWithin(recordArtworkCount(current), std::numeric_limits<uint64_t>::max(), &existingArtCount);
        for (const auto &cover : current.coverArts) {
            addWithin(static_cast<uint64_t>(cover.data.size()),
                    std::numeric_limits<uint64_t>::max(), &existingArtBytes);
        }
    }
    if (!replacing && existing.size() >= maxTextFields_) {
        throw NativeFailure(kResourceLimit, "setMp4Item",
                "Adding this item would exceed maxTextFields.", 0,
                "maxTextFields", static_cast<jlong>(existing.size() + 1U),
                static_cast<jlong>(maxTextFields_));
    }
    if (!addWithin(newBytes, maxMetadataBytes_, &existingBytes)) {
        throw NativeFailure(kResourceLimit, "setMp4Item",
                "The resulting MP4 items would exceed maxMetadataBytes.", 0,
                "maxMetadataBytes", static_cast<jlong>(existingBytes + newBytes),
                static_cast<jlong>(maxMetadataBytes_));
    }
    if (!addWithin(textFieldCount(normalized), maxTextFields_, &existingFields)) {
        throw NativeFailure(kResourceLimit, "setMp4Item",
                "The resulting MP4 text-field count would exceed maxTextFields.", 0,
                "maxTextFields", static_cast<jlong>(existingFields + textFieldCount(normalized)),
                static_cast<jlong>(maxTextFields_));
    }
    if (!addWithin(recordArtworkCount(normalized), maxArtworkCount_, &existingArtCount)) {
        throw NativeFailure(kResourceLimit, "setMp4Item",
                "The resulting MP4 cover-art count exceeds maxArtworkCount.", 0,
                "maxArtworkCount", static_cast<jlong>(existingArtCount + recordArtworkCount(normalized)),
                static_cast<jlong>(maxArtworkCount_));
    }
    for (const auto &cover : normalized.coverArts) {
        const uint64_t size = static_cast<uint64_t>(cover.data.size());
        if (size > maxArtworkBytes_
                || !addWithin(size, maxTotalArtworkBytes_, &existingArtBytes)) {
            throw NativeFailure(kResourceLimit, "setMp4Item",
                    "The resulting MP4 cover art exceeds its configured artwork budget.", 0,
                    "maxTotalArtworkBytes", static_cast<jlong>(existingArtBytes + size),
                    static_cast<jlong>(maxTotalArtworkBytes_));
        }
    }

    TagLib::MP4::Tag *tag = mp4Tag(file_.get(), format_, "setMp4Item");
    TagLib::MP4::Item value;
    try {
        value = fromNativeMp4ItemRecord(normalized);
    } catch (const std::exception &) {
        throw NativeFailure(kInvalidArgument, "setMp4Item",
                "The MP4 item value contains inconsistent or invalid fields.");
    }
    saved_ = false;
    hasMutations_ = true;
    try {
        tag->setItem(key, value);
        markMp4TagModified();
        verifyStream("setMp4Item");
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

void NativeSession::removeMp4Item(const std::string &key) {
    ensureWritable("removeMp4Item");
    validateMp4Key(key, maxTextFieldBytes_, "removeMp4Item");
    TagLib::MP4::Tag *tag = mp4Tag(file_.get(), format_, "removeMp4Item");
    saved_ = false;
    hasMutations_ = true;
    try {
        tag->removeItem(TagLib::String(key, TagLib::String::UTF8));
        verifyStream("removeMp4Item");
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

} // namespace taglib_android::internal
