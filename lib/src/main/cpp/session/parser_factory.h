#pragma once

#include <memory>

#include "session/session_types.h"

namespace TagLib { class File; }
namespace taglib_android { class CheckedFdIOStream; }

namespace taglib_android::internal {

std::unique_ptr<TagLib::File> createParser(
        taglib_android::CheckedFdIOStream *stream,
        Format *detectedFormat,
        int matroskaReadStyle = 1,
        int audioPropertiesReadStyle = 1
);

} // namespace taglib_android::internal
