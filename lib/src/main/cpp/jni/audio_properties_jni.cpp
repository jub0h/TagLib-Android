#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetAudioProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        NativeAudioPropertiesSnapshot snapshot;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            TagLib::AudioProperties *properties = session->audioProperties("audioProperties");
            snapshot = snapshotAudioProperties(properties, session->format());
            session->verifyStream("audioProperties");
        }
        return newAudioProperties(environment, snapshot);
    } catch (...) {
        throwCurrentException(environment, "audioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMpegAudioProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureOpen("mpegAudioProperties");
        taglib_android::ScopedCompressionBudget compressionScope(session->compressionBudgetState());
        taglib_android::ScopedContainerBudget containerScope(session->containerBudgetState());
        TagLib::MPEG::File *file = session->mpegFile("mpegAudioProperties");
        if (file == nullptr) {
            session->verifyStream("mpegAudioProperties");
            return nullptr;
        }
        TagLib::MPEG::Properties *properties = file->audioProperties();
        if (properties == nullptr) {
            session->verifyStream("mpegAudioProperties");
            return nullptr;
        }

        jlong values[19] = {};
        values[0] = std::max(0, properties->bitrate());
        values[1] = std::max(0, properties->sampleRate());
        values[2] = std::max(0, properties->channels());
        values[3] = static_cast<jint>(properties->version());
        values[4] = properties->layer();
        values[5] = properties->protectionEnabled() ? 1 : 0;
        values[6] = static_cast<jint>(properties->channelMode());
        values[7] = static_cast<jint>(properties->channelConfiguration());
        values[8] = properties->isADTS() ? 1 : 0;
        values[9] = properties->isCopyrighted() ? 1 : 0;
        values[10] = properties->isOriginal() ? 1 : 0;
        values[11] = -1;
        values[12] = -1;
        values[13] = -1;
        values[14] = -1;
        values[15] = -1;
        values[16] = 0;
        values[17] = -1;
        values[18] = -1;

        const TagLib::offset_t firstFrame = file->firstFrameOffset();
        if (firstFrame >= 0) {
            TagLib::MPEG::Header header(file, firstFrame, true);
            if (header.isValid()) {
                values[11] = std::max(0, header.bitrate());
                values[12] = std::max(0, header.sampleRate());
                values[13] = header.isPadded() ? 1 : 0;
                values[14] = std::max(0, header.frameLength());
                values[15] = std::max(0, header.samplesPerFrame());
            }
        }

        const TagLib::MPEG::XingHeader *xing = properties->xingHeader();
        if (xing != nullptr && xing->isValid()) {
            values[16] = static_cast<jlong>(xing->type());
            values[17] = static_cast<jlong>(xing->totalFrames());
            values[18] = static_cast<jlong>(xing->totalSize());
        }

        const jint duration = properties->lengthInMilliseconds();
        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeMpegAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>", "(J[J)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jlongArray data = environment->NewLongArray(19);
        if (data == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        environment->SetLongArrayRegion(data, 0, 19, values);
        jobject result = nullptr;
        if (!environment->ExceptionCheck()) {
            result = environment->NewObject(dtoClass, constructor,
                    static_cast<jlong>(std::max(0, duration)), data);
        }
        environment->DeleteLocalRef(data);
        environment->DeleteLocalRef(dtoClass);
        session->verifyStream("mpegAudioProperties");
        return result;
    } catch (...) {
        throwCurrentException(environment, "mpegAudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetVorbisAudioProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeVorbisAudioProperties properties;
        if (!session->vorbisAudioProperties(&properties)) return nullptr;
        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeVorbisAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>", "(IIII)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject result = environment->NewObject(dtoClass, constructor,
                static_cast<jint>(properties.vorbisVersion),
                static_cast<jint>(properties.bitrateMaximum),
                static_cast<jint>(properties.bitrateNominal),
                static_cast<jint>(properties.bitrateMinimum));
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "vorbisAudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetOpusAudioProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeOpusAudioProperties properties;
        if (!session->opusAudioProperties(&properties)) return nullptr;
        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeOpusAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>", "(III)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject result = environment->NewObject(dtoClass, constructor,
                static_cast<jint>(properties.opusVersion),
                static_cast<jint>(properties.inputSampleRate),
                static_cast<jint>(properties.outputGain));
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "opusAudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetSpeexAudioProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeSpeexAudioProperties properties;
        if (!session->speexAudioProperties(&properties)) return nullptr;
        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeSpeexAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>", "(II)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject result = environment->NewObject(dtoClass, constructor,
                static_cast<jint>(properties.speexVersion),
                static_cast<jint>(properties.bitrateNominal));
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "speexAudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetOggFlacAudioProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeFlacAudioProperties properties;
        if (!session->oggFlacAudioProperties(&properties)) return nullptr;
        if (properties.sampleFrames > static_cast<uint64_t>(std::numeric_limits<jlong>::max())
                || properties.signature.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "oggFlacAudioProperties",
                    "Ogg FLAC technical properties exceed the JNI representation limits.");
        }
        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeFlacAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>", "(IJ[B)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jbyteArray signature = environment->NewByteArray(
                static_cast<jsize>(properties.signature.size()));
        if (signature == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        if (!properties.signature.isEmpty()) {
            environment->SetByteArrayRegion(signature, 0,
                    static_cast<jsize>(properties.signature.size()),
                    reinterpret_cast<const jbyte *>(properties.signature.data()));
        }
        jobject result = nullptr;
        if (!environment->ExceptionCheck()) {
            result = environment->NewObject(dtoClass, constructor,
                    static_cast<jint>(properties.bitsPerSample),
                    static_cast<jlong>(properties.sampleFrames), signature);
        }
        environment->DeleteLocalRef(signature);
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "oggFlacAudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetFlacAudioProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeFlacAudioProperties properties;
        if (!session->flacAudioProperties(&properties)) return nullptr;
        if (properties.sampleFrames > static_cast<uint64_t>(std::numeric_limits<jlong>::max())
                || properties.signature.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "flacAudioProperties",
                    "FLAC technical properties exceed the JNI representation limits.");
        }
        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeFlacAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>", "(IJ[B)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jbyteArray signature = environment->NewByteArray(static_cast<jsize>(properties.signature.size()));
        if (signature == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        if (!properties.signature.isEmpty()) {
            environment->SetByteArrayRegion(signature, 0,
                    static_cast<jsize>(properties.signature.size()),
                    reinterpret_cast<const jbyte *>(properties.signature.data()));
        }
        jobject result = nullptr;
        if (!environment->ExceptionCheck()) {
            result = environment->NewObject(dtoClass, constructor,
                    static_cast<jint>(properties.bitsPerSample),
                    static_cast<jlong>(properties.sampleFrames), signature);
        }
        environment->DeleteLocalRef(signature);
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "flacAudioProperties");
        return nullptr;
    }
}
