#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetArtworkInfo(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::vector<NativeArtworkRecord> pictures;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            pictures = session->artworkSnapshot("artworkInfo");
        }
        return newArtworkInfoArray(environment, pictures);
    } catch (...) {
        throwCurrentException(environment, "artworkInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetArtwork(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle,
        jint index
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        if (index < 0) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        ScopedJniByteArrayBudget byteBudget("getArtwork", session->maxArtworkBytes(),
                session->maxTotalArtworkBytes());
        NativeArtworkRecord picture;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            std::vector<NativeArtworkRecord> pictures =
                    session->artworkSnapshot("getArtwork", index);
            if (static_cast<size_t>(index) >= pictures.size()) {
                return nullptr;
            }
            picture = std::move(pictures[static_cast<size_t>(index)]);
        }
        jobject result = newArtworkObject(environment, picture, index);
        if (result != nullptr && !environment->ExceptionCheck()) {
            std::lock_guard<std::mutex> guard(session->mutex());
            session->recordArtworkTransfer(picture.data.size());
        }
        return result;
    } catch (...) {
        throwCurrentException(environment, "getArtwork");
        return nullptr;
    }
}
