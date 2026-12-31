#include "native_bridge_internal.h"

#include <limits>
#include <string>
#include <vector>

using namespace taglib_android::internal;

namespace {

constexpr const char *kMatroskaSimpleTagClass =
        "io/github/jub0h/taglib/android/internal/NativeMatroskaSimpleTag";

bool pending(JNIEnv *environment) {
    return environment->ExceptionCheck();
}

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

jbyteArray newByteArray(JNIEnv *environment, const std::vector<uint8_t> &bytes) {
    if (bytes.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw std::length_error("Matroska SimpleTag binary value exceeds the JNI array limit.");
    }
    jbyteArray result = environment->NewByteArray(static_cast<jsize>(bytes.size()));
    if (result == nullptr || pending(environment)) return nullptr;
    if (!bytes.empty()) {
        environment->SetByteArrayRegion(result, 0, static_cast<jsize>(bytes.size()),
                reinterpret_cast<const jbyte *>(bytes.data()));
    }
    return pending(environment) ? nullptr : result;
}

std::vector<uint8_t> readByteArray(
        JNIEnv *environment,
        jbyteArray array,
        uint64_t maximumBytes
) {
    if (array == nullptr) {
        throw NativeFailure(kInvalidArgument, "matroskaSimpleTag",
                "The binary SimpleTag value must not be null.");
    }
    const jsize count = environment->GetArrayLength(array);
    if (count < 0 || static_cast<uint64_t>(count) > maximumBytes) {
        throw NativeFailure(kResourceLimit, "matroskaSimpleTag",
                "The binary SimpleTag value exceeds maxMetadataBytes.", 0,
                "maxMetadataBytes", static_cast<jlong>(count),
                static_cast<jlong>(maximumBytes));
    }
    std::vector<jbyte> raw(static_cast<size_t>(count));
    if (count > 0) {
        environment->GetByteArrayRegion(array, 0, count, raw.data());
        if (pending(environment)) return {};
    }
    std::vector<uint8_t> result;
    result.reserve(raw.size());
    for (const jbyte value : raw) {
        result.push_back(static_cast<uint8_t>(value));
    }
    return result;
}

jobject newMatroskaSimpleTag(
        JNIEnv *environment,
        const NativeMatroskaSimpleTagRecord &record
) {
    jclass dtoClass = findClassCached(environment, kMatroskaSimpleTagClass);
    if (dtoClass == nullptr || pending(environment)) return nullptr;
    const jmethodID constructor = getMethodIdCached(environment,
            dtoClass, "<init>",
            "(Ljava/lang/String;Ljava/lang/String;[BILjava/lang/String;ZJJJJ)V");
    if (constructor == nullptr || pending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jstring name = newUtf8StringOrThrow(environment, record.name);
    jstring value = record.isBinary ? nullptr : newUtf8StringOrThrow(environment, record.value);
    jbyteArray binaryValue = record.isBinary ? newByteArray(environment, record.binaryValue) : nullptr;
    jstring language = newUtf8StringOrThrow(environment, record.language);
    jobject result = nullptr;
    if (name != nullptr && language != nullptr
            && (!record.isBinary || binaryValue != nullptr)
            && (record.isBinary || value != nullptr) && !pending(environment)) {
        jvalue arguments[10]{};
        arguments[0].l = name;
        arguments[1].l = value;
        arguments[2].l = binaryValue;
        arguments[3].i = record.targetTypeValue;
        arguments[4].l = language;
        arguments[5].z = record.defaultLanguage ? JNI_TRUE : JNI_FALSE;
        arguments[6].j = toJLongBits(record.trackUid);
        arguments[7].j = toJLongBits(record.editionUid);
        arguments[8].j = toJLongBits(record.chapterUid);
        arguments[9].j = toJLongBits(record.attachmentUid);
        result = environment->NewObjectA(dtoClass, constructor, arguments);
    }
    if (name != nullptr) environment->DeleteLocalRef(name);
    if (value != nullptr) environment->DeleteLocalRef(value);
    if (binaryValue != nullptr) environment->DeleteLocalRef(binaryValue);
    if (language != nullptr) environment->DeleteLocalRef(language);
    environment->DeleteLocalRef(dtoClass);
    return pending(environment) ? nullptr : result;
}

NativeMatroskaSimpleTagRecord readMatroskaSimpleTag(
        JNIEnv *environment,
        jobject object,
        NativeSession &session
) {
    if (object == nullptr) {
        throw NativeFailure(kInvalidArgument, "matroskaSimpleTag",
                "The Matroska SimpleTag must not be null.");
    }
    jclass dtoClass = environment->GetObjectClass(object);
    if (dtoClass == nullptr || pending(environment)) {
        throw NativeFailure(kNativeUnknown, "matroskaSimpleTag",
                "Could not inspect the Matroska SimpleTag DTO.");
    }
    const jfieldID nameField = getFieldIdCached(environment, dtoClass, "name", "Ljava/lang/String;");
    const jfieldID valueField = getFieldIdCached(environment, dtoClass, "value", "Ljava/lang/String;");
    const jfieldID binaryField = getFieldIdCached(environment, dtoClass, "binaryValue", "[B");
    const jfieldID targetField = getFieldIdCached(environment, dtoClass, "targetTypeValue", "I");
    const jfieldID languageField = getFieldIdCached(environment, dtoClass, "language", "Ljava/lang/String;");
    const jfieldID defaultField = getFieldIdCached(environment, dtoClass, "defaultLanguage", "Z");
    const jfieldID trackUidField = getFieldIdCached(environment, dtoClass, "trackUid", "J");
    const jfieldID editionUidField = getFieldIdCached(environment, dtoClass, "editionUid", "J");
    const jfieldID chapterUidField = getFieldIdCached(environment, dtoClass, "chapterUid", "J");
    const jfieldID attachmentUidField = getFieldIdCached(environment, dtoClass, "attachmentUid", "J");
    if (nameField == nullptr || valueField == nullptr || binaryField == nullptr
            || targetField == nullptr || languageField == nullptr || defaultField == nullptr
            || trackUidField == nullptr || editionUidField == nullptr
            || chapterUidField == nullptr || attachmentUidField == nullptr || pending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        throw NativeFailure(kNativeUnknown, "matroskaSimpleTag",
                "The Matroska SimpleTag DTO layout is invalid.");
    }

    auto name = static_cast<jstring>(environment->GetObjectField(object, nameField));
    auto value = static_cast<jstring>(environment->GetObjectField(object, valueField));
    auto binary = static_cast<jbyteArray>(environment->GetObjectField(object, binaryField));
    auto language = static_cast<jstring>(environment->GetObjectField(object, languageField));
    NativeMatroskaSimpleTagRecord result;
    result.targetTypeValue = environment->GetIntField(object, targetField);
    result.defaultLanguage = environment->GetBooleanField(object, defaultField) == JNI_TRUE;
    result.trackUid = fromJLongBits(environment->GetLongField(object, trackUidField));
    result.editionUid = fromJLongBits(environment->GetLongField(object, editionUidField));
    result.chapterUid = fromJLongBits(environment->GetLongField(object, chapterUidField));
    result.attachmentUid = fromJLongBits(environment->GetLongField(object, attachmentUidField));

    const bool validValueShape = (value != nullptr) != (binary != nullptr);
    if (name == nullptr || language == nullptr || !validValueShape || pending(environment)) {
        if (name != nullptr) environment->DeleteLocalRef(name);
        if (value != nullptr) environment->DeleteLocalRef(value);
        if (binary != nullptr) environment->DeleteLocalRef(binary);
        if (language != nullptr) environment->DeleteLocalRef(language);
        environment->DeleteLocalRef(dtoClass);
        throw NativeFailure(kInvalidArgument, "matroskaSimpleTag",
                "A Matroska SimpleTag requires a name, language, and exactly one text or binary value.");
    }

    result.name = readJavaString(environment, name, "A Matroska SimpleTag name",
            "matroskaSimpleTag", session.maxTextFieldBytes());
    result.language = readJavaString(environment, language, "A Matroska SimpleTag language",
            "matroskaSimpleTag", session.maxTextFieldBytes());
    result.isBinary = binary != nullptr;
    if (result.isBinary) {
        result.binaryValue = readByteArray(environment, binary, session.maxMetadataBytes());
    } else {
        result.value = readJavaString(environment, value, "A Matroska SimpleTag value",
                "matroskaSimpleTag", session.maxTextFieldBytes());
    }

    environment->DeleteLocalRef(name);
    if (value != nullptr) environment->DeleteLocalRef(value);
    if (binary != nullptr) environment->DeleteLocalRef(binary);
    environment->DeleteLocalRef(language);
    environment->DeleteLocalRef(dtoClass);
    if (pending(environment)) {
        throw NativeFailure(kNativeUnknown, "matroskaSimpleTag",
                "Could not read the Matroska SimpleTag DTO.");
    }
    return result;
}

} // namespace

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMatroskaSimpleTags(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::vector<NativeMatroskaSimpleTagRecord> tags;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            tags = session->matroskaSimpleTags();
        }
        jclass dtoClass = findClassCached(environment, kMatroskaSimpleTagClass);
        if (dtoClass == nullptr || pending(environment)) return nullptr;
        if (tags.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
            environment->DeleteLocalRef(dtoClass);
            throw std::length_error("Matroska SimpleTag count exceeds the JNI array limit.");
        }
        jobjectArray result = environment->NewObjectArray(static_cast<jsize>(tags.size()),
                dtoClass, nullptr);
        if (result == nullptr || pending(environment)) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        for (jsize index = 0; index < static_cast<jsize>(tags.size()); ++index) {
            ScopedJniLocalFrame itemFrame(environment, 16);
            if (!itemFrame.isActive()) return nullptr;
            jobject tag = newMatroskaSimpleTag(environment, tags[static_cast<size_t>(index)]);
            if (tag == nullptr || pending(environment)) {
                environment->DeleteLocalRef(result);
                environment->DeleteLocalRef(dtoClass);
                return nullptr;
            }
            environment->SetObjectArrayElement(result, index, tag);
            environment->DeleteLocalRef(tag);
            if (pending(environment)) {
                environment->DeleteLocalRef(result);
                environment->DeleteLocalRef(dtoClass);
                return nullptr;
            }
        }
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "matroskaSimpleTags");
        return nullptr;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeAddMatroskaSimpleTag(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jobject tagObject
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return JNI_FALSE;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const NativeMatroskaSimpleTagRecord tag =
                readMatroskaSimpleTag(environment, tagObject, *session);
        return session->addMatroskaSimpleTag(tag) ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "addMatroskaSimpleTag");
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeReplaceMatroskaSimpleTag(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint index, jobject tagObject
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return JNI_FALSE;
        if (index < 0) {
            throw NativeFailure(kInvalidArgument, "replaceMatroskaSimpleTag",
                    "The Matroska SimpleTag index must not be negative.");
        }
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const NativeMatroskaSimpleTagRecord tag =
                readMatroskaSimpleTag(environment, tagObject, *session);
        return session->replaceMatroskaSimpleTag(static_cast<unsigned int>(index), tag)
                ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "replaceMatroskaSimpleTag");
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveMatroskaSimpleTag(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint index
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return JNI_FALSE;
        if (index < 0) {
            throw NativeFailure(kInvalidArgument, "removeMatroskaSimpleTag",
                    "The Matroska SimpleTag index must not be negative.");
        }
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        return session->removeMatroskaSimpleTag(static_cast<unsigned int>(index))
                ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "removeMatroskaSimpleTag");
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveAllMatroskaSimpleTags(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return JNI_FALSE;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        return session->removeAllMatroskaSimpleTags() ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "removeAllMatroskaSimpleTags");
        return JNI_FALSE;
    }
}
