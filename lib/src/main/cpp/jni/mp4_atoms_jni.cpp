#include "native_bridge_internal.h"

#include <limits>
#include <vector>

using namespace taglib_android::internal;

namespace {

constexpr const char *kMp4AtomClass =
        "io/github/jub0h/taglib/android/internal/NativeMp4Atom";

bool pending(JNIEnv *environment) {
    return environment->ExceptionCheck();
}

jobjectArray newMp4AtomArray(
        JNIEnv *environment,
        const std::vector<NativeMp4AtomRecord> &records
) {
    if (records.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw NativeFailure(kResourceLimit, "mp4Atoms",
                "The MP4 atom snapshot exceeds the JNI array limit.");
    }

    jclass dtoClass = findClassCached(environment, kMp4AtomClass);
    if (dtoClass == nullptr || pending(environment)) return nullptr;
    const jmethodID constructor = getMethodIdCached(environment,
            dtoClass, "<init>",
            "(JI[ILjava/lang/String;JJIJIZZLjava/lang/String;)V");
    if (constructor == nullptr || pending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    jobjectArray result = environment->NewObjectArray(
            static_cast<jsize>(records.size()), dtoClass, nullptr);
    if (result == nullptr || pending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    for (jsize index = 0; index < static_cast<jsize>(records.size()); ++index) {
        ScopedJniLocalFrame itemFrame(environment, 12);
        if (!itemFrame.isActive()) return nullptr;
        const NativeMp4AtomRecord &record = records[static_cast<size_t>(index)];
        if (record.path.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
            environment->DeleteLocalRef(result);
            environment->DeleteLocalRef(dtoClass);
            throw NativeFailure(kResourceLimit, "mp4Atoms",
                    "An MP4 atom path exceeds the JNI array limit.");
        }

        jintArray path = environment->NewIntArray(static_cast<jsize>(record.path.size()));
        if (path == nullptr || pending(environment)) {
            environment->DeleteLocalRef(result);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        if (!record.path.empty()) {
            environment->SetIntArrayRegion(path, 0,
                    static_cast<jsize>(record.path.size()), record.path.data());
        }
        jstring type = newUtf8StringOrThrow(environment, record.type);
        jstring userType = record.userTypeHex.empty()
                ? nullptr : newUtf8StringOrThrow(environment, record.userTypeHex);
        if (pending(environment) || type == nullptr
                || (!record.userTypeHex.empty() && userType == nullptr)) {
            environment->DeleteLocalRef(path);
            if (type != nullptr) environment->DeleteLocalRef(type);
            if (userType != nullptr) environment->DeleteLocalRef(userType);
            environment->DeleteLocalRef(result);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }

        jobject atom = environment->NewObject(
                dtoClass,
                constructor,
                static_cast<jlong>(record.snapshotGeneration),
                record.snapshotIndex,
                path,
                type,
                static_cast<jlong>(record.offsetBytes),
                static_cast<jlong>(record.sizeBytes),
                record.headerSizeBytes,
                static_cast<jlong>(record.payloadSizeBytes),
                record.depth,
                static_cast<jboolean>(record.isContainer),
                static_cast<jboolean>(record.usesExtendedSize),
                userType);
        if (atom != nullptr && !pending(environment)) {
            environment->SetObjectArrayElement(result, index, atom);
        }

        if (atom != nullptr) environment->DeleteLocalRef(atom);
        if (userType != nullptr) environment->DeleteLocalRef(userType);
        environment->DeleteLocalRef(type);
        environment->DeleteLocalRef(path);
        if (pending(environment)) {
            environment->DeleteLocalRef(result);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
    }

    environment->DeleteLocalRef(dtoClass);
    return result;
}

} // namespace

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMp4Atoms(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::vector<NativeMp4AtomRecord> records;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            records = session->mp4Atoms();
        }
        return newMp4AtomArray(environment, records);
    } catch (...) {
        throwCurrentException(environment, "mp4Atoms");
        return nullptr;
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMp4AtomPayload(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle,
        jlong snapshotGeneration,
        jint snapshotIndex
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return nullptr;
        if (snapshotGeneration <= 0) {
            throw NativeFailure(kInvalidArgument, "mp4AtomPayload",
                    "The MP4 atom snapshot generation is invalid.");
        }
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::vector<uint8_t> payload;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            payload = session->mp4AtomPayload(
                    static_cast<uint64_t>(snapshotGeneration), snapshotIndex);
        }
        if (payload.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "mp4AtomPayload",
                    "The MP4 atom payload exceeds the JNI byte-array limit.");
        }
        jbyteArray result = environment->NewByteArray(static_cast<jsize>(payload.size()));
        if (result == nullptr || pending(environment)) return nullptr;
        if (!payload.empty()) {
            environment->SetByteArrayRegion(result, 0,
                    static_cast<jsize>(payload.size()),
                    reinterpret_cast<const jbyte *>(payload.data()));
        }
        return pending(environment) ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "mp4AtomPayload");
        return nullptr;
    }
}
