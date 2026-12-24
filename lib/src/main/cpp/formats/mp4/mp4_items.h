#pragma once

#include "mp4/mp4item.h"
#include "transport/native_dtos.h"

namespace taglib_android::internal {

NativeMp4ItemRecord toNativeMp4ItemRecord(
        const TagLib::String &key,
        const TagLib::MP4::Item &item
);

TagLib::MP4::Item fromNativeMp4ItemRecord(const NativeMp4ItemRecord &record);

} // namespace taglib_android::internal
