#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMp4AudioProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeMp4AudioPropertiesRecord record;
        if (!session->mp4AudioProperties(&record)) return nullptr;

        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeMp4AudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        const jmethodID constructor = getMethodIdCached(environment,
                dtoClass, "<init>", "(JIIIIZILjava/lang/String;)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jstring codecId = newUtf8StringOrThrow(environment, record.codecId);
        if (codecId == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject result = environment->NewObject(
                dtoClass,
                constructor,
                record.durationMillis,
                record.bitrateKbps,
                record.sampleRateHz,
                record.channels,
                record.bitsPerSample,
                static_cast<jboolean>(record.isEncrypted),
                record.codec,
                codecId);
        environment->DeleteLocalRef(codecId);
        environment->DeleteLocalRef(dtoClass);
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "mp4AudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeHasMp4Tag(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return JNI_FALSE;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        return session->hasMp4Tag() ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "hasMp4Tag");
        return JNI_FALSE;
    }
}
