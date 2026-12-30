#include "native_bridge_internal.h"

namespace taglib_android::internal {

std::vector<jint> NativeSession::id3v1TagInfo() {
    ensureOpen("id3v1TagInfo");
    const std::vector<std::string> available = availableTagTypes();
    if (std::find(available.begin(), available.end(), "ID3V1") == available.end()) {
        return {};
    }
    TagLib::Tag *genericTag = tagForTypeIfPresent("ID3V1", "id3v1TagInfo");
    auto *tag = dynamic_cast<TagLib::ID3v1::Tag *>(genericTag);
    if (tag == nullptr) return {};
    const jint trackNumber = static_cast<jint>(tag->track());
    verifyStream("id3v1TagInfo");
    return {trackNumber > 0 ? 1 : 0,
            static_cast<jint>(tag->genreNumber()), trackNumber};
}


void NativeSession::setId3v1GenreNumber(jint genreNumber) {
    ensureWritable("setId3v1GenreNumber");
    if (genreNumber < 0 || genreNumber > 255) {
        throw NativeFailure(kInvalidArgument, "setId3v1GenreNumber",
                "The ID3v1 genre number must be between 0 and 255.");
    }
    auto *tag = dynamic_cast<TagLib::ID3v1::Tag *>(
            tagForType("ID3V1", false, "setId3v1GenreNumber"));
    if (tag == nullptr) {
        throw NativeFailure(kInvalidArgument, "setId3v1GenreNumber",
                "An ID3v1 tag must exist before its genre number can be changed.");
    }
    saved_ = false;
    hasMutations_ = true;
    try {
        tag->setGenreNumber(static_cast<unsigned int>(genreNumber));
        verifyStream("setId3v1GenreNumber");
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}


void NativeSession::validateId3v1PropertyMap(
        const TagLib::PropertyMap &properties,
        const char *operation
) {
    TagLib::PropertyMap normalized = properties;
    normalized.removeEmpty();
    for (auto iterator = normalized.cbegin(); iterator != normalized.cend(); ++iterator) {
        if (iterator->second.isEmpty()) continue;
        const TagLib::String key = iterator->first.upper();
        const TagLib::String &value = iterator->second.front();

        uint64_t maximumBytes = 0U;
        if (key == "TITLE" || key == "ARTIST" || key == "ALBUM") {
            maximumBytes = 30U;
        } else if (key == "COMMENT") {
            maximumBytes = 28U;
        } else if (key == "DATE") {
            maximumBytes = 4U;
        } else if (key == "TRACKNUMBER") {
            maximumBytes = 3U;
        } else if (key == "GENRE") {
            maximumBytes = 1U;
        } else {
            continue;
        }

        if (key == "DATE" || key == "TRACKNUMBER") {
            const std::string numeric = value.to8Bit(true);
            if (numeric.empty() || numeric.size() > maximumBytes
                    || !std::all_of(numeric.begin(), numeric.end(), [](unsigned char c) {
                        return c >= '0' && c <= '9';
                    })) {
                throw NativeFailure(kInvalidArgument, operation,
                        key.to8Bit(true) + " must contain only decimal digits within its ID3v1 field width.");
            }
            bool converted = false;
            const int number = value.toInt(&converted);
            const bool valid = key == "DATE"
                    ? converted && number >= 0 && number <= 9999
                    : converted && number >= 1 && number <= 255;
            if (!valid) {
                throw NativeFailure(kInvalidArgument, operation,
                        key.to8Bit(true) + (key == "DATE"
                                ? " must be between 0 and 9999."
                                : " must be between 1 and 255."));
            }
            continue;
        }

        if (key == "GENRE") {
            if (TagLib::ID3v1::genreIndex(value) == 255) {
                throw NativeFailure(kInvalidArgument, operation,
                        "ID3v1 GENRE must use a canonical, case-sensitive TagLib genre name; use the numeric genre API for raw values.");
            }
            continue;
        }

        if (!value.isLatin1()) {
            throw NativeFailure(kInvalidArgument, operation,
                    key.to8Bit(true) + " must be representable in ISO-8859-1.");
        }
        const uint64_t byteCount = static_cast<uint64_t>(
                value.data(TagLib::String::Latin1).size());
        if (byteCount > maximumBytes) {
            throw NativeFailure(kInvalidArgument, operation,
                    key.to8Bit(true) + " exceeds its ID3v1 byte limit.");
        }
    }
}

} // namespace taglib_android::internal
