#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMatroskaAudioProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeMatroskaAudioPropertiesRecord record;
        if (!session->matroskaAudioProperties(&record)) return nullptr;

        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeMatroskaAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        const jmethodID constructor = getMethodIdCached(environment,
                dtoClass, "<init>",
                "(Ljava/lang/String;ILjava/lang/String;Ljava/lang/String;I)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }

        jstring docType = newUtf8StringOrThrow(environment, record.docType);
        if (environment->ExceptionCheck() || docType == nullptr) {
            if (docType != nullptr) environment->DeleteLocalRef(docType);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jstring codecName = newUtf8StringOrThrow(environment, record.codecName);
        if (environment->ExceptionCheck() || codecName == nullptr) {
            environment->DeleteLocalRef(docType);
            if (codecName != nullptr) environment->DeleteLocalRef(codecName);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jstring segmentTitle = newUtf8StringOrThrow(environment, record.segmentTitle);
        if (environment->ExceptionCheck() || segmentTitle == nullptr) {
            environment->DeleteLocalRef(docType);
            environment->DeleteLocalRef(codecName);
            if (segmentTitle != nullptr) environment->DeleteLocalRef(segmentTitle);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject result = environment->NewObject(
                dtoClass, constructor, docType, record.docTypeVersion,
                codecName, segmentTitle, record.bitsPerSample);
        if (docType != nullptr) environment->DeleteLocalRef(docType);
        if (codecName != nullptr) environment->DeleteLocalRef(codecName);
        if (segmentTitle != nullptr) environment->DeleteLocalRef(segmentTitle);
        environment->DeleteLocalRef(dtoClass);
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "matroskaAudioProperties");
        return nullptr;
    }
}
