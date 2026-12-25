#include "formats/asf/asf_attributes.h"

#include <limits>
#include <stdexcept>

namespace taglib_android::internal {
namespace {

TagLib::ByteVector toByteVector(const std::vector<uint8_t> &bytes) {
    if (bytes.size() > static_cast<size_t>(std::numeric_limits<unsigned int>::max())) {
        throw std::length_error("ASF attribute data exceeds TagLib's ByteVector size limit.");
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

NativeAsfAttributeRecord toNativeAsfAttributeRecord(
        const std::string &name,
        const TagLib::ASF::Attribute &attribute
) {
    NativeAsfAttributeRecord result;
    result.name = name;
    result.language = attribute.language();
    result.stream = attribute.stream();
    switch (attribute.type()) {
        case TagLib::ASF::Attribute::UnicodeType:
            result.valueKind = 0;
            result.textValue = attribute.toString().to8Bit(true);
            break;
        case TagLib::ASF::Attribute::BytesType: {
            const TagLib::ASF::Picture picture = attribute.toPicture();
            if (name == "WM/Picture" && picture.isValid()) {
                result.valueKind = 7;
                result.pictureType = TagLib::ASF::Picture::typeToString(
                        picture.type()).to8Bit(true);
                result.mimeType = picture.mimeType().to8Bit(true);
                result.description = picture.description().to8Bit(true);
                result.data = fromByteVector(picture.picture());
            } else {
                result.valueKind = 1;
                result.data = fromByteVector(attribute.toByteVector());
            }
            break;
        }
        case TagLib::ASF::Attribute::BoolType:
            result.valueKind = 2;
            result.booleanValue = attribute.toBool() != 0U;
            break;
        case TagLib::ASF::Attribute::DWordType:
            result.valueKind = 3;
            result.numericValue = attribute.toUInt();
            break;
        case TagLib::ASF::Attribute::QWordType:
            result.valueKind = 4;
            result.numericValue = attribute.toULongLong();
            break;
        case TagLib::ASF::Attribute::WordType:
            result.valueKind = 5;
            result.numericValue = attribute.toUShort();
            break;
        case TagLib::ASF::Attribute::GuidType:
            result.valueKind = 6;
            result.data = fromByteVector(attribute.toByteVector());
            break;
        default:
            throw std::runtime_error("TagLib returned an unsupported ASF attribute type.");
    }
    return result;
}

TagLib::ASF::Attribute fromNativeAsfAttributeRecord(
        const NativeAsfAttributeRecord &record
) {
    TagLib::ASF::Attribute attribute;
    switch (record.valueKind) {
        case 0:
            attribute = TagLib::ASF::Attribute(
                    TagLib::String(record.textValue, TagLib::String::UTF8));
            break;
        case 1:
            attribute = TagLib::ASF::Attribute(toByteVector(record.data));
            break;
        case 2:
            attribute = TagLib::ASF::Attribute(record.booleanValue);
            break;
        case 3:
            if (record.numericValue > std::numeric_limits<unsigned int>::max()) {
                throw std::invalid_argument("ASF DWord value is out of range.");
            }
            attribute = TagLib::ASF::Attribute(static_cast<unsigned int>(record.numericValue));
            break;
        case 4:
            attribute = TagLib::ASF::Attribute(
                    static_cast<unsigned long long>(record.numericValue));
            break;
        case 5:
            if (record.numericValue > std::numeric_limits<unsigned short>::max()) {
                throw std::invalid_argument("ASF Word value is out of range.");
            }
            attribute = TagLib::ASF::Attribute(static_cast<unsigned short>(record.numericValue));
            break;
        case 6:
            attribute = TagLib::ASF::Attribute::fromGuid(toByteVector(record.data));
            break;
        case 7: {
            TagLib::ASF::Picture picture;
            picture.setMimeType(TagLib::String(record.mimeType, TagLib::String::UTF8));
            picture.setDescription(TagLib::String(record.description, TagLib::String::UTF8));
            picture.setType(TagLib::ASF::Picture::typeFromString(
                    TagLib::String(record.pictureType, TagLib::String::UTF8)));
            picture.setPicture(toByteVector(record.data));
            attribute = TagLib::ASF::Attribute(picture);
            break;
        }
        default:
            throw std::invalid_argument("Unsupported ASF attribute value kind.");
    }
    attribute.setLanguage(record.language);
    attribute.setStream(record.stream);
    return attribute;
}

} // namespace taglib_android::internal
