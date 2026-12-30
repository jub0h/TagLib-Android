#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetApeFileInfo(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeApeFileInfoRecord record;
        if (!session->apeFileInfo(&record)) return nullptr;

        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeApeFileInfo");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        const jmethodID constructor = getMethodIdCached(environment,
                dtoClass, "<init>", "(ZZ)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject result = environment->NewObject(
                dtoClass,
                constructor,
                static_cast<jboolean>(record.hasApeTag),
                static_cast<jboolean>(record.hasID3v1Tag));
        environment->DeleteLocalRef(dtoClass);
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "apeFileInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetApeAudioProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeApeAudioPropertiesRecord record;
        if (!session->apeAudioProperties(&record)) return nullptr;

        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeApeAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        const jmethodID constructor = getMethodIdCached(environment,
                dtoClass, "<init>", "(IIJJIII)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject result = environment->NewObject(
                dtoClass,
                constructor,
                record.version,
                record.bitsPerSample,
                record.sampleFrames,
                record.durationMillis,
                record.bitrateKbps,
                record.sampleRateHz,
                record.channels);
        environment->DeleteLocalRef(dtoClass);
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "apeAudioProperties");
        return nullptr;
    }
}
