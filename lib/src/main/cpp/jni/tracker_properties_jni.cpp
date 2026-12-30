#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetModAudioProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeModAudioPropertiesRecord record;
        if (!session->modAudioProperties(&record)) return nullptr;

        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeModAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        const jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>", "(JI)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject result = environment->NewObject(dtoClass, constructor,
                record.instrumentCount, record.lengthInPatterns);
        environment->DeleteLocalRef(dtoClass);
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "modAudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetItAudioProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeItAudioPropertiesRecord record;
        if (!session->itAudioProperties(&record)) return nullptr;

        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeItAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        const jmethodID constructor = getMethodIdCached(environment,
                dtoClass, "<init>", "(IZIIIIIIIIIIIII)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject result = environment->NewObject(
                dtoClass,
                constructor,
                record.lengthInPatterns,
                static_cast<jboolean>(record.stereo),
                record.instrumentCount,
                record.sampleCount,
                record.patternCount,
                record.version,
                record.compatibleVersion,
                record.flags,
                record.special,
                record.globalVolume,
                record.mixVolume,
                record.tempo,
                record.bpmSpeed,
                record.panningSeparation,
                record.pitchWheelDepth);
        environment->DeleteLocalRef(dtoClass);
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "itAudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetS3mAudioProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeS3mAudioPropertiesRecord record;
        if (!session->s3mAudioProperties(&record)) return nullptr;

        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeS3mAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        const jmethodID constructor = getMethodIdCached(environment,
                dtoClass, "<init>", "(IZIIIIIIIII)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject result = environment->NewObject(
                dtoClass,
                constructor,
                record.lengthInPatterns,
                static_cast<jboolean>(record.stereo),
                record.sampleCount,
                record.patternCount,
                record.flags,
                record.trackerVersion,
                record.fileFormatVersion,
                record.globalVolume,
                record.masterVolume,
                record.tempo,
                record.bpmSpeed);
        environment->DeleteLocalRef(dtoClass);
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "s3mAudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetXmAudioProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeXmAudioPropertiesRecord record;
        if (!session->xmAudioProperties(&record)) return nullptr;

        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeXmAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        const jmethodID constructor = getMethodIdCached(environment,
                dtoClass, "<init>", "(IIIIIJIII)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject result = environment->NewObject(
                dtoClass,
                constructor,
                record.lengthInPatterns,
                record.version,
                record.restartPosition,
                record.patternCount,
                record.instrumentCount,
                record.sampleCount,
                record.flags,
                record.tempo,
                record.bpmSpeed);
        environment->DeleteLocalRef(dtoClass);
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "xmAudioProperties");
        return nullptr;
    }
}
