#include "native_bridge_internal.h"

#include <limits>
#include <string>
#include <vector>

using namespace taglib_android::internal;

namespace {

constexpr const char *kAttachmentClass =
        "io/github/jub0h/taglib/android/internal/NativeMatroskaAttachment";

bool pending(JNIEnv *environment) { return environment->ExceptionCheck(); }

jlong toJLongBits(uint64_t value) {
    static_assert(sizeof(jlong) == sizeof(uint64_t), "JNI long must be 64-bit.");
    jlong result = 0;
    std::memcpy(&result, &value, sizeof(result));
    return result;
}

uint64_t fromJLongBits(jlong value) {
    uint64_t result = 0U;
    std::memcpy(&result, &value, sizeof(result));
    return result;
}

jbyteArray newAttachmentBytes(JNIEnv *environment, const TagLib::ByteVector &data) {
    if (static_cast<uint64_t>(data.size())
            > static_cast<uint64_t>(std::numeric_limits<jsize>::max())) {
        throw NativeFailure(kResourceLimit, "readMatroskaAttachment",
                "The Matroska attachment exceeds the JNI byte-array limit.");
    }
    const jsize size = static_cast<jsize>(data.size());
    jbyteArray result = environment->NewByteArray(size);
    if (result == nullptr || pending(environment)) return nullptr;
    if (size > 0) {
        environment->SetByteArrayRegion(result, 0, size,
                reinterpret_cast<const jbyte *>(data.data()));
    }
    return pending(environment) ? nullptr : result;
}

jobject newAttachment(JNIEnv *environment, const NativeMatroskaAttachmentRecord &record) {
    jclass dtoClass = findClassCached(environment, kAttachmentClass);
    if (dtoClass == nullptr || pending(environment)) return nullptr;
    const jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>",
            "(ILjava/lang/String;Ljava/lang/String;Ljava/lang/String;JJ)V");
    if (constructor == nullptr || pending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jstring fileName = newUtf8StringOrThrow(environment, record.fileName);
    jstring mediaType = newUtf8StringOrThrow(environment, record.mediaType);
    jstring description = newUtf8StringOrThrow(environment, record.description);
    jobject result = nullptr;
    if (fileName != nullptr && mediaType != nullptr && description != nullptr && !pending(environment)) {
        result = environment->NewObject(dtoClass, constructor,
                record.index, fileName, mediaType, description,
                toJLongBits(record.uid), static_cast<jlong>(record.sizeBytes));
    }
    if (fileName != nullptr) environment->DeleteLocalRef(fileName);
    if (mediaType != nullptr) environment->DeleteLocalRef(mediaType);
    if (description != nullptr) environment->DeleteLocalRef(description);
    environment->DeleteLocalRef(dtoClass);
    return pending(environment) ? nullptr : result;
}

NativeMatroskaAttachmentInputRecord readAttachmentInput(
        JNIEnv *environment,
        jstring fileName,
        jstring mediaType,
        jstring description,
        jlong uid,
        jbyteArray data,
        NativeSession &session,
        const char *operation
) {
    NativeMatroskaAttachmentInputRecord result;
    if (fileName == nullptr || mediaType == nullptr || data == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "Matroska attachment file name, MIME type, and data are required.");
    }
    result.fileName = readJavaString(environment, fileName,
            "A Matroska attachment file name", operation, session.maxTextFieldBytes());
    result.mediaType = readJavaString(environment, mediaType,
            "A Matroska attachment MIME type", operation, session.maxTextFieldBytes());
    if (description != nullptr) {
        result.description = readJavaString(environment, description,
                "A Matroska attachment description", operation, session.maxTextFieldBytes());
    }
    result.uid = fromJLongBits(uid);
    const jsize count = environment->GetArrayLength(data);
    if (count <= 0 || static_cast<uint64_t>(count) > session.maxAttachmentBytes()) {
        throw NativeFailure(kResourceLimit, operation,
                "Matroska attachment data exceeds maxAttachmentBytes.",
                0, "maxAttachmentBytes", static_cast<jlong>(count),
                static_cast<jlong>(session.maxAttachmentBytes()));
    }
    result.data.resize(static_cast<size_t>(count));
    environment->GetByteArrayRegion(data, 0, count,
            reinterpret_cast<jbyte *>(result.data.data()));
    if (pending(environment)) return {};
    return result;
}

} // namespace

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMatroskaAttachments(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return nullptr;
        auto session = acquireSession(handle);
        std::vector<NativeMatroskaAttachmentRecord> items;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            items = session->matroskaAttachments();
        }
        if (items.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "matroskaAttachments",
                    "Matroska attachment count exceeds the JNI array limit.");
        }
        jclass dtoClass = findClassCached(environment, kAttachmentClass);
        if (dtoClass == nullptr || pending(environment)) return nullptr;
        jobjectArray result = environment->NewObjectArray(
                static_cast<jsize>(items.size()), dtoClass, nullptr);
        if (result == nullptr || pending(environment)) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        for (jsize index = 0; index < static_cast<jsize>(items.size()); ++index) {
            ScopedJniLocalFrame itemFrame(environment, 16);
            if (!itemFrame.isActive()) return nullptr;
            jobject item = newAttachment(environment, items[static_cast<size_t>(index)]);
            if (item == nullptr || pending(environment)) {
                if (item != nullptr) environment->DeleteLocalRef(item);
                environment->DeleteLocalRef(result);
                environment->DeleteLocalRef(dtoClass);
                return nullptr;
            }
            environment->SetObjectArrayElement(result, index, item);
            environment->DeleteLocalRef(item);
            if (pending(environment)) {
                environment->DeleteLocalRef(result);
                environment->DeleteLocalRef(dtoClass);
                return nullptr;
            }
        }
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "matroskaAttachments");
        return nullptr;
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeReadMatroskaAttachment(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint index
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return nullptr;
        if (index < 0) {
            throw NativeFailure(kInvalidArgument, "readMatroskaAttachment",
                    "Matroska attachment index must not be negative.");
        }
        auto session = acquireSession(handle);
        TagLib::ByteVector data;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            data = session->readMatroskaAttachment(static_cast<unsigned int>(index));
        }
        return newAttachmentBytes(environment, data);
    } catch (...) {
        throwCurrentException(environment, "readMatroskaAttachment");
        return nullptr;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeAddMatroskaAttachment(
        JNIEnv *environment, jclass bridgeClass, jlong handle,
        jstring fileName, jstring mediaType, jstring description, jlong uid, jbyteArray data
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return JNI_FALSE;
        auto session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const auto input = readAttachmentInput(environment, fileName, mediaType,
                description, uid, data, *session, "addMatroskaAttachment");
        return session->addMatroskaAttachment(input) ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "addMatroskaAttachment");
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeReplaceMatroskaAttachment(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint index,
        jstring fileName, jstring mediaType, jstring description, jlong uid, jbyteArray data
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return JNI_FALSE;
        if (index < 0) {
            throw NativeFailure(kInvalidArgument, "replaceMatroskaAttachment",
                    "Matroska attachment index must not be negative.");
        }
        auto session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const auto input = readAttachmentInput(environment, fileName, mediaType,
                description, uid, data, *session, "replaceMatroskaAttachment");
        return session->replaceMatroskaAttachment(static_cast<unsigned int>(index), input)
                ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "replaceMatroskaAttachment");
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveMatroskaAttachment(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint index
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return JNI_FALSE;
        if (index < 0) {
            throw NativeFailure(kInvalidArgument, "removeMatroskaAttachment",
                    "Matroska attachment index must not be negative.");
        }
        auto session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        return session->removeMatroskaAttachment(static_cast<unsigned int>(index))
                ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "removeMatroskaAttachment");
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveAllMatroskaAttachments(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return JNI_FALSE;
        auto session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        return session->removeAllMatroskaAttachments() ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "removeAllMatroskaAttachments");
        return JNI_FALSE;
    }
}
