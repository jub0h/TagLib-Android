#pragma once

#include "ape/apeitem.h"
#include "transport/native_dtos.h"

namespace taglib_android::internal {

NativeApeItemRecord toNativeApeItemRecord(const TagLib::APE::Item &item);

TagLib::APE::Item fromNativeApeItemRecord(const NativeApeItemRecord &record);

} // namespace taglib_android::internal
