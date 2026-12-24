#pragma once

#include <jni.h>

#include <cstdint>
#include <string>

#include "tpropertymap.h"
#include "tstring.h"
#include "tvariant.h"

namespace taglib_android::internal {

class NativeSession;

void validateMetadataText(
        const std::string &value,
        const char *fieldName,
        const char *operation,
        const NativeSession &session,
        uint64_t *totalBytes,
        uint64_t *fieldCount
);
TagLib::List<TagLib::VariantMap> readNativeComplexProperties(
        JNIEnv *environment,
        jobjectArray properties,
        const NativeSession &session,
        const char *operation
);
void validateComplexPropertiesSnapshot(
        const TagLib::List<TagLib::VariantMap> &values,
        const NativeSession &session,
        const char *operation
);
TagLib::PropertyMap readPropertyMap(
        JNIEnv *environment,
        jobjectArray propertyKeys,
        jobjectArray propertyValues,
        const NativeSession &session,
        const char *operation
);
TagLib::StringList readPropertyKeys(
        JNIEnv *environment,
        jobjectArray keys,
        const NativeSession &session,
        const char *operation
);
TagLib::StringList readUnsupportedKeys(
        JNIEnv *environment,
        jobjectArray keys,
        const NativeSession &session
);

} // namespace taglib_android::internal
