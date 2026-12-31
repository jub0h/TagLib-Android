#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetComplexPropertyKeys(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        TagLib::StringList keys;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            keys = session->complexPropertyKeys("complexPropertyKeys");
        }
        ComplexTransportBudget budget;
        budget.addItems(static_cast<uint64_t>(keys.size()), 1U, "complexPropertyKeys", *session);
        std::vector<std::string> result;
        result.reserve(static_cast<size_t>(keys.size()));
        for (const TagLib::String &key : keys) {
            const std::string utf8 = key.to8Bit(true);
            budget.addText(utf8, "A complex-property key", "complexPropertyKeys", *session);
            result.push_back(utf8);
        }
        return newStringArray(environment, result);
    } catch (...) {
        throwCurrentException(environment, "complexPropertyKeys");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetComplexProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle,
        jstring keyObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        ScopedJniByteArrayBudget byteBudget("complexProperties", session->maxMetadataBytes(),
                session->maxMetadataBytes());
        const std::string keyUtf8 = readJavaString(environment, keyObject,
                "A complex-property key", "complexProperties", session->maxTextFieldBytes());
        ComplexTransportBudget keyBudget;
        keyBudget.addText(keyUtf8, "A complex-property key", "complexProperties", *session);
        const TagLib::String key(keyUtf8, TagLib::String::UTF8);
        TagLib::List<TagLib::VariantMap> values;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            values = session->complexProperties(key, "complexProperties");
        }
        validateComplexPropertiesSnapshot(values, *session, "complexProperties");
        return newNativeComplexProperties(environment, values);
    } catch (...) {
        throwCurrentException(environment, "complexProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetComplexProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle,
        jstring keyObject,
        jobjectArray values
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return JNI_FALSE;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("setComplexProperties");
        const std::string keyUtf8 = readJavaString(environment, keyObject,
                "A complex-property key", "setComplexProperties", session->maxTextFieldBytes());
        ComplexTransportBudget keyBudget;
        keyBudget.addText(keyUtf8, "A complex-property key", "setComplexProperties", *session);
        const TagLib::List<TagLib::VariantMap> properties =
                readNativeComplexProperties(environment, values, *session, "setComplexProperties");
        if (environment->ExceptionCheck()) return JNI_FALSE;
        return session->setComplexProperties(
                TagLib::String(keyUtf8, TagLib::String::UTF8), properties) ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "setComplexProperties");
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetTagProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject,
        jobjectArray propertyKeys, jobjectArray propertyValues
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "setTagProperties", session->maxTextFieldBytes());
        session->ensureWritable("setTagProperties");
        TagLib::PropertyMap properties = readPropertyMap(
                environment, propertyKeys, propertyValues, *session, "setTagProperties");
        if (environment->ExceptionCheck()) return nullptr;
        return newNativeWriteResult(environment,
                session->mutateTagProperties(type, "setTagProperties", 0, properties));
    } catch (...) { throwCurrentException(environment, "setTagProperties"); return nullptr; }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeUpdateTagProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject,
        jobjectArray propertyKeys, jobjectArray propertyValues
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "updateTagProperties", session->maxTextFieldBytes());
        TagLib::PropertyMap properties = readPropertyMap(
                environment, propertyKeys, propertyValues, *session, "updateTagProperties");
        if (environment->ExceptionCheck()) return nullptr;
        return newNativeWriteResult(environment,
                session->mutateTagProperties(type, "updateTagProperties", 1, properties));
    } catch (...) { throwCurrentException(environment, "updateTagProperties"); return nullptr; }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeMergeTagProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject,
        jobjectArray propertyKeys, jobjectArray propertyValues
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "mergeTagProperties", session->maxTextFieldBytes());
        TagLib::PropertyMap properties = readPropertyMap(
                environment, propertyKeys, propertyValues, *session, "mergeTagProperties");
        if (environment->ExceptionCheck()) return nullptr;
        return newNativeWriteResult(environment,
                session->mutateTagProperties(type, "mergeTagProperties", 2, properties));
    } catch (...) { throwCurrentException(environment, "mergeTagProperties"); return nullptr; }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveTagProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject,
        jobjectArray propertyKeys
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "removeTagProperties", session->maxTextFieldBytes());
        TagLib::StringList keys = readPropertyKeys(
                environment, propertyKeys, *session, "removeTagProperties");
        if (environment->ExceptionCheck()) return nullptr;
        return newNativeWriteResult(environment,
                session->mutateTagProperties(type, "removeTagProperties", 3,
                        TagLib::PropertyMap(), keys));
    } catch (...) { throwCurrentException(environment, "removeTagProperties"); return nullptr; }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveTagUnsupportedProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject,
        jobjectArray keysObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "removeTagUnsupportedProperties", session->maxTextFieldBytes());
        TagLib::StringList keys = readUnsupportedKeys(environment, keysObject, *session);
        if (environment->ExceptionCheck()) return;
        session->removeTagUnsupportedProperties(type, keys);
    } catch (...) { throwCurrentException(environment, "removeTagUnsupportedProperties"); }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle,
        jobjectArray propertyKeys,
        jobjectArray propertyValues
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("setProperties");
        const TagLib::PropertyMap properties = readPropertyMap(
                environment,
                propertyKeys,
                propertyValues,
                *session,
                "setProperties"
        );
        if (environment->ExceptionCheck()) return nullptr;
        const TagLib::PropertyMap unhandled = session->setProperties(properties);
        return newNativeWriteResult(environment, unhandled);
    } catch (...) {
        throwCurrentException(environment, "setProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeUpdateProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle,
        jobjectArray propertyKeys, jobjectArray propertyValues
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("updateProperties");
        const TagLib::PropertyMap properties = readPropertyMap(
                environment, propertyKeys, propertyValues, *session, "updateProperties");
        if (environment->ExceptionCheck()) return nullptr;
        return newNativeWriteResult(environment, session->updateProperties(properties));
    } catch (...) {
        throwCurrentException(environment, "updateProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeMergeProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle,
        jobjectArray propertyKeys, jobjectArray propertyValues
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("mergeProperties");
        const TagLib::PropertyMap properties = readPropertyMap(
                environment, propertyKeys, propertyValues, *session, "mergeProperties");
        if (environment->ExceptionCheck()) return nullptr;
        return newNativeWriteResult(environment, session->mergeProperties(properties));
    } catch (...) {
        throwCurrentException(environment, "mergeProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jobjectArray propertyKeys
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("removeProperties");
        const TagLib::StringList keys = readPropertyKeys(
                environment, propertyKeys, *session, "removeProperties");
        if (environment->ExceptionCheck()) return nullptr;
        return newNativeWriteResult(environment, session->removeProperties(keys));
    } catch (...) {
        throwCurrentException(environment, "removeProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveUnsupportedProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle,
        jobjectArray keys
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("removeUnsupportedProperties");
        const TagLib::StringList unsupportedKeys = readUnsupportedKeys(
                environment,
                keys,
                *session
        );
        if (environment->ExceptionCheck()) return;
        session->removeUnsupportedProperties(unsupportedKeys);
    } catch (...) {
        throwCurrentException(environment, "removeUnsupportedProperties");
    }
}
