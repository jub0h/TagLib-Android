#include "native_bridge_internal.h"

#include <limits>
#include <memory>
#include <mutex>
#include <vector>

using namespace taglib_android::internal;

namespace {

const char *kWavInfoFieldClass =
        "io/github/jub0h/taglib/android/internal/NativeWavInfoField";

jobject newWavInfoField(
        JNIEnv *environment,
        const NativeWavInfoFieldRecord &record
) {
    jclass dtoClass = findClassCached(environment, kWavInfoFieldClass);
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
    const jmethodID constructor = getMethodIdCached(environment,
            dtoClass, "<init>", "(Ljava/lang/String;Ljava/lang/String;)V");
    if (constructor == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jstring id = newUtf8StringOrThrow(environment, record.id);
    jstring value = newUtf8StringOrThrow(environment, record.value);
    jobject result = nullptr;
    if (id != nullptr && value != nullptr && !environment->ExceptionCheck()) {
        result = environment->NewObject(dtoClass, constructor, id, value);
    }
    if (id != nullptr) environment->DeleteLocalRef(id);
    if (value != nullptr) environment->DeleteLocalRef(value);
    environment->DeleteLocalRef(dtoClass);
    return environment->ExceptionCheck() ? nullptr : result;
}

jobjectArray newWavInfoFieldArray(
        JNIEnv *environment,
        const std::vector<NativeWavInfoFieldRecord> &records
) {
    if (records.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw std::length_error("WAV INFO field count exceeds the JNI array limit.");
    }
    jclass dtoClass = findClassCached(environment, kWavInfoFieldClass);
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
    jobjectArray result = environment->NewObjectArray(
            static_cast<jsize>(records.size()), dtoClass, nullptr);
    if (result == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    for (jsize index = 0; index < static_cast<jsize>(records.size()); ++index) {
        ScopedJniLocalFrame itemFrame(environment, 12);
        if (!itemFrame.isActive()) return nullptr;
        jobject record = newWavInfoField(environment, records[static_cast<size_t>(index)]);
        if (record == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(result);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        environment->SetObjectArrayElement(result, index, record);
        environment->DeleteLocalRef(record);
        if (environment->ExceptionCheck()) {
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
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetWavInfoFields(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::vector<NativeWavInfoFieldRecord> records;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            records = session->wavInfoFields();
        }
        return newWavInfoFieldArray(environment, records);
    } catch (...) {
        throwCurrentException(environment, "wavInfoFields");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetWavInfoField(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring idObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string id = readJavaString(
                environment, idObject, "A WAV INFO field ID", "wavInfoField", 4U);
        if (environment->ExceptionCheck()) return nullptr;
        NativeWavInfoFieldRecord record;
        if (!session->wavInfoField(id, &record)) return nullptr;
        return newWavInfoField(environment, record);
    } catch (...) {
        throwCurrentException(environment, "wavInfoField");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetWavInfoField(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle,
        jstring idObject,
        jstring valueObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string id = readJavaString(
                environment, idObject, "A WAV INFO field ID", "setWavInfoField", 4U);
        const std::string value = readJavaString(
                environment, valueObject, "A WAV INFO field value", "setWavInfoField",
                session->maxTextFieldBytes());
        if (environment->ExceptionCheck()) return;
        session->setWavInfoField(id, value);
    } catch (...) {
        throwCurrentException(environment, "setWavInfoField");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveWavInfoField(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle,
        jstring idObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string id = readJavaString(
                environment, idObject, "A WAV INFO field ID", "removeWavInfoField", 4U);
        if (environment->ExceptionCheck()) return;
        session->removeWavInfoField(id);
    } catch (...) {
        throwCurrentException(environment, "removeWavInfoField");
    }
}
