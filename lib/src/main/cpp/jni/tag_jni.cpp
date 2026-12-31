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
        NativeSnapshot snapshot;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            snapshot = session->tagSnapshot();
        }
        return newTagSnapshot(environment, std::move(snapshot));
    } catch (...) {
        throwCurrentException(environment, "readTag");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeReadBatch(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle,
        jobjectArray propertyKeyArray,
        jboolean includeAudioProperties,
        jboolean includeArtworkInfo,
        jboolean includeFormatInfo
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        if (includeAudioProperties != JNI_TRUE && includeAudioProperties != JNI_FALSE) {
            throw NativeFailure(kInvalidArgument, "batchRead",
                    "includeAudioProperties must be a valid Java boolean.");
        }
        if (includeArtworkInfo != JNI_TRUE && includeArtworkInfo != JNI_FALSE) {
            throw NativeFailure(kInvalidArgument, "batchRead",
                    "includeArtworkInfo must be a valid Java boolean.");
        }
        if (includeFormatInfo != JNI_TRUE && includeFormatInfo != JNI_FALSE) {
            throw NativeFailure(kInvalidArgument, "batchRead",
                    "includeFormatInfo must be a valid Java boolean.");
        }

        std::shared_ptr<NativeSession> session = acquireSession(handle);
        NativeBatchReadSnapshot snapshot;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            if (propertyKeyArray == nullptr) {
                throw NativeFailure(kInvalidArgument, "batchRead",
                        "The PropertyMap key array must not be null.");
            }
            const jsize count = environment->GetArrayLength(propertyKeyArray);
            if (environment->ExceptionCheck()) return nullptr;
            if (static_cast<uint64_t>(count) > session->maxTextFields()) {
                throw NativeFailure(kResourceLimit, "batchRead",
                        "Requested PropertyMap key count exceeds maxTextFields.", 0,
                        "maxTextFields", count,
                        static_cast<jlong>(session->maxTextFields()));
            }

            std::vector<std::string> keys;
            keys.reserve(static_cast<size_t>(count));
            std::unordered_set<std::string> uniqueKeys;
            uniqueKeys.reserve(static_cast<size_t>(count));
            for (jsize index = 0; index < count; ++index) {
                ScopedJniLocalFrame itemFrame(environment, 2);
                if (!itemFrame.isActive()) return nullptr;
                jstring key = static_cast<jstring>(
                        environment->GetObjectArrayElement(propertyKeyArray, index));
                if (environment->ExceptionCheck()) return nullptr;
                const std::string value = readJavaString(environment, key,
                        "A PropertyMap key", "batchRead", session->maxTextFieldBytes());
                if (key != nullptr) environment->DeleteLocalRef(key);
                if (environment->ExceptionCheck()) return nullptr;
                if (value.empty()) {
                    throw NativeFailure(kInvalidArgument, "batchRead",
                            "PropertyMap keys must not be empty.");
                }
                const std::string canonicalKey =
                        TagLib::String(value, TagLib::String::UTF8).upper().to8Bit(true);
                if (!uniqueKeys.emplace(canonicalKey).second) {
                    throw NativeFailure(kInvalidArgument, "batchRead",
                            "PropertyMap keys must not contain duplicates, ignoring case.");
                }
                keys.push_back(canonicalKey);
            }

            if (keys.empty() && includeAudioProperties == JNI_FALSE
                    && includeArtworkInfo == JNI_FALSE && includeFormatInfo == JNI_FALSE) {
                throw NativeFailure(kInvalidArgument, "batchRead",
                        "At least one batch-read field must be requested.");
            }
            snapshot = session->batchReadSnapshot(
                    keys,
                    includeAudioProperties == JNI_TRUE,
                    includeArtworkInfo == JNI_TRUE,
                    includeFormatInfo == JNI_TRUE);
        }
        return newBatchReadResult(environment, std::move(snapshot));
    } catch (...) {
        throwCurrentException(environment, "batchRead");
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
        std::vector<NativeTagFamilyRecord> snapshots;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            snapshots = session->tagFamilySnapshots();
        }
        return newTagFamilySnapshotArray(environment, snapshots);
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
        NativeTagFamilyRecord record;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            const std::string type = readJavaString(environment, typeObject,
                    "A tag-family type", "tagProperties", session->maxTextFieldBytes());
            record = session->tagFamilySnapshot(type, "tagProperties");
        }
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
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "tagComplexPropertyKeys", session->maxTextFieldBytes());
        TagLib::StringList keys;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            keys = session->tagComplexPropertyKeys(type);
        }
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
        ScopedJniByteArrayBudget byteBudget("tagComplexProperties", session->maxMetadataBytes(),
                session->maxMetadataBytes());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "tagComplexProperties", session->maxTextFieldBytes());
        const std::string key = readJavaString(environment, keyObject,
                "A complex-property key", "tagComplexProperties", session->maxTextFieldBytes());
        TagLib::List<TagLib::VariantMap> values;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            values = session->tagComplexProperties(type, TagLib::String(key, TagLib::String::UTF8));
        }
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
