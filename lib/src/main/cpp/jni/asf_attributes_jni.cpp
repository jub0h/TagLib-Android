#include "native_bridge_internal.h"

#include <cstring>
#include <limits>
#include <string>
#include <vector>

using namespace taglib_android::internal;

namespace {

constexpr const char *kAsfAttributeClass =
        "io/github/jub0h/taglib/android/internal/NativeAsfAttribute";

bool pending(JNIEnv *environment) {
    return environment->ExceptionCheck();
}

bool addWithin(uint64_t amount, uint64_t maximum, uint64_t *total) {
    if (amount > maximum || *total > maximum - amount) return false;
    *total += amount;
    return true;
}

uint64_t attributeValueBytes(const NativeAsfAttributeRecord &record) {
    switch (record.valueKind) {
        case 0: return static_cast<uint64_t>(record.textValue.size());
        case 1:
        case 6: return static_cast<uint64_t>(record.data.size());
        case 2:
        case 3: return 4U;
        case 4: return 8U;
        case 5: return 2U;
        case 7: {
            uint64_t total = static_cast<uint64_t>(record.data.size());
            const uint64_t mime = static_cast<uint64_t>(record.mimeType.size());
            const uint64_t description = static_cast<uint64_t>(record.description.size());
            const uint64_t pictureType = static_cast<uint64_t>(record.pictureType.size());
            if (mime > std::numeric_limits<uint64_t>::max() - total) {
                return std::numeric_limits<uint64_t>::max();
            }
            total += mime;
            if (description > std::numeric_limits<uint64_t>::max() - total) {
                return std::numeric_limits<uint64_t>::max();
            }
            total += description;
            if (pictureType > std::numeric_limits<uint64_t>::max() - total) {
                return std::numeric_limits<uint64_t>::max();
            }
            return total + pictureType;
        }
        default: return std::numeric_limits<uint64_t>::max();
    }
}

jbyteArray newByteArray(
        JNIEnv *environment,
        const std::vector<uint8_t> &bytes,
        uint64_t maxSingleBytes,
        const char *limitName
) {
    return newJniByteArrayWithLimit(
            environment, bytes.data(), bytes.size(), maxSingleBytes, limitName);
}

std::vector<uint8_t> readByteArray(
        JNIEnv *environment,
        jbyteArray array,
        uint64_t maximumBytes,
        const char *operation
) {
    if (array == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "ASF attribute data must not be null.");
    }
    const jsize count = environment->GetArrayLength(array);
    if (count < 0 || static_cast<uint64_t>(count) > maximumBytes) {
        throw NativeFailure(kResourceLimit, operation,
                "ASF attribute data exceeds its configured byte limit.");
    }
    std::vector<uint8_t> result(static_cast<size_t>(count));
    if (count > 0) {
        environment->GetByteArrayRegion(array, 0, count,
                reinterpret_cast<jbyte *>(result.data()));
        if (pending(environment)) return {};
    }
    return result;
}

jobject newAsfAttribute(
        JNIEnv *environment,
        const NativeAsfAttributeRecord &record,
        uint64_t maxMetadataBytes,
        uint64_t maxArtworkBytes
) {
    jclass dtoClass = findClassCached(environment, kAsfAttributeClass);
    if (dtoClass == nullptr || pending(environment)) return nullptr;
    const jmethodID constructor = getMethodIdCached(environment,
            dtoClass, "<init>",
            "(Ljava/lang/String;IIILjava/lang/String;[BJZLjava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
    if (constructor == nullptr || pending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    jstring name = newUtf8StringOrThrow(environment, record.name);
    jstring textValue = newUtf8StringOrThrow(environment, record.textValue);
    const bool artworkPayload = record.valueKind == 7;
    jbyteArray data = newByteArray(environment, record.data,
            artworkPayload ? maxArtworkBytes : maxMetadataBytes,
            artworkPayload ? "maxArtworkBytes" : "maxMetadataBytes");
    jstring pictureType = newUtf8StringOrThrow(environment, record.pictureType);
    jstring mimeType = newUtf8StringOrThrow(environment, record.mimeType);
    jstring description = newUtf8StringOrThrow(environment, record.description);
    jobject result = nullptr;
    if (name != nullptr && textValue != nullptr && data != nullptr && pictureType != nullptr
            && mimeType != nullptr && description != nullptr && !pending(environment)) {
        jvalue arguments[11]{};
        arguments[0].l = name;
        arguments[1].i = static_cast<jint>(record.valueKind);
        arguments[2].i = static_cast<jint>(record.language);
        arguments[3].i = static_cast<jint>(record.stream);
        arguments[4].l = textValue;
        arguments[5].l = data;
        jlong numericBits = 0;
        static_assert(sizeof(numericBits) == sizeof(record.numericValue),
                "JNI long and ASF QWord must have matching widths.");
        std::memcpy(&numericBits, &record.numericValue, sizeof(numericBits));
        arguments[6].j = numericBits;
        arguments[7].z = record.booleanValue ? JNI_TRUE : JNI_FALSE;
        arguments[8].l = pictureType;
        arguments[9].l = mimeType;
        arguments[10].l = description;
        result = environment->NewObjectA(dtoClass, constructor, arguments);
    }
    if (name != nullptr) environment->DeleteLocalRef(name);
    if (textValue != nullptr) environment->DeleteLocalRef(textValue);
    if (data != nullptr) environment->DeleteLocalRef(data);
    if (pictureType != nullptr) environment->DeleteLocalRef(pictureType);
    if (mimeType != nullptr) environment->DeleteLocalRef(mimeType);
    if (description != nullptr) environment->DeleteLocalRef(description);
    environment->DeleteLocalRef(dtoClass);
    return pending(environment) ? nullptr : result;
}

NativeAsfAttributeRecord readAsfAttribute(
        JNIEnv *environment,
        jobject object,
        NativeSession &session,
        const char *operation
) {
    if (object == nullptr) {
        throw NativeFailure(kInvalidArgument, operation, "An ASF attribute must not be null.");
    }
    jclass dtoClass = environment->GetObjectClass(object);
    if (dtoClass == nullptr || pending(environment)) {
        throw NativeFailure(kNativeUnknown, operation, "Could not inspect the ASF attribute DTO.");
    }
    const jfieldID nameField = getFieldIdCached(environment, dtoClass, "name", "Ljava/lang/String;");
    const jfieldID kindField = getFieldIdCached(environment, dtoClass, "valueKind", "I");
    const jfieldID languageField = getFieldIdCached(environment, dtoClass, "language", "I");
    const jfieldID streamField = getFieldIdCached(environment, dtoClass, "stream", "I");
    const jfieldID textField = getFieldIdCached(environment, dtoClass, "textValue", "Ljava/lang/String;");
    const jfieldID dataField = getFieldIdCached(environment, dtoClass, "data", "[B");
    const jfieldID numericField = getFieldIdCached(environment, dtoClass, "numericValue", "J");
    const jfieldID booleanField = getFieldIdCached(environment, dtoClass, "booleanValue", "Z");
    const jfieldID pictureTypeField = getFieldIdCached(environment,
            dtoClass, "pictureType", "Ljava/lang/String;");
    const jfieldID mimeField = getFieldIdCached(environment, dtoClass, "mimeType", "Ljava/lang/String;");
    const jfieldID descriptionField = getFieldIdCached(environment,
            dtoClass, "description", "Ljava/lang/String;");
    if (nameField == nullptr || kindField == nullptr || languageField == nullptr
            || streamField == nullptr || textField == nullptr || dataField == nullptr
            || numericField == nullptr || booleanField == nullptr || pictureTypeField == nullptr
            || mimeField == nullptr || descriptionField == nullptr || pending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        throw NativeFailure(kNativeUnknown, operation, "The ASF attribute DTO layout is invalid.");
    }

    auto name = static_cast<jstring>(environment->GetObjectField(object, nameField));
    auto text = static_cast<jstring>(environment->GetObjectField(object, textField));
    auto data = static_cast<jbyteArray>(environment->GetObjectField(object, dataField));
    auto pictureType = static_cast<jstring>(environment->GetObjectField(object, pictureTypeField));
    auto mime = static_cast<jstring>(environment->GetObjectField(object, mimeField));
    auto description = static_cast<jstring>(environment->GetObjectField(object, descriptionField));
    if (name == nullptr || text == nullptr || data == nullptr || pictureType == nullptr
            || mime == nullptr || description == nullptr || pending(environment)) {
        if (name != nullptr) environment->DeleteLocalRef(name);
        if (text != nullptr) environment->DeleteLocalRef(text);
        if (data != nullptr) environment->DeleteLocalRef(data);
        if (pictureType != nullptr) environment->DeleteLocalRef(pictureType);
        if (mime != nullptr) environment->DeleteLocalRef(mime);
        if (description != nullptr) environment->DeleteLocalRef(description);
        environment->DeleteLocalRef(dtoClass);
        throw NativeFailure(kInvalidArgument, operation,
                "ASF attribute DTO fields must not be null.");
    }

    NativeAsfAttributeRecord result;
    result.name = readJavaString(environment, name, "An ASF attribute name", operation,
            session.maxTextFieldBytes());
    result.valueKind = environment->GetIntField(object, kindField);
    result.language = environment->GetIntField(object, languageField);
    result.stream = environment->GetIntField(object, streamField);
    result.textValue = readJavaString(environment, text, "An ASF text value", operation,
            session.maxTextFieldBytes());
    const uint64_t maximumDataBytes = result.valueKind == 7
            ? session.maxArtworkBytes() : session.maxMetadataBytes();
    result.data = readByteArray(environment, data, maximumDataBytes, operation);
    const jlong numericBits = environment->GetLongField(object, numericField);
    static_assert(sizeof(numericBits) == sizeof(result.numericValue),
            "JNI long and ASF QWord must have matching widths.");
    std::memcpy(&result.numericValue, &numericBits, sizeof(result.numericValue));
    result.booleanValue = environment->GetBooleanField(object, booleanField) == JNI_TRUE;
    result.pictureType = readJavaString(environment, pictureType, "An ASF picture type", operation,
            session.maxTextFieldBytes());
    result.mimeType = readJavaString(environment, mime, "An ASF picture MIME type", operation,
            session.maxArtworkMimeBytes());
    result.description = readJavaString(environment, description, "An ASF picture description",
            operation, session.maxArtworkDescriptionBytes());

    environment->DeleteLocalRef(name);
    environment->DeleteLocalRef(text);
    environment->DeleteLocalRef(data);
    environment->DeleteLocalRef(pictureType);
    environment->DeleteLocalRef(mime);
    environment->DeleteLocalRef(description);
    environment->DeleteLocalRef(dtoClass);
    if (pending(environment)) {
        throw NativeFailure(kNativeUnknown, operation,
                "Could not read ASF attribute data from Java.");
    }
    return result;
}

jobjectArray newAsfAttributeArray(
        JNIEnv *environment,
        const std::vector<NativeAsfAttributeRecord> &records,
        uint64_t maxMetadataBytes,
        uint64_t maxArtworkBytes
) {
    if (records.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw std::length_error("ASF attribute count exceeds the JNI array limit.");
    }
    jclass dtoClass = findClassCached(environment, kAsfAttributeClass);
    if (dtoClass == nullptr || pending(environment)) return nullptr;
    jobjectArray result = environment->NewObjectArray(
            static_cast<jsize>(records.size()), dtoClass, nullptr);
    if (result == nullptr || pending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    for (jsize index = 0; index < static_cast<jsize>(records.size()); ++index) {
        ScopedJniLocalFrame itemFrame(environment, 16);
        if (!itemFrame.isActive()) return nullptr;
        jobject record = newAsfAttribute(environment, records[static_cast<size_t>(index)],
                maxMetadataBytes, maxArtworkBytes);
        if (record == nullptr || pending(environment)) {
            environment->DeleteLocalRef(result);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        environment->SetObjectArrayElement(result, index, record);
        environment->DeleteLocalRef(record);
        if (pending(environment)) {
            environment->DeleteLocalRef(result);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
    }
    environment->DeleteLocalRef(dtoClass);
    return result;
}

std::vector<NativeAsfAttributeRecord> readAsfAttributeArray(
        JNIEnv *environment,
        jobjectArray array,
        const std::string &expectedName,
        NativeSession &session,
        const char *operation
) {
    if (array == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The ASF attribute collection must not be null.");
    }
    const jsize count = environment->GetArrayLength(array);
    if (count <= 0 || static_cast<uint64_t>(count) > session.maxTextFields()) {
        throw NativeFailure(kResourceLimit, operation,
                "The ASF attribute collection is empty or exceeds maxTextFields.");
    }
    std::vector<NativeAsfAttributeRecord> result;
    result.reserve(static_cast<size_t>(count));
    uint64_t totalMetadataBytes = 0U;
    uint64_t totalPictureBytes = 0U;
    uint64_t pictureCount = 0U;
    for (jsize index = 0; index < count && !pending(environment); ++index) {
        jobject object = environment->GetObjectArrayElement(array, index);
        if (object == nullptr) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The ASF attribute collection must not contain null values.");
        }
        NativeAsfAttributeRecord record = readAsfAttribute(
                environment, object, session, operation);
        environment->DeleteLocalRef(object);
        if (record.name != expectedName) {
            throw NativeFailure(kInvalidArgument, operation,
                    "Every ASF attribute in a collection must use the requested attribute name.");
        }
        if (!addWithin(static_cast<uint64_t>(record.name.size()),
                        session.maxMetadataBytes(), &totalMetadataBytes)
                || !addWithin(attributeValueBytes(record), session.maxMetadataBytes(),
                        &totalMetadataBytes)) {
            throw NativeFailure(kResourceLimit, operation,
                    "ASF attribute input exceeds maxMetadataBytes during JNI conversion.");
        }
        if (record.valueKind == 7) {
            ++pictureCount;
            if (pictureCount > session.maxArtworkCount()
                    || record.data.size() > session.maxArtworkBytes()
                    || !addWithin(static_cast<uint64_t>(record.data.size()),
                            session.maxTotalArtworkBytes(), &totalPictureBytes)) {
                throw NativeFailure(kResourceLimit, operation,
                        "ASF picture input exceeds the configured artwork budgets.");
            }
        }
        result.push_back(std::move(record));
    }
    if (pending(environment)) {
        throw NativeFailure(kNativeUnknown, operation,
                "Could not read the ASF attribute collection from Java.");
    }
    return result;
}

} // namespace

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetAsfAttributes(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        const uint64_t maxSingleJniBytes = combinedJniByteArrayBudget(
                session->maxMetadataBytes(), session->maxArtworkBytes());
        const uint64_t maxTotalJniBytes = combinedJniByteArrayBudget(
                session->maxMetadataBytes(), session->maxTotalArtworkBytes());
        ScopedJniByteArrayBudget byteBudget("asfAttributes",
                maxSingleJniBytes, maxTotalJniBytes);
        std::vector<NativeAsfAttributeRecord> records;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            records = session->asfAttributes();
        }
        return newAsfAttributeArray(environment, records,
                session->maxMetadataBytes(), session->maxArtworkBytes());
    } catch (...) {
        throwCurrentException(environment, "asfAttributes");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetAsfAttributesForName(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring nameObject
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        const uint64_t maxSingleJniBytes = combinedJniByteArrayBudget(
                session->maxMetadataBytes(), session->maxArtworkBytes());
        const uint64_t maxTotalJniBytes = combinedJniByteArrayBudget(
                session->maxMetadataBytes(), session->maxTotalArtworkBytes());
        ScopedJniByteArrayBudget byteBudget("asfAttributesByName",
                maxSingleJniBytes, maxTotalJniBytes);
        const std::string name = readJavaString(environment, nameObject, "An ASF attribute name",
                "asfAttributesByName", session->maxTextFieldBytes());
        if (pending(environment)) return nullptr;
        std::vector<NativeAsfAttributeRecord> records;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            records = session->asfAttributes(name);
        }
        return newAsfAttributeArray(environment, records,
                session->maxMetadataBytes(), session->maxArtworkBytes());
    } catch (...) {
        throwCurrentException(environment, "asfAttributesByName");
        return nullptr;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeHasAsfAttribute(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring nameObject
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return JNI_FALSE;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string name = readJavaString(environment, nameObject, "An ASF attribute name",
                "hasAsfAttribute", session->maxTextFieldBytes());
        if (pending(environment)) return JNI_FALSE;
        return session->hasAsfAttribute(name) ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "hasAsfAttribute");
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetAsfAttribute(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jobject attributeObject
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeAsfAttributeRecord record = readAsfAttribute(
                environment, attributeObject, *session, "setAsfAttribute");
        if (pending(environment)) return;
        session->setAsfAttribute(record.name, record);
    } catch (...) {
        throwCurrentException(environment, "setAsfAttribute");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetAsfAttributes(
        JNIEnv *environment, jclass bridgeClass, jlong handle,
        jstring nameObject, jobjectArray attributesObject
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string name = readJavaString(environment, nameObject, "An ASF attribute name",
                "setAsfAttributes", session->maxTextFieldBytes());
        if (pending(environment)) return;
        std::vector<NativeAsfAttributeRecord> attributes = readAsfAttributeArray(
                environment, attributesObject, name, *session, "setAsfAttributes");
        if (pending(environment)) return;
        session->setAsfAttributes(name, attributes);
    } catch (...) {
        throwCurrentException(environment, "setAsfAttributes");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeAddAsfAttribute(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jobject attributeObject
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeAsfAttributeRecord record = readAsfAttribute(
                environment, attributeObject, *session, "addAsfAttribute");
        if (pending(environment)) return;
        session->addAsfAttribute(record);
    } catch (...) {
        throwCurrentException(environment, "addAsfAttribute");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveAsfAttribute(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring nameObject
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string name = readJavaString(environment, nameObject, "An ASF attribute name",
                "removeAsfAttribute", session->maxTextFieldBytes());
        if (pending(environment)) return;
        session->removeAsfAttribute(name);
    } catch (...) {
        throwCurrentException(environment, "removeAsfAttribute");
    }
}
