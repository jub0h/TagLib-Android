#include "native_bridge_internal.h"
#include "tversionnumber.h"

static_assert(
        TAGLIB_MAJOR_VERSION == 2 && TAGLIB_MINOR_VERSION == 3 && TAGLIB_PATCH_VERSION == 2,
        "TagLib-Android requires the pinned TagLib 2.3.2 backend."
);

using namespace taglib_android::internal;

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

extern "C" JNIEXPORT jint JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetTagLibVersion(
        JNIEnv *environment,
        jclass bridgeClass
) {
    (void) environment;
    (void) bridgeClass;

    const TagLib::VersionNumber version = TagLib::runtimeVersion();
    return static_cast<jint>(version.combinedVersion());
}
