#include "native_bridge_internal.h"

#include <limits>
#include <stdexcept>
#include <vector>

using namespace taglib_android::internal;

namespace {

constexpr const char *kDsdiffChunkInfoClass =
        "io/github/jub0h/taglib/android/internal/NativeDsdiffChunkInfo";
constexpr const char *kDsdiffChunkSnapshotClass =
        "io/github/jub0h/taglib/android/internal/NativeDsdiffChunkSnapshot";

jobjectArray newDsdiffChunkInfoArray(
        JNIEnv *environment,
        const std::vector<NativeDsdiffChunkInfo> &records
) {
    if (records.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw std::length_error("DSDIFF chunk count exceeds the JNI array limit.");
    }
    jclass dtoClass = findClassCached(environment, kDsdiffChunkInfoClass);
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
    const jmethodID constructor = getMethodIdCached(environment,
            dtoClass, "<init>", "(IILjava/lang/String;JJIZZ)V");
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
        const NativeDsdiffChunkInfo &record = records[static_cast<size_t>(index)];
        jstring id = newUtf8StringOrThrow(environment, record.id);
        jobject item = nullptr;
        if (id != nullptr && !environment->ExceptionCheck()) {
            item = environment->NewObject(dtoClass, constructor,
                    record.index, record.parentIndex, id,
                    static_cast<jlong>(record.dataSize),
                    static_cast<jlong>(record.offset),
                    record.paddingSize,
                    record.known ? JNI_TRUE : JNI_FALSE,
                    record.container ? JNI_TRUE : JNI_FALSE);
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

jobject newDsdiffChunkSnapshot(
        JNIEnv *environment,
        const std::vector<NativeDsdiffChunkInfo> &records
) {
    jclass dtoClass = findClassCached(environment, kDsdiffChunkSnapshotClass);
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
    const jmethodID constructor = getMethodIdCached(environment,
            dtoClass, "<init>",
            "([Lio/github/jub0h/taglib/android/internal/NativeDsdiffChunkInfo;I)V");
    if (constructor == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jobjectArray chunks = newDsdiffChunkInfoArray(environment, records);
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
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetDsdiffChunkSnapshot(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::vector<NativeDsdiffChunkInfo> records;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            if (!session->dsdiffChunkSnapshot(&records)) return nullptr;
        }
        return newDsdiffChunkSnapshot(environment, records);
    } catch (...) {
        throwCurrentException(environment, "dsdiffChunkSnapshot");
        return nullptr;
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeReadDsdiffChunkData(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint index
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const TagLib::ByteVector value = session->readDsdiffChunkData(index);
        if (value.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "readDsdiffChunkData",
                    "The DSDIFF chunk payload exceeds the JNI byte-array limit.");
        }
        jbyteArray result = environment->NewByteArray(static_cast<jsize>(value.size()));
        if (result == nullptr || environment->ExceptionCheck()) return nullptr;
        if (!value.isEmpty()) {
            environment->SetByteArrayRegion(result, 0, static_cast<jsize>(value.size()),
                    reinterpret_cast<const jbyte *>(value.data()));
        }
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "readDsdiffChunkData");
        return nullptr;
    }
}
