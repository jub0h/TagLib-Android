#pragma once

#include <jni.h>

#include <cstdint>
#include <string>
#include <vector>

namespace taglib_android::internal {

bool utf8ToUtf16(const std::string &input, std::vector<jchar> *output);
bool utf16ToUtf8(const jchar *input, jsize length, std::string *output);
/**
 * Resolves a class once and returns a fresh local reference for the caller.
 * Class, method, and field cache references are released from JNI_OnUnload.
 */
jclass findClassCached(JNIEnv *environment, const char *binaryName);
jmethodID getMethodIdCached(
        JNIEnv *environment,
        jclass clazz,
        const char *name,
        const char *signature
);
jfieldID getFieldIdCached(
        JNIEnv *environment,
        jclass clazz,
        const char *name,
        const char *signature
);
void releaseCachedClasses(JNIEnv *environment);

/** Bounds temporary local references and reliably pops the frame on every path. */
class ScopedJniLocalFrame final {
public:
    ScopedJniLocalFrame(JNIEnv *environment, jint capacity) noexcept;
    ~ScopedJniLocalFrame();

    ScopedJniLocalFrame(const ScopedJniLocalFrame &) = delete;
    ScopedJniLocalFrame &operator=(const ScopedJniLocalFrame &) = delete;

    bool isActive() const noexcept;
    jobject pop(jobject result = nullptr) noexcept;

private:
    JNIEnv *environment_;
    bool active_;
};
std::string readJavaString(
        JNIEnv *environment,
        jstring value,
        const char *fieldName,
        const char *operation,
        uint64_t maxTextFieldBytes
);
/**
 * Converts validated UTF-8 into a Java String. Invalid UTF-8, an oversized
 * result, or a pending JNI allocation failure becomes NativeFailure rather
 * than being silently represented as a nullable field.
 */
jstring newUtf8StringOrThrow(JNIEnv *environment, const std::string &value);
jobjectArray newStringArray(
        JNIEnv *environment,
        const std::vector<std::string> &values
);

} // namespace taglib_android::internal
