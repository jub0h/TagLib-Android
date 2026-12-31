#include "native_bridge_internal.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

using namespace taglib_android::internal;

namespace {

constexpr const char *kMp4ItemClass =
        "io/github/jub0h/taglib/android/internal/NativeMp4Item";
constexpr const char *kMp4CoverArtClass =
        "io/github/jub0h/taglib/android/internal/NativeMp4CoverArt";

bool checkPending(JNIEnv *environment) {
    return environment->ExceptionCheck();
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

jobject newCoverArt(
        JNIEnv *environment,
        const NativeMp4CoverArtRecord &record,
        uint64_t maxArtworkBytes
) {
    jclass dtoClass = findClassCached(environment, kMp4CoverArtClass);
    if (dtoClass == nullptr || checkPending(environment)) return nullptr;
    jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>", "(I[B)V");
    if (constructor == nullptr || checkPending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jbyteArray data = newByteArray(
            environment, record.data, maxArtworkBytes, "maxArtworkBytes");
    if (data == nullptr || checkPending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jobject result = environment->NewObject(dtoClass, constructor,
            static_cast<jint>(record.format), data);
    environment->DeleteLocalRef(data);
    environment->DeleteLocalRef(dtoClass);
    return checkPending(environment) ? nullptr : result;
}

jobject newMp4Item(
        JNIEnv *environment,
        const NativeMp4ItemRecord &record,
        uint64_t maxMetadataBytes,
        uint64_t maxArtworkBytes
) {
    if (record.numericValues.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())
            || record.stringValues.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())
            || record.binaryValues.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())
            || record.coverArts.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw std::length_error("MP4 item arrays exceed the JNI array limit.");
    }

    jclass dtoClass = findClassCached(environment, kMp4ItemClass);
    if (dtoClass == nullptr || checkPending(environment)) return nullptr;
    jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>",
            "(Ljava/lang/String;IILjava/lang/String;Z[J[Ljava/lang/String;[[B"
            "[Lio/github/jub0h/taglib/android/internal/NativeMp4CoverArt;)V");
    if (constructor == nullptr || checkPending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    jstring key = newUtf8StringOrThrow(environment, record.key);
    jstring handler = newUtf8StringOrThrow(environment, record.handler);
    if (key == nullptr || handler == nullptr || checkPending(environment)) {
        if (key != nullptr) environment->DeleteLocalRef(key);
        if (handler != nullptr) environment->DeleteLocalRef(handler);
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    jlongArray numericValues = environment->NewLongArray(
            static_cast<jsize>(record.numericValues.size()));
    if (numericValues != nullptr && !record.numericValues.empty()) {
        std::vector<jlong> values(record.numericValues.begin(), record.numericValues.end());
        environment->SetLongArrayRegion(numericValues, 0,
                static_cast<jsize>(values.size()), values.data());
    }
    jobjectArray stringValues = newStringArray(environment, record.stringValues);

    jclass byteArrayClass = findClassCached(environment, "[B");
    jobjectArray binaryValues = nullptr;
    if (byteArrayClass != nullptr && !checkPending(environment)) {
        binaryValues = environment->NewObjectArray(
                static_cast<jsize>(record.binaryValues.size()), byteArrayClass, nullptr);
        if (binaryValues != nullptr && !checkPending(environment)) {
            for (jsize index = 0; index < static_cast<jsize>(record.binaryValues.size()); ++index) {
                ScopedJniLocalFrame itemFrame(environment, 4);
                if (!itemFrame.isActive()) break;
                jbyteArray bytes = newByteArray(environment,
                        record.binaryValues[static_cast<size_t>(index)],
                        maxMetadataBytes, "maxMetadataBytes");
                if (bytes == nullptr || checkPending(environment)) break;
                environment->SetObjectArrayElement(binaryValues, index, bytes);
                environment->DeleteLocalRef(bytes);
                if (checkPending(environment)) break;
            }
        }
    }

    jclass coverClass = findClassCached(environment, kMp4CoverArtClass);
    jobjectArray coverArts = nullptr;
    if (coverClass != nullptr && !checkPending(environment)) {
        coverArts = environment->NewObjectArray(
                static_cast<jsize>(record.coverArts.size()), coverClass, nullptr);
        if (coverArts != nullptr && !checkPending(environment)) {
            for (jsize index = 0; index < static_cast<jsize>(record.coverArts.size()); ++index) {
                ScopedJniLocalFrame itemFrame(environment, 12);
                if (!itemFrame.isActive()) break;
                jobject cover = newCoverArt(environment,
                        record.coverArts[static_cast<size_t>(index)], maxArtworkBytes);
                if (cover == nullptr || checkPending(environment)) break;
                environment->SetObjectArrayElement(coverArts, index, cover);
                environment->DeleteLocalRef(cover);
                if (checkPending(environment)) break;
            }
        }
    }

    const bool failed = numericValues == nullptr || stringValues == nullptr
            || byteArrayClass == nullptr || binaryValues == nullptr
            || coverClass == nullptr || coverArts == nullptr || checkPending(environment);
    jobject result = nullptr;
    if (!failed) {
        jvalue arguments[9]{};
        arguments[0].l = key;
        arguments[1].i = static_cast<jint>(record.typeCode);
        arguments[2].i = static_cast<jint>(record.atomDataType);
        arguments[3].l = handler;
        arguments[4].z = record.booleanValue ? JNI_TRUE : JNI_FALSE;
        arguments[5].l = numericValues;
        arguments[6].l = stringValues;
        arguments[7].l = binaryValues;
        arguments[8].l = coverArts;
        result = environment->NewObjectA(dtoClass, constructor, arguments);
    }

    environment->DeleteLocalRef(key);
    environment->DeleteLocalRef(handler);
    if (numericValues != nullptr) environment->DeleteLocalRef(numericValues);
    if (stringValues != nullptr) environment->DeleteLocalRef(stringValues);
    if (byteArrayClass != nullptr) environment->DeleteLocalRef(byteArrayClass);
    if (binaryValues != nullptr) environment->DeleteLocalRef(binaryValues);
    if (coverClass != nullptr) environment->DeleteLocalRef(coverClass);
    if (coverArts != nullptr) environment->DeleteLocalRef(coverArts);
    environment->DeleteLocalRef(dtoClass);
    return checkPending(environment) ? nullptr : result;
}

std::vector<uint8_t> readByteArray(
        JNIEnv *environment,
        jbyteArray array,
        uint64_t maximumBytes,
        const char *fieldName
) {
    if (array == nullptr) {
        throw NativeFailure(kInvalidArgument, "setMp4Item",
                std::string(fieldName) + " must not contain null arrays.");
    }
    const jsize count = environment->GetArrayLength(array);
    if (count < 0 || static_cast<uint64_t>(count) > maximumBytes) {
        throw NativeFailure(kResourceLimit, "setMp4Item",
                std::string(fieldName) + " exceeds maxMetadataBytes.", 0,
                "maxMetadataBytes", static_cast<jlong>(count),
                static_cast<jlong>(maximumBytes));
    }
    std::vector<jbyte> temporary(static_cast<size_t>(count));
    if (count > 0) {
        environment->GetByteArrayRegion(array, 0, count, temporary.data());
        if (checkPending(environment)) return {};
    }
    std::vector<uint8_t> result;
    result.reserve(temporary.size());
    for (jbyte value : temporary) result.push_back(static_cast<uint8_t>(value));
    return result;
}

NativeMp4ItemRecord readMp4Item(JNIEnv *environment, jobject object, NativeSession &session) {
    if (object == nullptr) {
        throw NativeFailure(kInvalidArgument, "setMp4Item", "The MP4 item must not be null.");
    }
    jclass dtoClass = environment->GetObjectClass(object);
    if (dtoClass == nullptr || checkPending(environment)) {
        throw NativeFailure(kNativeUnknown, "setMp4Item", "Could not inspect the MP4 item DTO.");
    }
    const jfieldID keyField = getFieldIdCached(environment, dtoClass, "key", "Ljava/lang/String;");
    const jfieldID typeField = getFieldIdCached(environment, dtoClass, "typeCode", "I");
    const jfieldID dataTypeField = getFieldIdCached(environment, dtoClass, "atomDataType", "I");
    const jfieldID handlerField = getFieldIdCached(environment, dtoClass, "handler", "Ljava/lang/String;");
    const jfieldID booleanField = getFieldIdCached(environment, dtoClass, "booleanValue", "Z");
    const jfieldID numericField = getFieldIdCached(environment, dtoClass, "numericValues", "[J");
    const jfieldID stringsField = getFieldIdCached(environment, dtoClass, "stringValues", "[Ljava/lang/String;");
    const jfieldID binaryField = getFieldIdCached(environment, dtoClass, "binaryValues", "[[B");
    const jfieldID coversField = getFieldIdCached(environment, dtoClass, "coverArts",
            "[Lio/github/jub0h/taglib/android/internal/NativeMp4CoverArt;");
    if (keyField == nullptr || typeField == nullptr || dataTypeField == nullptr
            || handlerField == nullptr || booleanField == nullptr || numericField == nullptr
            || stringsField == nullptr || binaryField == nullptr || coversField == nullptr
            || checkPending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        throw NativeFailure(kNativeUnknown, "setMp4Item", "The MP4 item DTO layout is invalid.");
    }

    NativeMp4ItemRecord result;
    auto key = static_cast<jstring>(environment->GetObjectField(object, keyField));
    auto handler = static_cast<jstring>(environment->GetObjectField(object, handlerField));
    result.typeCode = environment->GetIntField(object, typeField);
    result.atomDataType = environment->GetIntField(object, dataTypeField);
    result.booleanValue = environment->GetBooleanField(object, booleanField) == JNI_TRUE;
    if (key != nullptr) {
        result.key = readJavaString(environment, key, "An MP4 item key", "setMp4Item",
                session.maxTextFieldBytes());
    }
    if (handler != nullptr) {
        result.handler = readJavaString(environment, handler, "An MP4 item handler", "setMp4Item",
                session.maxTextFieldBytes());
    }

    auto numeric = static_cast<jlongArray>(environment->GetObjectField(object, numericField));
    auto strings = static_cast<jobjectArray>(environment->GetObjectField(object, stringsField));
    auto binaries = static_cast<jobjectArray>(environment->GetObjectField(object, binaryField));
    auto covers = static_cast<jobjectArray>(environment->GetObjectField(object, coversField));
    if (checkPending(environment) || key == nullptr || handler == nullptr || numeric == nullptr
            || strings == nullptr || binaries == nullptr || covers == nullptr) {
        if (key != nullptr) environment->DeleteLocalRef(key);
        if (handler != nullptr) environment->DeleteLocalRef(handler);
        if (numeric != nullptr) environment->DeleteLocalRef(numeric);
        if (strings != nullptr) environment->DeleteLocalRef(strings);
        if (binaries != nullptr) environment->DeleteLocalRef(binaries);
        if (covers != nullptr) environment->DeleteLocalRef(covers);
        environment->DeleteLocalRef(dtoClass);
        throw NativeFailure(kInvalidArgument, "setMp4Item", "The MP4 item DTO contains null fields.");
    }

    const jsize numericCount = environment->GetArrayLength(numeric);
    const jsize stringCount = environment->GetArrayLength(strings);
    const jsize binaryCount = environment->GetArrayLength(binaries);
    const jsize coverCount = environment->GetArrayLength(covers);
    if (numericCount < 0 || stringCount < 0 || binaryCount < 0 || coverCount < 0
            || static_cast<uint64_t>(stringCount) > session.maxTextFields()
            || static_cast<uint64_t>(binaryCount) > session.maxTextFields()
            || static_cast<uint64_t>(coverCount) > session.maxTextFields()
            || numericCount > 2
            || static_cast<uint64_t>(stringCount) + static_cast<uint64_t>(binaryCount)
                    + static_cast<uint64_t>(coverCount) > session.maxTextFields()
            || static_cast<uint64_t>(coverCount) > session.maxArtworkCount()) {
        environment->DeleteLocalRef(key);
        environment->DeleteLocalRef(handler);
        environment->DeleteLocalRef(numeric);
        environment->DeleteLocalRef(strings);
        environment->DeleteLocalRef(binaries);
        environment->DeleteLocalRef(covers);
        environment->DeleteLocalRef(dtoClass);
        throw NativeFailure(kResourceLimit, "setMp4Item", "MP4 item arrays exceed maxTextFields.");
    }

    std::vector<jlong> numericValues(static_cast<size_t>(numericCount));
    if (numericCount > 0) {
        environment->GetLongArrayRegion(numeric, 0, numericCount, numericValues.data());
        if (checkPending(environment)) {
            throw NativeFailure(kNativeUnknown, "setMp4Item", "Could not read MP4 numeric values.");
        }
        for (jlong value : numericValues) result.numericValues.push_back(static_cast<int64_t>(value));
    }
    uint64_t totalBytes = static_cast<uint64_t>(result.key.size());
    if (totalBytes > session.maxMetadataBytes()) {
        throw NativeFailure(kResourceLimit, "setMp4Item", "MP4 item data exceeds maxMetadataBytes.");
    }
    for (jsize index = 0; index < stringCount && !checkPending(environment); ++index) {
        auto value = static_cast<jstring>(environment->GetObjectArrayElement(strings, index));
        if (value == nullptr) {
            throw NativeFailure(kInvalidArgument, "setMp4Item", "MP4 string values must not be null.");
        }
        std::string text = readJavaString(environment, value, "An MP4 item text value",
                "setMp4Item", session.maxTextFieldBytes());
        environment->DeleteLocalRef(value);
        const uint64_t textBytes = static_cast<uint64_t>(text.size());
        if (textBytes > session.maxMetadataBytes() - totalBytes) {
            throw NativeFailure(kResourceLimit, "setMp4Item", "MP4 item data exceeds maxMetadataBytes.");
        }
        totalBytes += textBytes;
        result.stringValues.push_back(std::move(text));
    }
    for (jsize index = 0; index < binaryCount && !checkPending(environment); ++index) {
        auto value = static_cast<jbyteArray>(environment->GetObjectArrayElement(binaries, index));
        std::vector<uint8_t> bytes = readByteArray(environment, value,
                session.maxMetadataBytes() - totalBytes, "MP4 binary values");
        if (value != nullptr) environment->DeleteLocalRef(value);
        totalBytes += static_cast<uint64_t>(bytes.size());
        result.binaryValues.push_back(std::move(bytes));
    }

    jclass coverClass = findClassCached(environment, kMp4CoverArtClass);
    if (coverClass == nullptr || checkPending(environment)) {
        throw NativeFailure(kNativeUnknown, "setMp4Item", "Could not inspect MP4 cover-art DTOs.");
    }
    const jfieldID coverFormatField = getFieldIdCached(environment, coverClass, "format", "I");
    const jfieldID coverDataField = getFieldIdCached(environment, coverClass, "data", "[B");
    if (coverFormatField == nullptr || coverDataField == nullptr || checkPending(environment)) {
        environment->DeleteLocalRef(coverClass);
        throw NativeFailure(kNativeUnknown, "setMp4Item", "The MP4 cover-art DTO layout is invalid.");
    }
    uint64_t totalCoverBytes = 0U;
    for (jsize index = 0; index < coverCount && !checkPending(environment); ++index) {
        jobject value = environment->GetObjectArrayElement(covers, index);
        if (value == nullptr) {
            throw NativeFailure(kInvalidArgument, "setMp4Item", "MP4 cover-art values must not be null.");
        }
        NativeMp4CoverArtRecord cover;
        cover.format = environment->GetIntField(value, coverFormatField);
        auto data = static_cast<jbyteArray>(environment->GetObjectField(value, coverDataField));
        const uint64_t remainingArtwork = totalCoverBytes <= session.maxTotalArtworkBytes()
                ? session.maxTotalArtworkBytes() - totalCoverBytes : 0U;
        const uint64_t maximumCoverBytes = std::min(
                session.maxArtworkBytes(),
                std::min(remainingArtwork, session.maxMetadataBytes() - totalBytes));
        cover.data = readByteArray(environment, data, maximumCoverBytes, "MP4 cover-art data");
        if (data != nullptr) environment->DeleteLocalRef(data);
        environment->DeleteLocalRef(value);
        const uint64_t coverBytes = static_cast<uint64_t>(cover.data.size());
        if (coverBytes == 0U) {
            throw NativeFailure(kInvalidArgument, "setMp4Item", "MP4 cover-art payloads must not be empty.");
        }
        if (coverBytes > session.maxMetadataBytes() - totalBytes) {
            throw NativeFailure(kResourceLimit, "setMp4Item", "MP4 item data exceeds maxMetadataBytes.");
        }
        totalBytes += coverBytes;
        totalCoverBytes += coverBytes;
        result.coverArts.push_back(std::move(cover));
    }
    environment->DeleteLocalRef(coverClass);
    environment->DeleteLocalRef(key);
    environment->DeleteLocalRef(handler);
    environment->DeleteLocalRef(numeric);
    environment->DeleteLocalRef(strings);
    environment->DeleteLocalRef(binaries);
    environment->DeleteLocalRef(covers);
    environment->DeleteLocalRef(dtoClass);
    if (checkPending(environment)) {
        throw NativeFailure(kNativeUnknown, "setMp4Item", "Could not read MP4 item data from Java.");
    }
    return result;
}

} // namespace

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMp4Items(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        const uint64_t maxSingleJniBytes = combinedJniByteArrayBudget(
                session->maxMetadataBytes(), session->maxArtworkBytes());
        const uint64_t maxTotalJniBytes = combinedJniByteArrayBudget(
                session->maxMetadataBytes(), session->maxTotalArtworkBytes());
        ScopedJniByteArrayBudget byteBudget("mp4Items",
                maxSingleJniBytes, maxTotalJniBytes);
        std::vector<NativeMp4ItemRecord> items;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            items = session->mp4Items();
        }
        jclass dtoClass = findClassCached(environment, kMp4ItemClass);
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jobjectArray result = environment->NewObjectArray(
                static_cast<jsize>(items.size()), dtoClass, nullptr);
        if (result == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        for (jsize index = 0; index < static_cast<jsize>(items.size()); ++index) {
            ScopedJniLocalFrame itemFrame(environment, 16);
            if (!itemFrame.isActive()) return nullptr;
            jobject item = newMp4Item(environment, items[static_cast<size_t>(index)],
                    session->maxMetadataBytes(), session->maxArtworkBytes());
            if (item == nullptr || environment->ExceptionCheck()) {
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
    } catch (...) {
        throwCurrentException(environment, "mp4Items");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMp4Item(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring keyObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        const uint64_t maxSingleJniBytes = combinedJniByteArrayBudget(
                session->maxMetadataBytes(), session->maxArtworkBytes());
        const uint64_t maxTotalJniBytes = combinedJniByteArrayBudget(
                session->maxMetadataBytes(), session->maxTotalArtworkBytes());
        ScopedJniByteArrayBudget byteBudget("mp4Item",
                maxSingleJniBytes, maxTotalJniBytes);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string key = readJavaString(environment, keyObject,
                "An MP4 item key", "mp4Item", session->maxTextFieldBytes());
        if (environment->ExceptionCheck()) return nullptr;
        NativeMp4ItemRecord record;
        if (!session->mp4Item(key, &record)) return nullptr;
        return newMp4Item(environment, record,
                session->maxMetadataBytes(), session->maxArtworkBytes());
    } catch (...) {
        throwCurrentException(environment, "mp4Item");
        return nullptr;
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMp4ItemHandler(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring keyObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string key = readJavaString(environment, keyObject,
                "An MP4 item key", "mp4ItemHandler", session->maxTextFieldBytes());
        if (environment->ExceptionCheck()) return nullptr;
        return newUtf8StringOrThrow(environment, session->mp4ItemHandler(key));
    } catch (...) {
        throwCurrentException(environment, "mp4ItemHandler");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetMp4Item(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jobject itemObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeMp4ItemRecord record = readMp4Item(environment, itemObject, *session);
        if (environment->ExceptionCheck()) return;
        session->setMp4Item(record);
    } catch (...) {
        throwCurrentException(environment, "setMp4Item");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveMp4Item(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring keyObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string key = readJavaString(environment, keyObject,
                "An MP4 item key", "removeMp4Item", session->maxTextFieldBytes());
        if (environment->ExceptionCheck()) return;
        session->removeMp4Item(key);
    } catch (...) {
        throwCurrentException(environment, "removeMp4Item");
    }
}
