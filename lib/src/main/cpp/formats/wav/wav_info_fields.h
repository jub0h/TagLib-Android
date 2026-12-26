#pragma once

#include <cstdint>
#include <string>

#include "riff/wav/infotag.h"

namespace taglib_android::internal {

bool isValidWavInfoFieldId(const std::string &id);

TagLib::ByteVector wavInfoFieldIdBytes(const std::string &id);

std::string wavInfoFieldValueUtf8(const TagLib::String &value);

} // namespace taglib_android::internal
