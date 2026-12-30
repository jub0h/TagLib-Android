#include "native_bridge_internal.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <vector>

using namespace taglib_android::internal;

namespace {

constexpr const char *kWavBroadcastInfoClass =
        "io/github/jub0h/taglib/android/internal/NativeWavBroadcastInfo";

jobject newWavBroadcastInfo(JNIEnv *environment, const NativeWavBroadcastInfo &info) {
    jclass dtoClass = findClassCached(environment, kWavBroadcastInfoClass);
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
    const jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>", "(ZZ)V");
    if (constructor == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jobject result = environment->NewObject(dtoClass, constructor,
            info.hasBextData ? JNI_TRUE : JNI_FALSE,
            info.hasIXMLData ? JNI_TRUE : JNI_FALSE);
    environment->DeleteLocalRef(dtoClass);
    return environment->ExceptionCheck() ? nullptr : result;
}

} // namespace

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetWavBroadcastInfo(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeWavBroadcastInfo info;
        if (!session->wavBroadcastInfo(&info)) return nullptr;
        return newWavBroadcastInfo(environment, info);
    } catch (...) {
        throwCurrentException(environment, "wavBroadcastInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetWavBextData(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        TagLib::ByteVector value;
        if (!session->wavBextData(&value)) return nullptr;
        if (value.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "wavBextData",
                    "The WAV BEXT data exceeds the JNI array limit.");
        }
        jbyteArray result = environment->NewByteArray(static_cast<jsize>(value.size()));
        if (result == nullptr || environment->ExceptionCheck()) return nullptr;
        if (!value.isEmpty()) {
            environment->SetByteArrayRegion(result, 0, static_cast<jsize>(value.size()),
                    reinterpret_cast<const jbyte *>(value.data()));
        }
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "wavBextData");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetWavBextData(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jbyteArray valueObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        std::vector<jbyte> bytes;
        if (valueObject != nullptr) {
            const jsize count = environment->GetArrayLength(valueObject);
            if (count < 0 || static_cast<uint64_t>(count) > session->maxMetadataBytes()
                    || static_cast<uint64_t>(count) > 0xFFFFFFFFULL) {
                throw NativeFailure(kResourceLimit, "setWavBextData",
                        "The WAV BEXT data exceeds maxMetadataBytes or the RIFF chunk-size limit.",
                        0, "maxMetadataBytes", count,
                        static_cast<jlong>(std::min<uint64_t>(session->maxMetadataBytes(), 0xFFFFFFFFULL)));
            }
            bytes.resize(static_cast<size_t>(count));
            if (count > 0) {
                environment->GetByteArrayRegion(valueObject, 0, count, bytes.data());
                if (environment->ExceptionCheck()) return;
            }
        }
        const char *data = bytes.empty() ? "" : reinterpret_cast<const char *>(bytes.data());
        session->setWavBextData(TagLib::ByteVector(data, static_cast<unsigned int>(bytes.size())));
    } catch (...) {
        throwCurrentException(environment, "setWavBextData");
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetWavIXMLData(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        std::string value;
        if (!session->wavIXMLData(&value)) return nullptr;
        jstring result = newUtf8StringOrThrow(environment, value);
        if (result == nullptr && !environment->ExceptionCheck()) {
            throw NativeFailure(kInvalidFile, "wavIXMLData",
                    "The WAV iXML text could not be represented as a valid JNI UTF-8 string.");
        }
        return result;
    } catch (...) {
        throwCurrentException(environment, "wavIXMLData");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetWavIXMLData(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring valueObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string value = valueObject == nullptr ? std::string()
                : readJavaString(environment, valueObject, "WAV iXML data", "setWavIXMLData",
                        session->maxTextFieldBytes());
        if (environment->ExceptionCheck()) return;
        session->setWavIXMLData(value);
    } catch (...) {
        throwCurrentException(environment, "setWavIXMLData");
    }
}
