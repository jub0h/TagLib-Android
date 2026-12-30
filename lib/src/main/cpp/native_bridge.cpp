#include <jni.h>

#include "common/jni_helpers.h"

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(
        JavaVM *vm,
        void *reserved
) {
    (void) vm;
    (void) reserved;
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL JNI_OnUnload(
        JavaVM *vm,
        void *reserved
) {
    (void) reserved;
    if (vm == nullptr) return;

    JNIEnv *environment = nullptr;
    if (vm->GetEnv(reinterpret_cast<void **>(&environment), JNI_VERSION_1_6) != JNI_OK
            || environment == nullptr) {
        return;
    }
    taglib_android::internal::releaseCachedClasses(environment);
}
