#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetTagSnapshot(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        jobject result = newTagSnapshot(environment, session->tagSnapshot());
        return result;
    } catch (...) {
        throwCurrentException(environment, "readTag");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetTagFamilySnapshots(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        return newTagFamilySnapshotArray(environment, session->tagFamilySnapshots());
    } catch (...) {
        throwCurrentException(environment, "tagSnapshots");
        return nullptr;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeHasTag(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return JNI_FALSE;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "hasTag", session->maxTextFieldBytes());
        return session->hasTag(type) ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "hasTag");
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeCreateTag(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "createTag", session->maxTextFieldBytes());
        session->createTag(type);
    } catch (...) {
        throwCurrentException(environment, "createTag");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeStripTag(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "stripTag", session->maxTextFieldBytes());
        session->stripTag(type);
    } catch (...) {
        throwCurrentException(environment, "stripTag");
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetTagProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "tagProperties", session->maxTextFieldBytes());
        NativeTagFamilyRecord record = session->tagFamilySnapshot(type, "tagProperties");
        return newTagSnapshot(environment, std::move(record.metadata));
    } catch (...) {
        throwCurrentException(environment, "tagProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetTagComplexPropertyKeys(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "tagComplexPropertyKeys", session->maxTextFieldBytes());
        const TagLib::StringList keys = session->tagComplexPropertyKeys(type);
        ComplexTransportBudget budget;
        budget.addItems(static_cast<uint64_t>(keys.size()), 1U,
                "tagComplexPropertyKeys", *session);
        std::vector<std::string> result;
        result.reserve(static_cast<size_t>(keys.size()));
        for (const TagLib::String &key : keys) {
            const std::string utf8 = key.to8Bit(true);
            budget.addText(utf8, "A tag-family complex-property key",
                    "tagComplexPropertyKeys", *session);
            result.push_back(utf8);
        }
        return newStringArray(environment, result);
    } catch (...) { throwCurrentException(environment, "tagComplexPropertyKeys"); return nullptr; }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetTagComplexProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject,
        jstring keyObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "tagComplexProperties", session->maxTextFieldBytes());
        const std::string key = readJavaString(environment, keyObject,
                "A complex-property key", "tagComplexProperties", session->maxTextFieldBytes());
        const TagLib::List<TagLib::VariantMap> values =
                session->tagComplexProperties(type, TagLib::String(key, TagLib::String::UTF8));
        validateComplexPropertiesSnapshot(values, *session, "tagComplexProperties");
        return newNativeComplexProperties(environment, values);
    } catch (...) { throwCurrentException(environment, "tagComplexProperties"); return nullptr; }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetTagComplexProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject,
        jstring keyObject, jobjectArray valuesObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return JNI_FALSE;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "setTagComplexProperties", session->maxTextFieldBytes());
        const std::string key = readJavaString(environment, keyObject,
                "A complex-property key", "setTagComplexProperties", session->maxTextFieldBytes());
        const TagLib::List<TagLib::VariantMap> values =
                readNativeComplexProperties(environment, valuesObject, *session, "setTagComplexProperties");
        if (environment->ExceptionCheck()) return JNI_FALSE;
        return session->setTagComplexProperties(
                type, TagLib::String(key, TagLib::String::UTF8), values) ? JNI_TRUE : JNI_FALSE;
    } catch (...) { throwCurrentException(environment, "setTagComplexProperties"); return JNI_FALSE; }
}
