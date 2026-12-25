#pragma once

#include "asf/asfattribute.h"
#include "asf/asfpicture.h"
#include "transport/native_dtos.h"

namespace taglib_android::internal {

NativeAsfAttributeRecord toNativeAsfAttributeRecord(
        const std::string &name,
        const TagLib::ASF::Attribute &attribute
);

TagLib::ASF::Attribute fromNativeAsfAttributeRecord(
        const NativeAsfAttributeRecord &record
);

} // namespace taglib_android::internal
