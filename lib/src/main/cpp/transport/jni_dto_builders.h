#pragma once

#include <jni.h>

#include "tpropertymap.h"
#include "session/session_types.h"
#include "transport/native_dtos.h"

namespace taglib_android::internal {

class NativeSession;

NativeWriteSnapshot snapshotWriteResult(const TagLib::PropertyMap &properties);
jobjectArray newArtworkInfoArray(
        JNIEnv *environment,
        const std::vector<NativeArtworkRecord> &artwork
);
jobject newArtworkObject(
        JNIEnv *environment,
        const NativeArtworkRecord &artwork,
        jint index
);
jobject newId3v2Info(JNIEnv *environment, const NativeId3v2Info &info);
jobject newId3v2Frame(JNIEnv *environment, const NativeId3v2FrameRecord &frame);
NativeAudioPropertiesSnapshot snapshotAudioProperties(
        TagLib::AudioProperties *properties,
        Format format
);
jobject newAudioProperties(
        JNIEnv *environment,
        const NativeAudioPropertiesSnapshot &snapshot
);
jobject newFormatInfo(
        JNIEnv *environment,
        const NativeFormatInfoSnapshot &snapshot
);
jobject newTagFamilySnapshot(JNIEnv *environment, const NativeTagFamilyRecord &record);
jobjectArray newTagFamilySnapshotArray(
        JNIEnv *environment,
        const std::vector<NativeTagFamilyRecord> &records
);
jobject newTagSnapshot(JNIEnv *environment, NativeSnapshot snapshot);
jobject newBatchReadResult(
        JNIEnv *environment,
        NativeBatchReadSnapshot snapshot
);
jobject newNativeWriteResult(JNIEnv *environment, const TagLib::PropertyMap &properties);

} // namespace taglib_android::internal
