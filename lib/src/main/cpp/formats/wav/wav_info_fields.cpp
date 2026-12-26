#include "wav_info_fields.h"

#include <algorithm>

namespace taglib_android::internal {

bool isValidWavInfoFieldId(const std::string &id) {
    if (id.size() != 4U) return false;
    return std::all_of(id.begin(), id.end(), [](unsigned char character) {
        // Match TagLib 2.3.2 RIFF::isValidChunkName(): four bytes in 32..127.
        return character >= 32U && character <= 127U;
    });
}

TagLib::ByteVector wavInfoFieldIdBytes(const std::string &id) {
    return TagLib::ByteVector(id.data(), static_cast<unsigned int>(id.size()));
}

std::string wavInfoFieldValueUtf8(const TagLib::String &value) {
    return value.to8Bit(true);
}

} // namespace taglib_android::internal
