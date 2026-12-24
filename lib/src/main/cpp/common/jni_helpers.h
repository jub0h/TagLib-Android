#pragma once

#include <jni.h>

#include <cstdint>
#include <string>
#include <vector>

namespace taglib_android::internal {

bool utf8ToUtf16(const std::string &input, std::vector<jchar> *output);
bool utf16ToUtf8(const jchar *input, jsize length, std::string *output);
std::string readJavaString(
        JNIEnv *environment,
        jstring value,
        const char *fieldName,
        const char *operation,
        uint64_t maxTextFieldBytes
);
jstring newUtf8String(JNIEnv *environment, const std::string &value);
jobjectArray newStringArray(
        JNIEnv *environment,
        const std::vector<std::string> &values
);

} // namespace taglib_android::internal
