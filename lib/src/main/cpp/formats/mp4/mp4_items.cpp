#include "formats/mp4/mp4_items.h"

#include "formats/mp4/mp4_item_factory.h"

#include <limits>
#include <stdexcept>
#include <utility>

namespace taglib_android::internal {
namespace {

std::vector<uint8_t> copyBytes(const TagLib::ByteVector &value) {
    const auto *begin = reinterpret_cast<const uint8_t *>(value.data());
    return value.isEmpty() ? std::vector<uint8_t>()
                           : std::vector<uint8_t>(begin, begin + value.size());
}

TagLib::ByteVector makeByteVector(const std::vector<uint8_t> &value) {
    if (value.empty()) {
        return {};
    }
    if (value.size() > static_cast<size_t>(std::numeric_limits<unsigned int>::max())) {
        throw std::length_error("MP4 item payload exceeds TagLib's ByteVector size limit.");
    }
    return TagLib::ByteVector(
            reinterpret_cast<const char *>(value.data()),
            static_cast<unsigned int>(value.size())
    );
}

} // namespace

NativeMp4ItemRecord toNativeMp4ItemRecord(
        const TagLib::String &key,
        const TagLib::MP4::Item &item
) {
    NativeMp4ItemRecord result;
    result.key = key.to8Bit(true);
    result.handler = Mp4ItemFactory::instance().handlerName(key);
    result.atomDataType = Mp4ItemFactory::isOpaque(item)
            ? -1 : static_cast<int>(item.atomDataType());

    if (Mp4ItemFactory::isOpaque(item)) {
        result.typeCode = 10;
        result.binaryValues.push_back(copyBytes(item.toStem().data()));
        return result;
    }

    using Type = TagLib::MP4::Item::Type;
    switch (item.type()) {
        case Type::Void:
            throw std::invalid_argument("A void MP4 item cannot be transported.");
        case Type::Bool:
            result.typeCode = 0;
            result.booleanValue = item.toBool();
            break;
        case Type::Int:
            result.typeCode = 1;
            result.numericValues.push_back(item.toInt());
            break;
        case Type::IntPair: {
            result.typeCode = 2;
            const auto value = item.toIntPair();
            result.numericValues.push_back(value.first);
            result.numericValues.push_back(value.second);
            break;
        }
        case Type::Byte:
            result.typeCode = 3;
            result.numericValues.push_back(item.toByte());
            break;
        case Type::UInt:
            result.typeCode = 4;
            result.numericValues.push_back(item.toUInt());
            break;
        case Type::LongLong:
            result.typeCode = 5;
            result.numericValues.push_back(item.toLongLong());
            break;
        case Type::StringList: {
            result.typeCode = 6;
            for (const auto &value : item.toStringList()) {
                result.stringValues.push_back(value.to8Bit(true));
            }
            break;
        }
        case Type::ByteVectorList: {
            result.typeCode = 7;
            for (const auto &value : item.toByteVectorList()) {
                result.binaryValues.push_back(copyBytes(value));
            }
            break;
        }
        case Type::CoverArtList: {
            result.typeCode = 8;
            for (const auto &cover : item.toCoverArtList()) {
                NativeMp4CoverArtRecord record;
                record.format = static_cast<int>(cover.format());
                record.data = copyBytes(cover.data());
                result.coverArts.push_back(std::move(record));
            }
            break;
        }
        case Type::Stem:
            result.typeCode = 9;
            result.binaryValues.push_back(copyBytes(item.toStem().data()));
            break;
    }
    return result;
}

TagLib::MP4::Item fromNativeMp4ItemRecord(const NativeMp4ItemRecord &record) {
    TagLib::MP4::Item result;
    switch (record.typeCode) {
        case 0:
            result = TagLib::MP4::Item(record.booleanValue);
            break;
        case 1:
            result = TagLib::MP4::Item(static_cast<int>(record.numericValues.at(0)));
            break;
        case 2:
            result = TagLib::MP4::Item(
                    static_cast<int>(record.numericValues.at(0)),
                    static_cast<int>(record.numericValues.at(1))
            );
            break;
        case 3:
            result = TagLib::MP4::Item(static_cast<unsigned char>(record.numericValues.at(0)));
            break;
        case 4:
            result = TagLib::MP4::Item(static_cast<unsigned int>(record.numericValues.at(0)));
            break;
        case 5:
            result = TagLib::MP4::Item(static_cast<long long>(record.numericValues.at(0)));
            break;
        case 6: {
            TagLib::StringList values;
            for (const auto &value : record.stringValues) {
                values.append(TagLib::String(value, TagLib::String::UTF8));
            }
            result = TagLib::MP4::Item(values);
            break;
        }
        case 7: {
            TagLib::ByteVectorList values;
            for (const auto &value : record.binaryValues) {
                values.append(makeByteVector(value));
            }
            result = TagLib::MP4::Item(values);
            break;
        }
        case 8: {
            TagLib::MP4::CoverArtList values;
            for (const auto &cover : record.coverArts) {
                values.append(TagLib::MP4::CoverArt(
                        static_cast<TagLib::MP4::CoverArt::Format>(cover.format),
                        makeByteVector(cover.data)
                ));
            }
            result = TagLib::MP4::Item(values);
            break;
        }
        case 9:
            result = TagLib::MP4::Item(TagLib::MP4::Stem(
                    record.binaryValues.empty()
                            ? TagLib::ByteVector()
                            : makeByteVector(record.binaryValues.front())
            ));
            break;
        case 10:
            result = Mp4ItemFactory::makeOpaque(
                    record.binaryValues.empty()
                            ? TagLib::ByteVector()
                            : makeByteVector(record.binaryValues.front())
            );
            break;
        default:
            throw std::invalid_argument("Unsupported MP4 item type code.");
    }

    if (record.typeCode != 10) {
        if (record.atomDataType < 0 || record.atomDataType > 255) {
            throw std::invalid_argument("Invalid MP4 atom data type.");
        }
        result.setAtomDataType(static_cast<TagLib::MP4::AtomDataType>(record.atomDataType));
    }
    return result;
}

} // namespace taglib_android::internal
