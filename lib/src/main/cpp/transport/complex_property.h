#pragma once

#include <jni.h>

#include <string>
#include <vector>

#include "tvariant.h"

namespace taglib_android::internal {

jobjectArray newStringMatrix(
        JNIEnv *environment,
        const std::vector<std::vector<std::string>> &rows
);

jobject newNativeComplexValue(JNIEnv *environment, const TagLib::Variant &value);
jobject newNativeComplexProperty(JNIEnv *environment, const TagLib::VariantMap &property);
jobjectArray newNativeComplexProperties(
        JNIEnv *environment,
        const TagLib::List<TagLib::VariantMap> &properties
);

} // namespace taglib_android::internal
