#include "native_bridge_internal.h"

#include <limits>
#include <string>
#include <vector>

using namespace taglib_android::internal;

namespace {

constexpr const char *kApeItemClass =
        "io/github/jub0h/taglib/android/internal/NativeApeItem";
constexpr const char *kApeTagInfoClass =
        "io/github/jub0h/taglib/android/internal/NativeApeTagInfo";

bool pending(JNIEnv *environment) {
    return environment->ExceptionCheck();
}

jbyteArray newByteArray(JNIEnv *environment, const std::vector<uint8_t> &bytes) {
    if (bytes.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw std::length_error("APE item payload exceeds the JNI array limit.");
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
        throw NativeFailure(kInvalidArgument, "setApeItem", "APE item data must not be null.");
    }
    const jsize count = environment->GetArrayLength(array);
    if (count < 0 || static_cast<uint64_t>(count) > maximumBytes) {
        throw NativeFailure(kResourceLimit, "setApeItem",
                "APE item data exceeds maxMetadataBytes.", 0,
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
    for (jbyte value : raw) result.push_back(static_cast<uint8_t>(value));
    return result;
}

jobject newApeItem(JNIEnv *environment, const NativeApeItemRecord &record) {
    if (record.textValues.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw std::length_error("APE text-value count exceeds the JNI array limit.");
    }
    jclass dtoClass = findClassCached(environment, kApeItemClass);
    if (dtoClass == nullptr || pending(environment)) return nullptr;
    const jmethodID constructor = getMethodIdCached(environment,
            dtoClass, "<init>", "(Ljava/lang/String;I[Ljava/lang/String;[BZ)V");
    if (constructor == nullptr || pending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jstring key = newUtf8StringOrThrow(environment, record.key);
    jobjectArray values = newStringArray(environment, record.textValues);
    jbyteArray data = newByteArray(environment, record.binaryData);
    jobject result = nullptr;
    if (key != nullptr && values != nullptr && data != nullptr && !pending(environment)) {
        jvalue arguments[5]{};
        arguments[0].l = key;
        arguments[1].i = static_cast<jint>(record.typeCode);
        arguments[2].l = values;
        arguments[3].l = data;
        arguments[4].z = record.readOnly ? JNI_TRUE : JNI_FALSE;
        result = environment->NewObjectA(dtoClass, constructor, arguments);
    }
    if (key != nullptr) environment->DeleteLocalRef(key);
    if (values != nullptr) environment->DeleteLocalRef(values);
    if (data != nullptr) environment->DeleteLocalRef(data);
    environment->DeleteLocalRef(dtoClass);
    return pending(environment) ? nullptr : result;
}

jobject newApeTagInfo(JNIEnv *environment, const NativeApeTagInfoRecord &record) {
    jclass dtoClass = findClassCached(environment, kApeTagInfoClass);
    if (dtoClass == nullptr || pending(environment)) return nullptr;
    const jmethodID constructor = getMethodIdCached(environment,
            dtoClass, "<init>", "(ZIIIIIJJ)V");
    if (constructor == nullptr || pending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jvalue arguments[8]{};
    arguments[0].z = record.presentInSource ? JNI_TRUE : JNI_FALSE;
    arguments[1].i = record.footerVersion;
    arguments[2].i = record.headerPresent;
    arguments[3].i = record.footerPresent;
    arguments[4].i = record.declaredItemCount;
    arguments[5].i = record.parsedItemCount;
    arguments[6].j = record.tagSizeBytes;
    arguments[7].j = record.completeTagSizeBytes;
    jobject result = environment->NewObjectA(dtoClass, constructor, arguments);
    environment->DeleteLocalRef(dtoClass);
    return pending(environment) ? nullptr : result;
}

NativeApeItemRecord readApeItem(JNIEnv *environment, jobject object, NativeSession &session) {
    if (object == nullptr) {
        throw NativeFailure(kInvalidArgument, "setApeItem", "The APE item must not be null.");
    }
    jclass dtoClass = environment->GetObjectClass(object);
    if (dtoClass == nullptr || pending(environment)) {
        throw NativeFailure(kNativeUnknown, "setApeItem", "Could not inspect the APE item DTO.");
    }
    const jfieldID keyField = getFieldIdCached(environment, dtoClass, "key", "Ljava/lang/String;");
    const jfieldID typeField = getFieldIdCached(environment, dtoClass, "typeCode", "I");
    const jfieldID valuesField = getFieldIdCached(environment, dtoClass, "textValues", "[Ljava/lang/String;");
    const jfieldID dataField = getFieldIdCached(environment, dtoClass, "binaryData", "[B");
    const jfieldID readOnlyField = getFieldIdCached(environment, dtoClass, "readOnly", "Z");
    if (keyField == nullptr || typeField == nullptr || valuesField == nullptr
            || dataField == nullptr || readOnlyField == nullptr || pending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        throw NativeFailure(kNativeUnknown, "setApeItem", "The APE item DTO layout is invalid.");
    }

    auto keyObject = static_cast<jstring>(environment->GetObjectField(object, keyField));
    auto values = static_cast<jobjectArray>(environment->GetObjectField(object, valuesField));
    auto data = static_cast<jbyteArray>(environment->GetObjectField(object, dataField));
    NativeApeItemRecord result;
    result.typeCode = environment->GetIntField(object, typeField);
    result.readOnly = environment->GetBooleanField(object, readOnlyField) == JNI_TRUE;
    if (keyObject == nullptr || values == nullptr || data == nullptr || pending(environment)) {
        if (keyObject != nullptr) environment->DeleteLocalRef(keyObject);
        if (values != nullptr) environment->DeleteLocalRef(values);
        if (data != nullptr) environment->DeleteLocalRef(data);
        environment->DeleteLocalRef(dtoClass);
        throw NativeFailure(kInvalidArgument, "setApeItem", "APE item fields must not be null.");
    }
    result.key = readJavaString(environment, keyObject, "An APE item key", "setApeItem",
            session.maxTextFieldBytes());
    const jsize valueCount = environment->GetArrayLength(values);
    if (valueCount < 0 || static_cast<uint64_t>(valueCount) > session.maxTextFields()) {
        environment->DeleteLocalRef(keyObject);
        environment->DeleteLocalRef(values);
        environment->DeleteLocalRef(data);
        environment->DeleteLocalRef(dtoClass);
        throw NativeFailure(kResourceLimit, "setApeItem", "APE text values exceed maxTextFields.");
    }
    result.textValues.reserve(static_cast<size_t>(valueCount));
    uint64_t totalBytes = static_cast<uint64_t>(result.key.size());
    if (totalBytes > session.maxMetadataBytes()) {
        environment->DeleteLocalRef(keyObject);
        environment->DeleteLocalRef(values);
        environment->DeleteLocalRef(data);
        environment->DeleteLocalRef(dtoClass);
        throw NativeFailure(kResourceLimit, "setApeItem",
                "The APE item key exceeds maxMetadataBytes.");
    }
    const uint64_t separators = valueCount > 1
            ? static_cast<uint64_t>(valueCount - 1) : 0U;
    if (separators > session.maxMetadataBytes() - totalBytes) {
        environment->DeleteLocalRef(keyObject);
        environment->DeleteLocalRef(values);
        environment->DeleteLocalRef(data);
        environment->DeleteLocalRef(dtoClass);
        throw NativeFailure(kResourceLimit, "setApeItem",
                "APE text separators exceed maxMetadataBytes.");
    }
    totalBytes += separators;
    for (jsize index = 0; index < valueCount && !pending(environment); ++index) {
        auto value = static_cast<jstring>(environment->GetObjectArrayElement(values, index));
        if (value == nullptr) {
            throw NativeFailure(kInvalidArgument, "setApeItem", "APE text values must not be null.");
        }
        std::string text = readJavaString(environment, value, "An APE text value", "setApeItem",
                session.maxTextFieldBytes());
        environment->DeleteLocalRef(value);
        if (text.size() > session.maxMetadataBytes() - totalBytes) {
            throw NativeFailure(kResourceLimit, "setApeItem", "APE item data exceeds maxMetadataBytes.");
        }
        totalBytes += static_cast<uint64_t>(text.size());
        result.textValues.push_back(std::move(text));
    }
    result.binaryData = readByteArray(environment, data, session.maxMetadataBytes() - totalBytes);
    environment->DeleteLocalRef(keyObject);
    environment->DeleteLocalRef(values);
    environment->DeleteLocalRef(data);
    environment->DeleteLocalRef(dtoClass);
    if (pending(environment)) {
        throw NativeFailure(kNativeUnknown, "setApeItem", "Could not read APE item data from Java.");
    }
    return result;
}

} // namespace

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetApeItems(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::vector<NativeApeItemRecord> items;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            items = session->apeItems();
        }
        jclass dtoClass = findClassCached(environment, kApeItemClass);
        if (dtoClass == nullptr || pending(environment)) return nullptr;
        if (items.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
            environment->DeleteLocalRef(dtoClass);
            throw std::length_error("APE item count exceeds the JNI array limit.");
        }
        jobjectArray result = environment->NewObjectArray(static_cast<jsize>(items.size()), dtoClass, nullptr);
        if (result == nullptr || pending(environment)) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        for (jsize index = 0; index < static_cast<jsize>(items.size()); ++index) {
            ScopedJniLocalFrame itemFrame(environment, 16);
            if (!itemFrame.isActive()) return nullptr;
            jobject item = newApeItem(environment, items[static_cast<size_t>(index)]);
            if (item == nullptr || pending(environment)) {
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
        throwCurrentException(environment, "apeItems");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetApeItem(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring keyObject
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string key = readJavaString(environment, keyObject, "An APE item key",
                "apeItem", session->maxTextFieldBytes());
        if (pending(environment)) return nullptr;
        NativeApeItemRecord record;
        if (!session->apeItem(key, &record)) return nullptr;
        return newApeItem(environment, record);
    } catch (...) {
        throwCurrentException(environment, "apeItem");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetApeTagInfo(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeApeTagInfoRecord record;
        if (!session->apeTagInfo(&record)) return nullptr;
        return newApeTagInfo(environment, record);
    } catch (...) {
        throwCurrentException(environment, "apeTagInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetApeItem(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jobject itemObject
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeApeItemRecord record = readApeItem(environment, itemObject, *session);
        if (pending(environment)) return;
        session->setApeItem(record);
    } catch (...) {
        throwCurrentException(environment, "setApeItem");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveApeItem(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring keyObject
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string key = readJavaString(environment, keyObject, "An APE item key",
                "removeApeItem", session->maxTextFieldBytes());
        if (pending(environment)) return;
        session->removeApeItem(key);
    } catch (...) {
        throwCurrentException(environment, "removeApeItem");
    }
}
