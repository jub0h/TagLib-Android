#include "native_bridge_internal.h"
#include "formats/ape/ape_items.h"

#include <limits>
#include <stdexcept>

namespace taglib_android::internal {
namespace {

TagLib::ByteVector toByteVector(const std::vector<uint8_t> &bytes) {
    if (bytes.size() > static_cast<size_t>(std::numeric_limits<unsigned int>::max())) {
        throw std::length_error("APE item data exceeds TagLib's ByteVector size limit.");
    }
    if (bytes.empty()) return {};
    return TagLib::ByteVector(reinterpret_cast<const char *>(bytes.data()),
            static_cast<unsigned int>(bytes.size()));
}

std::vector<uint8_t> fromByteVector(const TagLib::ByteVector &bytes) {
    std::vector<uint8_t> result;
    result.reserve(bytes.size());
    for (unsigned int index = 0; index < bytes.size(); ++index) {
        result.push_back(static_cast<uint8_t>(bytes[index]));
    }
    return result;
}

} // namespace

NativeApeItemRecord toNativeApeItemRecord(const TagLib::APE::Item &item) {
    NativeApeItemRecord result;
    result.key = item.key().to8Bit(true);
    result.typeCode = static_cast<int>(item.type());
    result.readOnly = item.isReadOnly();
    if (result.typeCode == 0) {
        const TagLib::StringList values = item.values();
        result.textValues.reserve(values.size());
        for (const TagLib::String &value : values) {
            result.textValues.push_back(value.to8Bit(true));
        }
    } else if (result.typeCode >= 1 && result.typeCode <= 3) {
        // TagLib's 2.3.2 implementation retains the raw payload for all
        // non-text item types, including Locator and reserved type 3.
        result.binaryData = fromByteVector(item.binaryData());
    } else {
        throw std::runtime_error("TagLib returned an unsupported APE item type.");
    }
    return result;
}

TagLib::APE::Item fromNativeApeItemRecord(const NativeApeItemRecord &record) {
    const TagLib::String key(record.key, TagLib::String::UTF8);
    TagLib::APE::Item item;
    if (record.typeCode == 0) {
        TagLib::StringList values;
        for (const std::string &value : record.textValues) {
            values.append(TagLib::String(value, TagLib::String::UTF8));
        }
        item = TagLib::APE::Item(key, values);
    } else {
        const TagLib::ByteVector data = toByteVector(record.binaryData);
        item = TagLib::APE::Item(key, data, true);
        item.setType(static_cast<TagLib::APE::Item::ItemTypes>(record.typeCode));
    }
    item.setReadOnly(record.readOnly);
    return item;
}

} // namespace taglib_android::internal
