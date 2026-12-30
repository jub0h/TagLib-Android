#include "native_bridge_internal.h"
#include "formats/asf/asf_attributes.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <limits>
#include <set>
#include <string>

namespace taglib_android::internal {
namespace {

bool addWithin(uint64_t amount, uint64_t maximum, uint64_t *total) {
    if (amount > maximum || *total > maximum - amount) return false;
    *total += amount;
    return true;
}

TagLib::ASF::Tag *asfTag(NativeSession *session, bool create, const char *operation) {
    TagLib::Tag *base = create
            ? session->tagForType("ASF_TAG", true, operation)
            : session->tagForTypeIfPresent("ASF_TAG", operation);
    if (base == nullptr) return nullptr;
    auto *tag = dynamic_cast<TagLib::ASF::Tag *>(base);
    if (tag == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The detected format did not expose a compatible ASF tag.");
    }
    return tag;
}

void validateAttributeName(
        const std::string &name,
        uint64_t maxTextFieldBytes,
        const char *operation
) {
    if (name.empty() || name.find('\0') != std::string::npos) {
        throw NativeFailure(kInvalidArgument, operation,
                "ASF attribute names must not be empty or contain NUL characters.");
    }
    if (static_cast<uint64_t>(name.size()) > maxTextFieldBytes) {
        throw NativeFailure(kResourceLimit, operation,
                "An ASF attribute name exceeds maxTextFieldBytes.");
    }
}

bool validPictureType(const std::string &value) {
    static const std::array<const char *, 21> supported{{
            "Other", "File Icon", "Other File Icon", "Front Cover", "Back Cover",
            "Leaflet Page", "Media", "Lead Artist", "Artist", "Conductor", "Band",
            "Composer", "Lyricist", "Recording Location", "During Recording",
            "During Performance", "Movie Screen Capture", "Coloured Fish", "Illustration",
            "Band Logo", "Publisher Logo"
    }};
    return std::find_if(supported.begin(), supported.end(), [&value](const char *candidate) {
        return value == candidate;
    }) != supported.end();
}

bool validImageMimeType(const std::string &value) {
    if (value.size() < 7U) return false;
    const std::string prefix = value.substr(0U, 6U);
    if (prefix.size() != 6U || std::tolower(static_cast<unsigned char>(prefix[0])) != 'i'
            || std::tolower(static_cast<unsigned char>(prefix[1])) != 'm'
            || std::tolower(static_cast<unsigned char>(prefix[2])) != 'a'
            || std::tolower(static_cast<unsigned char>(prefix[3])) != 'g'
            || std::tolower(static_cast<unsigned char>(prefix[4])) != 'e'
            || prefix[5] != '/') return false;
    for (size_t index = 6U; index < value.size(); ++index) {
        const unsigned char c = static_cast<unsigned char>(value[index]);
        const bool valid = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
                || (c >= '0' && c <= '9') || c == '!' || c == '#' || c == '$'
                || c == '%' || c == '&' || c == '\'' || c == '*' || c == '+' || c == '-'
                || c == '.' || c == '^' || c == '_' || c == '`' || c == '|'
                || c == '~';
        if (!valid) return false;
    }
    return true;
}

std::string boundedUtf8(
        const TagLib::String &value,
        NativeSession &session,
        const char *operation,
        const char *description
) {
    if (static_cast<uint64_t>(value.size()) > session.maxTextFieldBytes()) {
        throw NativeFailure(kResourceLimit, operation,
                description);
    }
    std::string result = value.to8Bit(true);
    if (result.find('\0') != std::string::npos) {
        throw NativeFailure(kInvalidFile, operation,
                "An existing ASF text value contains an embedded NUL character.");
    }
    if (static_cast<uint64_t>(result.size()) > session.maxTextFieldBytes()) {
        throw NativeFailure(kResourceLimit, operation,
                description);
    }
    return result;
}

void preflightAttributeValue(
        const std::string &name,
        const TagLib::ASF::Attribute &attribute,
        NativeSession &session,
        const char *operation,
        uint64_t *totalBytes,
        uint64_t *pictureCount,
        uint64_t *totalPictureBytes
) {
    if (attribute.language() < 0 || attribute.language() > 0xFFFF
            || attribute.stream() < 0 || attribute.stream() > 0xFFFF) {
        throw NativeFailure(kInvalidFile, operation,
                "An ASF attribute has an invalid language or stream selector.");
    }
    if (!addWithin(static_cast<uint64_t>(name.size()), session.maxMetadataBytes(), totalBytes)) {
        throw NativeFailure(kResourceLimit, operation,
                "ASF attribute names exceed maxMetadataBytes before snapshot allocation.");
    }

    uint64_t valueBytes = 0U;
    switch (attribute.type()) {
        case TagLib::ASF::Attribute::UnicodeType: {
            const std::string text = boundedUtf8(attribute.toString(), session, operation,
                    "An ASF text value exceeds maxTextFieldBytes.");
            valueBytes = static_cast<uint64_t>(text.size());
            break;
        }
        case TagLib::ASF::Attribute::BytesType: {
            const TagLib::ASF::Picture picture = attribute.toPicture();
            if (name == "WM/Picture" && picture.isValid()) {
                const std::string mime = boundedUtf8(picture.mimeType(), session, operation,
                        "An ASF picture MIME type exceeds maxTextFieldBytes.");
                const std::string description = boundedUtf8(picture.description(), session,
                        operation, "An ASF picture description exceeds maxTextFieldBytes.");
                const std::string type = boundedUtf8(
                        TagLib::ASF::Picture::typeToString(picture.type()), session, operation,
                        "An ASF picture type exceeds maxTextFieldBytes.");
                const uint64_t dataBytes = static_cast<uint64_t>(picture.picture().size());
                if (static_cast<uint64_t>(mime.size()) > session.maxArtworkMimeBytes()
                        || static_cast<uint64_t>(description.size())
                                > session.maxArtworkDescriptionBytes()
                        || dataBytes > session.maxArtworkBytes()) {
                    throw NativeFailure(kResourceLimit, operation,
                            "An existing ASF picture exceeds its configured artwork limits.");
                }
                if (*pictureCount >= session.maxArtworkCount()
                        || !addWithin(dataBytes, session.maxTotalArtworkBytes(), totalPictureBytes)) {
                    throw NativeFailure(kResourceLimit, operation,
                            "ASF pictures exceed the configured artwork count or byte limits.");
                }
                ++*pictureCount;
                valueBytes = dataBytes;
                if (!addWithin(static_cast<uint64_t>(mime.size()), session.maxMetadataBytes(),
                        totalBytes)
                        || !addWithin(static_cast<uint64_t>(description.size()),
                                session.maxMetadataBytes(), totalBytes)
                        || !addWithin(static_cast<uint64_t>(type.size()),
                                session.maxMetadataBytes(), totalBytes)) {
                    throw NativeFailure(kResourceLimit, operation,
                            "ASF picture metadata exceeds maxMetadataBytes.");
                }
            } else if (picture.isValid()) {
                (void) boundedUtf8(picture.mimeType(), session, operation,
                        "An ASF picture MIME type exceeds maxTextFieldBytes.");
                (void) boundedUtf8(picture.description(), session, operation,
                        "An ASF picture description exceeds maxTextFieldBytes.");
                const uint64_t mimeUnits = static_cast<uint64_t>(picture.mimeType().size());
                const uint64_t descriptionUnits =
                        static_cast<uint64_t>(picture.description().size());
                const uint64_t maximum = session.maxMetadataBytes();
                if (mimeUnits > std::numeric_limits<uint64_t>::max() / 2U
                        || descriptionUnits > std::numeric_limits<uint64_t>::max() / 2U) {
                    throw NativeFailure(kResourceLimit, operation,
                            "An ASF picture metadata size exceeds the supported range.");
                }
                valueBytes = 9U;
                const uint64_t imageBytes =
                        static_cast<uint64_t>(picture.picture().size());
                if (!addWithin(mimeUnits * 2U, maximum, &valueBytes)
                        || !addWithin(descriptionUnits * 2U, maximum, &valueBytes)
                        || !addWithin(imageBytes, maximum, &valueBytes)) {
                    throw NativeFailure(kResourceLimit, operation,
                            "An ASF picture exceeds maxMetadataBytes.");
                }
            } else {
                const TagLib::ByteVector bytes = attribute.toByteVector();
                valueBytes = static_cast<uint64_t>(bytes.size());
            }
            break;
        }
        case TagLib::ASF::Attribute::BoolType:
        case TagLib::ASF::Attribute::DWordType:
            valueBytes = 4U;
            break;
        case TagLib::ASF::Attribute::QWordType:
            valueBytes = 8U;
            break;
        case TagLib::ASF::Attribute::WordType:
            valueBytes = 2U;
            break;
        case TagLib::ASF::Attribute::GuidType: {
            const TagLib::ByteVector bytes = attribute.toByteVector();
            valueBytes = static_cast<uint64_t>(bytes.size());
            break;
        }
        default:
            throw NativeFailure(kParserIncomplete, operation,
                    "TagLib returned an unsupported ASF attribute type.");
    }

    if (!addWithin(valueBytes, session.maxMetadataBytes(), totalBytes)) {
        throw NativeFailure(kResourceLimit, operation,
                "ASF attributes exceed maxMetadataBytes before snapshot allocation.");
    }
}

void preflightAttributeList(
        const std::string &name,
        const TagLib::ASF::AttributeList &values,
        NativeSession &session,
        const char *operation
) {
    if (static_cast<uint64_t>(values.size()) > session.maxTextFields()) {
        throw NativeFailure(kResourceLimit, operation,
                "ASF attribute values exceed maxTextFields before snapshot allocation.");
    }
    uint64_t totalBytes = 0U;
    uint64_t pictureCount = 0U;
    uint64_t totalPictureBytes = 0U;
    for (const TagLib::ASF::Attribute &attribute : values) {
        preflightAttributeValue(name, attribute, session, operation, &totalBytes,
                &pictureCount, &totalPictureBytes);
    }
}

void preflightAttributeMap(
        const TagLib::ASF::AttributeListMap &map,
        NativeSession &session,
        const char *operation
) {
    if (static_cast<uint64_t>(map.size()) > session.maxContainerItemsPerLevel()
            || static_cast<uint64_t>(map.size()) > session.maxTotalContainerItems()) {
        throw NativeFailure(kResourceLimit, operation,
                "ASF attribute keys exceed the configured container limits.");
    }

    uint64_t totalBytes = 0U;
    uint64_t totalValues = 0U;
    uint64_t pictureCount = 0U;
    uint64_t totalPictureBytes = 0U;
    for (const auto &[key, values] : map) {
        if (static_cast<uint64_t>(key.size()) > session.maxTextFieldBytes()) {
            throw NativeFailure(kResourceLimit, operation,
                    "An ASF attribute name exceeds maxTextFieldBytes before snapshot allocation.");
        }
        const std::string name = boundedUtf8(key, session, operation,
                "An ASF attribute name exceeds maxTextFieldBytes.");
        validateAttributeName(name, session.maxTextFieldBytes(), operation);
        if (!addWithin(static_cast<uint64_t>(name.size()), session.maxMetadataBytes(),
                &totalBytes)) {
            throw NativeFailure(kResourceLimit, operation,
                    "ASF attribute names exceed maxMetadataBytes before snapshot allocation.");
        }
        if (static_cast<uint64_t>(values.size()) > session.maxTextFields() - totalValues) {
            throw NativeFailure(kResourceLimit, operation,
                    "ASF attribute values exceed maxTextFields before snapshot allocation.");
        }
        totalValues += static_cast<uint64_t>(values.size());
        for (const TagLib::ASF::Attribute &attribute : values) {
            preflightAttributeValue(name, attribute, session, operation, &totalBytes,
                    &pictureCount, &totalPictureBytes);
        }
    }
}

uint64_t recordValueBytes(const NativeAsfAttributeRecord &record) {
    switch (record.valueKind) {
        case 0: return static_cast<uint64_t>(record.textValue.size());
        case 1:
        case 6: return static_cast<uint64_t>(record.data.size());
        case 2: return 4U;
        case 3: return 4U;
        case 4: return 8U;
        case 5: return 2U;
        case 7: {
            uint64_t total = static_cast<uint64_t>(record.data.size());
            const uint64_t mime = static_cast<uint64_t>(record.mimeType.size());
            const uint64_t description = static_cast<uint64_t>(record.description.size());
            if (mime > std::numeric_limits<uint64_t>::max() - total) {
                return std::numeric_limits<uint64_t>::max();
            }
            total += mime;
            if (description > std::numeric_limits<uint64_t>::max() - total) {
                return std::numeric_limits<uint64_t>::max();
            }
            total += description;
            const uint64_t type = static_cast<uint64_t>(record.pictureType.size());
            if (type > std::numeric_limits<uint64_t>::max() - total) {
                return std::numeric_limits<uint64_t>::max();
            }
            return total + type;
        }
        default: return std::numeric_limits<uint64_t>::max();
    }
}

void validateAttributeRecord(
        const NativeAsfAttributeRecord &record,
        const std::string &expectedName,
        NativeSession &session,
        const char *operation,
        bool forWrite
) {
    validateAttributeName(record.name, session.maxTextFieldBytes(), operation);
    if (record.name != expectedName) {
        throw NativeFailure(kInvalidArgument, operation,
                "Every ASF attribute in a collection must use the requested attribute name.");
    }
    if (record.language < 0 || record.language > 0xFFFF
            || record.stream < 0 || record.stream > 0xFFFF) {
        throw NativeFailure(kInvalidArgument, operation,
                "ASF language and stream selectors must be within the unsigned 16-bit range.");
    }

    switch (record.valueKind) {
        case 0:
            if (record.textValue.find('\0') != std::string::npos) {
                throw NativeFailure(kInvalidArgument, operation,
                        "ASF text values must not contain embedded NUL characters.");
            }
            if (static_cast<uint64_t>(record.textValue.size()) > session.maxTextFieldBytes()) {
                throw NativeFailure(kResourceLimit, operation,
                        "An ASF text value exceeds maxTextFieldBytes.");
            }
            if (!record.data.empty()) {
                throw NativeFailure(kInvalidArgument, operation,
                        "ASF text values must not contain a binary payload.");
            }
            break;
        case 1:
        case 6:
            if (!record.textValue.empty()) {
                throw NativeFailure(kInvalidArgument, operation,
                        "ASF binary and GUID values must not contain a text value.");
            }
            if (static_cast<uint64_t>(record.data.size()) > session.maxMetadataBytes()) {
                throw NativeFailure(kResourceLimit, operation,
                        "ASF binary or GUID data exceeds maxMetadataBytes.");
            }
            break;
        case 2:
            if (!record.textValue.empty() || !record.data.empty()) {
                throw NativeFailure(kInvalidArgument, operation,
                        "ASF Boolean values must not contain text or binary data.");
            }
            break;
        case 3:
            if (record.numericValue > std::numeric_limits<uint32_t>::max()) {
                throw NativeFailure(kInvalidArgument, operation,
                        "ASF DWord values must fit in an unsigned 32-bit integer.");
            }
            break;
        case 4:
            break;
        case 5:
            if (record.numericValue > std::numeric_limits<uint16_t>::max()) {
                throw NativeFailure(kInvalidArgument, operation,
                        "ASF Word values must fit in an unsigned 16-bit integer.");
            }
            break;
        case 7: {
            const uint64_t dataSize = static_cast<uint64_t>(record.data.size());
            if ((forWrite && dataSize == 0U) || dataSize > session.maxArtworkBytes()) {
                throw NativeFailure(kResourceLimit, operation,
                        "An ASF picture is empty or exceeds maxArtworkBytes.");
            }
            if (record.mimeType.find('\0') != std::string::npos
                    || record.description.find('\0') != std::string::npos
                    || record.pictureType.find('\0') != std::string::npos
                    || (forWrite && (!validImageMimeType(record.mimeType)
                            || !validPictureType(record.pictureType)))) {
                throw NativeFailure(kInvalidArgument, operation,
                        "ASF picture MIME type, description, or picture type is invalid.");
            }
            if (static_cast<uint64_t>(record.mimeType.size()) > session.maxArtworkMimeBytes()
                    || static_cast<uint64_t>(record.description.size())
                            > session.maxArtworkDescriptionBytes()) {
                throw NativeFailure(kResourceLimit, operation,
                        "ASF picture MIME type or description exceeds its configured limit.");
            }
            if (static_cast<uint64_t>(record.mimeType.size()) > session.maxTextFieldBytes()
                    || static_cast<uint64_t>(record.description.size()) > session.maxTextFieldBytes()
                    || static_cast<uint64_t>(record.pictureType.size()) > session.maxTextFieldBytes()) {
                throw NativeFailure(kResourceLimit, operation,
                        "ASF picture metadata exceeds maxTextFieldBytes.");
            }
            break;
        }
        default:
            throw NativeFailure(kInvalidArgument, operation,
                    "Unsupported ASF attribute value kind.");
    }

    if (recordValueBytes(record) > session.maxMetadataBytes()) {
        throw NativeFailure(kResourceLimit, operation,
                "An ASF attribute value exceeds maxMetadataBytes.");
    }
}

std::vector<NativeAsfAttributeRecord> snapshotAsfAttributes(
        const TagLib::ASF::Tag &tag,
        NativeSession &session,
        const char *operation
) {
    const TagLib::ASF::AttributeListMap &map = tag.attributeListMap();
    preflightAttributeMap(map, session, operation);

    std::vector<NativeAsfAttributeRecord> result;
    uint64_t totalBytes = 0U;
    uint64_t totalValues = 0U;
    uint64_t pictureCount = 0U;
    uint64_t totalPictureBytes = 0U;
    result.reserve(map.size());
    for (const auto &[key, values] : map) {
        const std::string name = key.to8Bit(true);
        validateAttributeName(name, session.maxTextFieldBytes(), operation);
        if (!addWithin(static_cast<uint64_t>(name.size()), session.maxMetadataBytes(),
                &totalBytes)) {
            throw NativeFailure(kResourceLimit, operation,
                    "ASF attributes exceed maxMetadataBytes.");
        }
        if (static_cast<uint64_t>(values.size()) > session.maxTextFields() - totalValues) {
            throw NativeFailure(kResourceLimit, operation,
                    "ASF attribute values exceed maxTextFields.");
        }
        totalValues += static_cast<uint64_t>(values.size());
        for (const TagLib::ASF::Attribute &value : values) {
            NativeAsfAttributeRecord record = toNativeAsfAttributeRecord(name, value);
            validateAttributeRecord(record, name, session, operation, false);
            if (!addWithin(static_cast<uint64_t>(record.name.size()),
                            session.maxMetadataBytes(), &totalBytes)
                    || !addWithin(recordValueBytes(record), session.maxMetadataBytes(), &totalBytes)) {
                throw NativeFailure(kResourceLimit, operation,
                        "ASF attributes exceed maxMetadataBytes.");
            }
            if (record.valueKind == 7) {
                ++pictureCount;
                if (pictureCount > session.maxArtworkCount()
                        || !addWithin(static_cast<uint64_t>(record.data.size()),
                                session.maxTotalArtworkBytes(), &totalPictureBytes)) {
                    throw NativeFailure(kResourceLimit, operation,
                            "ASF pictures exceed the configured artwork limits.");
                }
            }
            result.push_back(std::move(record));
        }
    }
    return result;
}

void validateCandidate(
        const std::vector<NativeAsfAttributeRecord> &attributes,
        NativeSession &session,
        const char *operation,
        bool forWrite
) {
    std::set<std::string> names;
    uint64_t totalBytes = 0U;
    uint64_t totalValues = 0U;
    uint64_t pictureCount = 0U;
    uint64_t totalPictureBytes = 0U;
    for (const NativeAsfAttributeRecord &record : attributes) {
        validateAttributeRecord(record, record.name, session, operation, forWrite);
        names.insert(record.name);
        if (!addWithin(static_cast<uint64_t>(record.name.size()),
                        session.maxMetadataBytes(), &totalBytes)
                || !addWithin(recordValueBytes(record), session.maxMetadataBytes(), &totalBytes)
                || !addWithin(1U, session.maxTextFields(), &totalValues)) {
            throw NativeFailure(kResourceLimit, operation,
                    "ASF attributes exceed the configured metadata limits.");
        }
        if (record.valueKind == 7) {
            ++pictureCount;
            if (pictureCount > session.maxArtworkCount()
                    || !addWithin(static_cast<uint64_t>(record.data.size()),
                            session.maxTotalArtworkBytes(), &totalPictureBytes)) {
                throw NativeFailure(kResourceLimit, operation,
                        "ASF pictures exceed the configured artwork limits.");
            }
        }
    }
    if (static_cast<uint64_t>(names.size()) > session.maxContainerItemsPerLevel()
            || static_cast<uint64_t>(names.size()) > session.maxTotalContainerItems()) {
        throw NativeFailure(kResourceLimit, operation,
                "ASF attribute keys exceed the configured container limits.");
    }
}

bool sameAttribute(
        const NativeAsfAttributeRecord &left,
        const NativeAsfAttributeRecord &right
) {
    return left.name == right.name && left.valueKind == right.valueKind
            && left.language == right.language && left.stream == right.stream
            && left.textValue == right.textValue && left.data == right.data
            && left.numericValue == right.numericValue
            && left.booleanValue == right.booleanValue
            && left.pictureType == right.pictureType && left.mimeType == right.mimeType
            && left.description == right.description;
}

bool sameAttributes(
        const std::vector<NativeAsfAttributeRecord> &left,
        const std::vector<NativeAsfAttributeRecord> &right
) {
    if (left.size() != right.size()) return false;
    for (size_t index = 0; index < left.size(); ++index) {
        if (!sameAttribute(left[index], right[index])) return false;
    }
    return true;
}

std::vector<NativeAsfAttributeRecord> snapshotName(
        const TagLib::ASF::Tag &tag,
        const std::string &name,
        NativeSession &session,
        const char *operation
) {
    std::vector<NativeAsfAttributeRecord> result;
    const TagLib::ASF::AttributeListMap &map = tag.attributeListMap();
    const auto found = map.find(TagLib::String(name, TagLib::String::UTF8));
    if (found == map.end()) return result;
    preflightAttributeList(name, found->second, session, operation);
    result.reserve(found->second.size());
    for (const TagLib::ASF::Attribute &attribute : found->second) {
        result.push_back(toNativeAsfAttributeRecord(name, attribute));
    }
    return result;
}

} // namespace

std::vector<NativeAsfAttributeRecord> NativeSession::asfAttributes() {
    ensureOpen("asfAttributes");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("asfAttributes");
    TagLib::ASF::Tag *tag = asfTag(this, false, "asfAttributes");
    std::vector<NativeAsfAttributeRecord> result;
    if (tag != nullptr) {
        result = snapshotAsfAttributes(*tag, *this, "asfAttributes");
    }
    verifyStream("asfAttributes");
    return result;
}

std::vector<NativeAsfAttributeRecord> NativeSession::asfAttributes(const std::string &name) {
    ensureOpen("asfAttributesByName");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("asfAttributesByName");
    validateAttributeName(name, maxTextFieldBytes_, "asfAttributesByName");
    TagLib::ASF::Tag *tag = asfTag(this, false, "asfAttributesByName");
    std::vector<NativeAsfAttributeRecord> result;
    if (tag != nullptr) {
        result = snapshotName(*tag, name, *this, "asfAttributesByName");
        validateCandidate(result, *this, "asfAttributesByName", false);
    }
    verifyStream("asfAttributesByName");
    return result;
}

bool NativeSession::hasAsfAttribute(const std::string &name) {
    ensureOpen("hasAsfAttribute");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("hasAsfAttribute");
    validateAttributeName(name, maxTextFieldBytes_, "hasAsfAttribute");
    TagLib::ASF::Tag *tag = asfTag(this, false, "hasAsfAttribute");
    const bool result = tag != nullptr
            && tag->contains(TagLib::String(name, TagLib::String::UTF8));
    verifyStream("hasAsfAttribute");
    return result;
}

void NativeSession::setAsfAttribute(
        const std::string &name,
        const NativeAsfAttributeRecord &attribute
) {
    setAsfAttributes(name, std::vector<NativeAsfAttributeRecord>{attribute});
}

void NativeSession::setAsfAttributes(
        const std::string &name,
        const std::vector<NativeAsfAttributeRecord> &attributes
) {
    ensureWritable("setAsfAttributes");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("setAsfAttributes");
    validateAttributeName(name, maxTextFieldBytes_, "setAsfAttributes");
    if (attributes.empty()) {
        throw NativeFailure(kInvalidArgument, "setAsfAttributes",
                "ASF attribute collections must not be empty; use removeAsfAttribute instead.");
    }
    for (const NativeAsfAttributeRecord &record : attributes) {
        validateAttributeRecord(record, name, *this, "setAsfAttributes", true);
    }

    TagLib::ASF::Tag *existingTag = asfTag(this, false, "setAsfAttributes");
    std::vector<NativeAsfAttributeRecord> candidate;
    if (existingTag != nullptr) {
        candidate = snapshotAsfAttributes(*existingTag, *this, "setAsfAttributes");
        candidate.erase(std::remove_if(candidate.begin(), candidate.end(),
                [&name](const NativeAsfAttributeRecord &record) {
                    return record.name == name;
                }), candidate.end());
    }
    candidate.insert(candidate.end(), attributes.begin(), attributes.end());
    validateCandidate(candidate, *this, "setAsfAttributes", false);

    bool mutationStarted = false;
    try {
        TagLib::ASF::Tag *tag = existingTag;
        if (tag == nullptr) {
            mutationStarted = true;
            tag = asfTag(this, true, "setAsfAttributes");
        }
        TagLib::ASF::AttributeList values;
        for (const NativeAsfAttributeRecord &record : attributes) {
            values.append(fromNativeAsfAttributeRecord(record));
        }
        mutationStarted = true;
        tag->setAttribute(TagLib::String(name, TagLib::String::UTF8), values);
        const std::vector<NativeAsfAttributeRecord> actual = snapshotName(*tag, name, *this, "setAsfAttributes");
        if (!sameAttributes(actual, attributes)) {
            throw NativeFailure(kNativeUnknown, "setAsfAttributes",
                    "TagLib did not retain the requested ASF attribute values.");
        }
        saved_ = false;
        hasMutations_ = true;
        verifyStream("setAsfAttributes");
    } catch (...) {
        if (mutationStarted) writeFailed_ = true;
        throw;
    }
}

void NativeSession::addAsfAttribute(const NativeAsfAttributeRecord &attribute) {
    ensureWritable("addAsfAttribute");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("addAsfAttribute");
    validateAttributeRecord(attribute, attribute.name, *this, "addAsfAttribute", true);

    TagLib::ASF::Tag *existingTag = asfTag(this, false, "addAsfAttribute");
    std::vector<NativeAsfAttributeRecord> current;
    if (existingTag != nullptr) {
        current = snapshotAsfAttributes(*existingTag, *this, "addAsfAttribute");
    }
    std::vector<NativeAsfAttributeRecord> expected;
    if (existingTag != nullptr) expected = snapshotName(*existingTag, attribute.name, *this, "addAsfAttribute");
    expected.push_back(attribute);
    current.push_back(attribute);
    validateCandidate(current, *this, "addAsfAttribute", false);

    bool mutationStarted = false;
    try {
        TagLib::ASF::Tag *tag = existingTag;
        if (tag == nullptr) {
            mutationStarted = true;
            tag = asfTag(this, true, "addAsfAttribute");
        }
        mutationStarted = true;
        tag->addAttribute(TagLib::String(attribute.name, TagLib::String::UTF8),
                fromNativeAsfAttributeRecord(attribute));
        const std::vector<NativeAsfAttributeRecord> actual = snapshotName(*tag, attribute.name, *this, "addAsfAttribute");
        if (!sameAttributes(actual, expected)) {
            throw NativeFailure(kNativeUnknown, "addAsfAttribute",
                    "TagLib did not append the requested ASF attribute value.");
        }
        saved_ = false;
        hasMutations_ = true;
        verifyStream("addAsfAttribute");
    } catch (...) {
        if (mutationStarted) writeFailed_ = true;
        throw;
    }
}

void NativeSession::removeAsfAttribute(const std::string &name) {
    ensureWritable("removeAsfAttribute");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("removeAsfAttribute");
    validateAttributeName(name, maxTextFieldBytes_, "removeAsfAttribute");
    TagLib::ASF::Tag *tag = asfTag(this, false, "removeAsfAttribute");
    if (tag == nullptr || !tag->contains(TagLib::String(name, TagLib::String::UTF8))) {
        throw NativeFailure(kInvalidArgument, "removeAsfAttribute",
                "The requested ASF attribute does not exist.");
    }
    try {
        tag->removeItem(TagLib::String(name, TagLib::String::UTF8));
        if (tag->contains(TagLib::String(name, TagLib::String::UTF8))) {
            throw NativeFailure(kNativeUnknown, "removeAsfAttribute",
                    "TagLib did not remove the requested ASF attribute.");
        }
        saved_ = false;
        hasMutations_ = true;
        verifyStream("removeAsfAttribute");
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

} // namespace taglib_android::internal
