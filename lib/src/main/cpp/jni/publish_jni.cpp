#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSave(
        JNIEnv *environment, jclass bridgeClass, jlong handle,
        jint id3v2Version, jint matroskaWriteStyle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return JNI_FALSE;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        return session->saveAndVerify(id3v2Version, matroskaWriteStyle)
                ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "save");
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeInvalidateWriteState(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->invalidateWriteState();
    } catch (...) {
        throwCurrentException(environment, "invalidateWriteState");
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeIsWriteFailed(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return JNI_FALSE;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        return session->isWriteFailed() ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "isWriteFailed");
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jint JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetLifecycleState(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return 5;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        return session->lifecycleState();
    } catch (...) {
        throwCurrentException(environment, "getLifecycleState");
        return 5;
    }
}

extern "C" JNIEXPORT jint JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativePublish(
        JNIEnv *environment, jclass bridgeClass, jlong handle,
        jint directoryDescriptor, jstring destinationName, jstring temporaryName
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return -1;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        std::shared_ptr<std::mutex> resourceMutex =
                acquireResourceMutex(session->sourceIdentity());
        std::lock_guard<std::mutex> resourceGuard(*resourceMutex);
        const std::string destination = readJavaString(
                environment, destinationName, "destinationName", "publish", 255U);
        const std::string temporary = readJavaString(
                environment, temporaryName, "temporaryName", "publish", 255U);
        if (environment->ExceptionCheck()) return -1;
        return session->publishLocal(
                directoryDescriptor, destination, temporary, resourceMutex);
    } catch (...) {
        throwCurrentException(environment, "publish");
        return -1;
    }
}

extern "C" JNIEXPORT jint JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativePublishContentUri(
        JNIEnv *environment, jclass bridgeClass, jlong handle,
        jint destinationFileDescriptor
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return -1;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        std::shared_ptr<std::mutex> resourceMutex =
                acquireResourceMutex(session->sourceIdentity());
        std::lock_guard<std::mutex> resourceGuard(*resourceMutex);
        return session->publishContentUri(destinationFileDescriptor);
    } catch (...) {
        throwCurrentException(environment, "publishContentUri");
        return -1;
    }
}
