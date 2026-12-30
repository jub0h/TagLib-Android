#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetDsfAudioProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeDsfAudioPropertiesRecord record;
        if (!session->dsfAudioProperties(&record)) return nullptr;

        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeDsfAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        const jmethodID constructor = getMethodIdCached(environment,
                dtoClass, "<init>", "(IIIIJI)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }

        jobject result = environment->NewObject(
                dtoClass,
                constructor,
                record.formatVersion,
                record.formatId,
                record.channelType,
                record.bitsPerSample,
                record.sampleCount,
                record.blockSizePerChannel);
        environment->DeleteLocalRef(dtoClass);
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "dsfAudioProperties");
        return nullptr;
    }
}
