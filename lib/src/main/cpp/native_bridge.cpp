#include <jni.h>

#include <cstdio>

#include "taglib.h"

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(
        JavaVM *vm,
        void *reserved
) {
    (void) vm;
    (void) reserved;
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT jstring JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetBackendVersion(
        JNIEnv *environment,
        jclass bridgeClass
) {
    (void) bridgeClass;

    char version[32] = {};
    const int written = std::snprintf(
            version,
            sizeof(version),
            "%d.%d.%d",
            TAGLIB_MAJOR_VERSION,
            TAGLIB_MINOR_VERSION,
            TAGLIB_PATCH_VERSION
    );

    if (written <= 0 || static_cast<size_t>(written) >= sizeof(version)) {
        return nullptr;
    }

    return environment->NewStringUTF(version);
}
