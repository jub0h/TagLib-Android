#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jintArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetId3v1TagInfo(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::vector<jint> values = session->id3v1TagInfo();
        if (values.empty()) return nullptr;
        jintArray result = environment->NewIntArray(static_cast<jsize>(values.size()));
        if (result == nullptr || environment->ExceptionCheck()) return nullptr;
        environment->SetIntArrayRegion(result, 0, static_cast<jsize>(values.size()), values.data());
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "id3v1TagInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetId3v2TagInfo(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        NativeId3v2Info info;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            if (!session->id3v2TagInfo(&info)) return nullptr;
        }
        return newId3v2Info(environment, info);
    } catch (...) {
        throwCurrentException(environment, "id3v2TagInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetId3v2Frames(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        ScopedJniByteArrayBudget byteBudget("id3v2Frames", session->maxMetadataBytes(),
                session->maxMetadataBytes());
        std::vector<NativeId3v2FrameRecord> frames;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            frames = session->id3v2Frames();
        }
        if (frames.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "id3v2Frames",
                    "The ID3v2 frame list exceeds the JNI array limit.");
        }
        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeId3v2Frame");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jobjectArray result = environment->NewObjectArray(
                static_cast<jsize>(frames.size()), dtoClass, nullptr);
        if (result == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        for (jsize index = 0; index < static_cast<jsize>(frames.size()); ++index) {
            ScopedJniLocalFrame itemFrame(environment, 16);
            if (!itemFrame.isActive()) {
                environment->DeleteLocalRef(result);
                environment->DeleteLocalRef(dtoClass);
                return nullptr;
            }
            jobject item = newId3v2Frame(environment, frames[static_cast<size_t>(index)]);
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
        throwCurrentException(environment, "id3v2Frames");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeAddId3v2Frame(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jbyteArray frameData
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("addId3v2Frame");
        if (frameData == nullptr) {
            throw NativeFailure(kInvalidArgument, "addId3v2Frame",
                    "The frame byte array must not be null.");
        }
        const jsize count = environment->GetArrayLength(frameData);
        if (count <= 0 || static_cast<uint64_t>(count) > session->maxMetadataBytes()) {
            throw NativeFailure(kResourceLimit, "addId3v2Frame",
                    "The frame byte array is empty or exceeds the configured metadata budget.");
        }
        std::vector<jbyte> bytes(static_cast<size_t>(count));
        environment->GetByteArrayRegion(frameData, 0, count, bytes.data());
        if (environment->ExceptionCheck()) return;
        session->addId3v2Frame(TagLib::ByteVector(
                reinterpret_cast<const char *>(bytes.data()), static_cast<unsigned int>(count)));
    } catch (...) {
        throwCurrentException(environment, "addId3v2Frame");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeReplaceId3v2Frame(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint index, jbyteArray frameData
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("replaceId3v2Frame");
        if (frameData == nullptr) {
            throw NativeFailure(kInvalidArgument, "replaceId3v2Frame",
                    "The frame byte array must not be null.");
        }
        const jsize count = environment->GetArrayLength(frameData);
        if (count <= 0 || static_cast<uint64_t>(count) > session->maxMetadataBytes()) {
            throw NativeFailure(kResourceLimit, "replaceId3v2Frame",
                    "The frame byte array is empty or exceeds the configured metadata budget.");
        }
        std::vector<jbyte> bytes(static_cast<size_t>(count));
        environment->GetByteArrayRegion(frameData, 0, count, bytes.data());
        if (environment->ExceptionCheck()) return;
        session->replaceId3v2Frame(index, TagLib::ByteVector(
                reinterpret_cast<const char *>(bytes.data()), static_cast<unsigned int>(count)));
    } catch (...) {
        throwCurrentException(environment, "replaceId3v2Frame");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveId3v2Frame(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint index
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->removeId3v2Frame(index);
    } catch (...) {
        throwCurrentException(environment, "removeId3v2Frame");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveId3v2Frames(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring frameIdObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string frameId = readJavaString(environment, frameIdObject,
                "An ID3v2 frame ID", "removeId3v2Frames", 4U);
        if (environment->ExceptionCheck()) return;
        session->removeId3v2Frames(frameId);
    } catch (...) {
        throwCurrentException(environment, "removeId3v2Frames");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetId3v1GenreNumber(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint genreNumber
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->setId3v1GenreNumber(genreNumber);
    } catch (...) {
        throwCurrentException(environment, "setId3v1GenreNumber");
    }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetId3v1Genres(
        JNIEnv *environment, jclass bridgeClass
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        const TagLib::StringList genres = TagLib::ID3v1::genreList();
        std::vector<std::string> values;
        values.reserve(static_cast<size_t>(genres.size()));
        for (const TagLib::String &genre : genres) {
            values.push_back(genre.to8Bit(true));
        }
        return newStringArray(environment, values);
    } catch (...) {
        throwCurrentException(environment, "id3v1Genres");
        return nullptr;
    }
}
