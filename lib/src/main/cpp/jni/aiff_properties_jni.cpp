#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetAiffAudioProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        ScopedJniByteArrayBudget byteBudget("aiffAudioProperties", session->maxMetadataBytes(),
                session->maxMetadataBytes());
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeAiffAudioPropertiesRecord record;
        if (!session->aiffAudioProperties(&record)) return nullptr;

        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeAiffAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        const jmethodID constructor = getMethodIdCached(environment,
                dtoClass, "<init>", "(IJZ[BLjava/lang/String;)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }

        jbyteArray compressionType = newJniByteArray(environment,
                record.compressionType.data(), record.compressionType.size());
        if (compressionType == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jstring compressionName = nullptr;
        if (!environment->ExceptionCheck()) {
            compressionName = newUtf8StringOrThrow(environment, record.compressionName);
        }
        jobject result = nullptr;
        if (!environment->ExceptionCheck() && compressionName != nullptr) {
            result = environment->NewObject(
                    dtoClass,
                    constructor,
                    record.bitsPerSample,
                    record.sampleFrames,
                    static_cast<jboolean>(record.isAiffC),
                    compressionType,
                    compressionName);
        }
        if (compressionName != nullptr) environment->DeleteLocalRef(compressionName);
        environment->DeleteLocalRef(compressionType);
        environment->DeleteLocalRef(dtoClass);
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "aiffAudioProperties");
        return nullptr;
    }
}
