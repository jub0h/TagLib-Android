#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetAsfAudioProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeAsfAudioPropertiesRecord record;
        if (!session->asfAudioProperties(&record)) return nullptr;

        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeAsfAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        const jmethodID constructor = getMethodIdCached(environment,
                dtoClass, "<init>",
                "(IILjava/lang/String;Ljava/lang/String;Z)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }

        jstring codecName = newUtf8StringOrThrow(environment, record.codecName);
        jstring codecDescription = newUtf8StringOrThrow(environment, record.codecDescription);
        jobject result = nullptr;
        if (codecName != nullptr && codecDescription != nullptr
                && !environment->ExceptionCheck()) {
            result = environment->NewObject(
                    dtoClass,
                    constructor,
                    record.bitsPerSample,
                    record.codec,
                    codecName,
                    codecDescription,
                    static_cast<jboolean>(record.isEncrypted));
        }
        if (codecName != nullptr) environment->DeleteLocalRef(codecName);
        if (codecDescription != nullptr) environment->DeleteLocalRef(codecDescription);
        environment->DeleteLocalRef(dtoClass);
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "asfAudioProperties");
        return nullptr;
    }
}
