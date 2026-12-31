#include "native_bridge_internal.h"

#include <limits>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <vector>

using namespace taglib_android::internal;

namespace {

constexpr const char *kRiffChunkInfoClass =
        "io/github/jub0h/taglib/android/internal/NativeRiffChunkInfo";
constexpr const char *kRiffChunkSnapshotClass =
        "io/github/jub0h/taglib/android/internal/NativeRiffChunkSnapshot";

jobjectArray newRiffChunkInfoArray(
        JNIEnv *environment,
        const std::vector<NativeRiffChunkInfo> &records
) {
    if (records.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw std::length_error("RIFF chunk count exceeds the JNI array limit.");
    }
    jclass dtoClass = findClassCached(environment, kRiffChunkInfoClass);
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
    const jmethodID constructor = getMethodIdCached(environment,
            dtoClass, "<init>", "(ILjava/lang/String;JJIZ)V");
    if (constructor == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jobjectArray result = environment->NewObjectArray(
            static_cast<jsize>(records.size()), dtoClass, nullptr);
    if (result == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    for (jsize index = 0; index < static_cast<jsize>(records.size()); ++index) {
        ScopedJniLocalFrame itemFrame(environment, 12);
        if (!itemFrame.isActive()) return nullptr;
        const NativeRiffChunkInfo &record = records[static_cast<size_t>(index)];
        jstring id = newUtf8StringOrThrow(environment, record.id);
        jobject item = nullptr;
        if (id != nullptr && !environment->ExceptionCheck()) {
            item = environment->NewObject(dtoClass, constructor,
                    static_cast<jint>(record.index), id,
                    static_cast<jlong>(record.dataSize),
                    static_cast<jlong>(record.offset),
                    static_cast<jint>(record.paddingSize),
                    record.known ? JNI_TRUE : JNI_FALSE);
        }
        if (id != nullptr) environment->DeleteLocalRef(id);
        if (item == nullptr || environment->ExceptionCheck()) {
            if (item != nullptr) environment->DeleteLocalRef(item);
            environment->DeleteLocalRef(result);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        environment->SetObjectArrayElement(result, index, item);
        environment->DeleteLocalRef(item);
        if (environment->ExceptionCheck()) {
            environment->DeleteLocalRef(result);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
    }
    environment->DeleteLocalRef(dtoClass);
    return result;
}

jobject newRiffChunkSnapshot(
        JNIEnv *environment,
        const std::vector<NativeRiffChunkInfo> &records
) {
    jclass dtoClass = findClassCached(environment, kRiffChunkSnapshotClass);
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
    const jmethodID constructor = getMethodIdCached(environment,
            dtoClass, "<init>",
            "([Lio/github/jub0h/taglib/android/internal/NativeRiffChunkInfo;I)V");
    if (constructor == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jobjectArray chunks = newRiffChunkInfoArray(environment, records);
    jobject result = nullptr;
    if (chunks != nullptr && !environment->ExceptionCheck()) {
        result = environment->NewObject(dtoClass, constructor, chunks,
                static_cast<jint>(records.size()));
    }
    if (chunks != nullptr) environment->DeleteLocalRef(chunks);
    environment->DeleteLocalRef(dtoClass);
    return environment->ExceptionCheck() ? nullptr : result;
}

} // namespace

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetRiffChunkSnapshot(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::vector<NativeRiffChunkInfo> records;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            if (!session->riffChunkSnapshot(&records)) return nullptr;
        }
        return newRiffChunkSnapshot(environment, records);
    } catch (...) {
        throwCurrentException(environment, "riffChunkSnapshot");
        return nullptr;
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeReadRiffChunkData(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint index
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const TagLib::ByteVector value = session->readRiffChunkData(index);
        if (value.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "readRiffChunkData",
                    "The RIFF chunk payload exceeds the JNI byte-array limit.");
        }
        jbyteArray result = environment->NewByteArray(static_cast<jsize>(value.size()));
        if (result == nullptr || environment->ExceptionCheck()) return nullptr;
        if (!value.isEmpty()) {
            environment->SetByteArrayRegion(result, 0,
                    static_cast<jsize>(value.size()),
                    reinterpret_cast<const jbyte *>(value.data()));
        }
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "readRiffChunkData");
        return nullptr;
    }
}
