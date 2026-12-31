#include "native_bridge_internal.h"

namespace taglib_android::internal {

NativeWriteSnapshot snapshotWriteResult(const TagLib::PropertyMap &properties) {
    NativeWriteSnapshot result;
    result.keys.reserve(static_cast<size_t>(properties.size()));
    result.values.reserve(static_cast<size_t>(properties.size()));
    for (auto iterator = properties.cbegin(); iterator != properties.cend(); ++iterator) {
        result.keys.push_back(iterator->first.to8Bit(true));
        std::vector<std::string> values;
        values.reserve(static_cast<size_t>(iterator->second.size()));
        for (const TagLib::String &value : iterator->second) {
            values.push_back(value.to8Bit(true));
        }
        result.values.push_back(std::move(values));
    }
    return result;
}

jobjectArray newArtworkInfoArray(
        JNIEnv *environment,
        const std::vector<NativeArtworkRecord> &pictures
) {
    if (pictures.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw NativeFailure(kResourceLimit, "artworkInfo",
                "The artwork information list exceeds the JNI array limit.");
    }
    jclass dtoClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeArtworkInfo"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        return nullptr;
    }

    jmethodID constructor = getMethodIdCached(environment,
            dtoClass,
            "<init>",
            "(IJLjava/lang/String;Ljava/lang/String;Ljava/lang/String;IIII)V"
    );
    if (constructor == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    jobjectArray array = environment->NewObjectArray(
            static_cast<jsize>(pictures.size()),
            dtoClass,
            nullptr
    );
    if (array == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    for (size_t index = 0U; index < pictures.size(); ++index) {
        ScopedJniLocalFrame itemFrame(environment, 16);
        if (!itemFrame.isActive()) {
            environment->DeleteLocalRef(array);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        const NativeArtworkRecord &picture = pictures[index];
        jstring mimeType = picture.mimeType.empty()
                ? nullptr : newUtf8StringOrThrow(environment, picture.mimeType);
        jstring description = picture.description.empty()
                ? nullptr : newUtf8StringOrThrow(environment, picture.description);
        jstring pictureType = picture.pictureType.empty()
                ? nullptr : newUtf8StringOrThrow(environment, picture.pictureType);

        if (environment->ExceptionCheck()
                || (!picture.mimeType.empty() && mimeType == nullptr)
                || (!picture.description.empty() && description == nullptr)
                || (!picture.pictureType.empty() && pictureType == nullptr)) {
            if (mimeType != nullptr) environment->DeleteLocalRef(mimeType);
            if (description != nullptr) environment->DeleteLocalRef(description);
            if (pictureType != nullptr) environment->DeleteLocalRef(pictureType);
            environment->DeleteLocalRef(array);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }

        jobject item = environment->NewObject(
                dtoClass,
                constructor,
                static_cast<jint>(index),
                static_cast<jlong>(picture.sizeBytes),
                mimeType,
                description,
                pictureType,
                static_cast<jint>(picture.width),
                static_cast<jint>(picture.height),
                static_cast<jint>(picture.colorDepth),
                static_cast<jint>(picture.numberOfColors)
        );
        if (mimeType != nullptr) environment->DeleteLocalRef(mimeType);
        if (description != nullptr) environment->DeleteLocalRef(description);
        if (pictureType != nullptr) environment->DeleteLocalRef(pictureType);

        if (item == nullptr || environment->ExceptionCheck()) {
            if (item != nullptr) environment->DeleteLocalRef(item);
            environment->DeleteLocalRef(array);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        environment->SetObjectArrayElement(array, static_cast<jsize>(index), item);
        environment->DeleteLocalRef(item);
        if (environment->ExceptionCheck()) {
            environment->DeleteLocalRef(array);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
    }

    environment->DeleteLocalRef(dtoClass);
    return array;
}

jobject newArtworkObject(
        JNIEnv *environment,
        const NativeArtworkRecord &picture,
        jint index
) {
    ScopedJniLocalFrame localFrame(environment, 16);
    if (!localFrame.isActive()) return nullptr;
    if (picture.data.size() > static_cast<unsigned int>(
            std::numeric_limits<jsize>::max())) {
        throw NativeFailure(
                kResourceLimit,
                "getArtwork",
                "The embedded picture exceeds the JNI byte-array limit.",
                0,
                "maxArtworkBytes"
        );
    }

    jclass dtoClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeArtwork"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        return nullptr;
    }
    jmethodID constructor = getMethodIdCached(environment,
            dtoClass,
            "<init>",
            "(I[BLjava/lang/String;Ljava/lang/String;Ljava/lang/String;IIII)V"
    );
    if (constructor == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    const jsize byteCount = static_cast<jsize>(picture.data.size());
    jbyteArray data = environment->NewByteArray(byteCount);
    if (data == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    if (byteCount > 0) {
        environment->SetByteArrayRegion(
                data,
                0,
                byteCount,
                reinterpret_cast<const jbyte *>(picture.data.data())
        );
    }
    if (environment->ExceptionCheck()) {
        environment->DeleteLocalRef(data);
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    jstring mimeType = picture.mimeType.empty()
            ? nullptr : newUtf8StringOrThrow(environment, picture.mimeType);
    jstring description = picture.description.empty()
            ? nullptr : newUtf8StringOrThrow(environment, picture.description);
    jstring pictureType = picture.pictureType.empty()
            ? nullptr : newUtf8StringOrThrow(environment, picture.pictureType);
    if (environment->ExceptionCheck()
            || (!picture.mimeType.empty() && mimeType == nullptr)
            || (!picture.description.empty() && description == nullptr)
            || (!picture.pictureType.empty() && pictureType == nullptr)) {
        if (mimeType != nullptr) environment->DeleteLocalRef(mimeType);
        if (description != nullptr) environment->DeleteLocalRef(description);
        if (pictureType != nullptr) environment->DeleteLocalRef(pictureType);
        environment->DeleteLocalRef(data);
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    jobject result = environment->NewObject(
            dtoClass,
            constructor,
            index,
            data,
            mimeType,
            description,
            pictureType,
            static_cast<jint>(picture.width),
            static_cast<jint>(picture.height),
            static_cast<jint>(picture.colorDepth),
            static_cast<jint>(picture.numberOfColors)
    );
    if (mimeType != nullptr) environment->DeleteLocalRef(mimeType);
    if (description != nullptr) environment->DeleteLocalRef(description);
    if (pictureType != nullptr) environment->DeleteLocalRef(pictureType);
    environment->DeleteLocalRef(data);
    environment->DeleteLocalRef(dtoClass);
    return localFrame.pop(result);
}

jobject newId3v2Info(JNIEnv *environment, const NativeId3v2Info &info) {
    jobjectArray frameIds = newStringArray(environment, info.frameIdsInOrder);
    if (frameIds == nullptr || environment->ExceptionCheck()) return nullptr;

    jclass dtoClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeId3v2Info");
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(frameIds);
        return nullptr;
    }
    jmethodID constructor = getMethodIdCached(environment,
            dtoClass, "<init>", "(IIZZIZZJJJ[Ljava/lang/String;)V");
    jobject result = nullptr;
    if (constructor != nullptr && !environment->ExceptionCheck()) {
        result = environment->NewObject(
                dtoClass, constructor,
                info.majorVersion,
                info.revisionNumber,
                static_cast<jboolean>(info.unsynchronisation),
                static_cast<jboolean>(info.hasExtendedHeader),
                info.extendedHeaderSizeBytes,
                static_cast<jboolean>(info.experimentalIndicator),
                static_cast<jboolean>(info.footerPresent),
                info.tagSizeBytes,
                info.completeTagSizeBytes,
                info.paddingBytes,
                frameIds);
    }
    environment->DeleteLocalRef(dtoClass);
    environment->DeleteLocalRef(frameIds);
    return result;
}

jobject newId3v2Frame(JNIEnv *environment, const NativeId3v2FrameRecord &frame) {
    if (frame.frameData.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
        throw NativeFailure(kResourceLimit, "id3v2Frames",
                "A rendered ID3v2 frame exceeds the JNI byte-array limit.");
    }
    jbyteArray data = environment->NewByteArray(static_cast<jsize>(frame.frameData.size()));
    if (data == nullptr || environment->ExceptionCheck()) return nullptr;
    if (frame.frameData.size() > 0U) {
        environment->SetByteArrayRegion(data, 0, static_cast<jsize>(frame.frameData.size()),
                reinterpret_cast<const jbyte *>(frame.frameData.data()));
    }
    if (environment->ExceptionCheck()) {
        environment->DeleteLocalRef(data);
        return nullptr;
    }
    jstring frameId = newUtf8StringOrThrow(environment, frame.frameId);
    if (frameId == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(data);
        return nullptr;
    }
    jclass dtoClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeId3v2Frame");
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(frameId);
        environment->DeleteLocalRef(data);
        return nullptr;
    }
    jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>",
            "(ILjava/lang/String;IIZZZZZZZZ[B)V");
    jobject result = nullptr;
    if (constructor != nullptr && !environment->ExceptionCheck()) {
        result = environment->NewObject(dtoClass, constructor, frame.index, frameId,
                frame.dataSizeBytes, frame.headerSizeBytes,
                static_cast<jboolean>(frame.readOnly),
                static_cast<jboolean>(frame.tagAlterPreservation),
                static_cast<jboolean>(frame.fileAlterPreservation),
                static_cast<jboolean>(frame.groupingIdentity),
                static_cast<jboolean>(frame.compression),
                static_cast<jboolean>(frame.encryption),
                static_cast<jboolean>(frame.unsynchronisation),
                static_cast<jboolean>(frame.dataLengthIndicator), data);
    }
    environment->DeleteLocalRef(dtoClass);
    environment->DeleteLocalRef(frameId);
    environment->DeleteLocalRef(data);
    return result;
}

NativeAudioPropertiesSnapshot snapshotAudioProperties(
        TagLib::AudioProperties *properties,
        Format format
) {
    NativeAudioPropertiesSnapshot snapshot;
    if (properties != nullptr) {
        const bool hasDuration = format != Format::MOD && format != Format::IT
                && format != Format::S3M && format != Format::XM;
        const bool hasBitrateAndSampleRate = format != Format::IT
                && format != Format::S3M && format != Format::XM;
        if (hasDuration) {
            const int value = properties->lengthInMilliseconds();
            snapshot.durationMillis = value >= 0 ? value : -1;
        }
        if (hasBitrateAndSampleRate) {
            const int bitrate = properties->bitrate();
            const int sampleRate = properties->sampleRate();
            snapshot.bitrateKbps = bitrate >= 0 ? bitrate : -1;
            snapshot.sampleRateHz = sampleRate >= 0 ? sampleRate : -1;
        }
        const int channels = properties->channels();
        snapshot.channels = channels >= 0 ? channels : -1;
    }
    return snapshot;
}

jobject newAudioProperties(
        JNIEnv *environment,
        const NativeAudioPropertiesSnapshot &snapshot
) {
    ScopedJniLocalFrame localFrame(environment, 8);
    if (!localFrame.isActive()) return nullptr;
    jclass dtoClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeAudioProperties"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;

    jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>", "(JIII)V");
    if (constructor == nullptr || environment->ExceptionCheck()) return nullptr;

    jobject result = environment->NewObject(
            dtoClass,
            constructor,
            static_cast<jlong>(snapshot.durationMillis),
            static_cast<jint>(snapshot.bitrateKbps),
            static_cast<jint>(snapshot.sampleRateHz),
            static_cast<jint>(snapshot.channels)
    );
    if (result == nullptr || environment->ExceptionCheck()) return nullptr;
    return localFrame.pop(result);
}


jobject newFormatInfo(
        JNIEnv *environment,
        const NativeFormatInfoSnapshot &snapshot
) {
    jstring formatName = newUtf8StringOrThrow(environment, snapshot.formatName);
    jstring mimeType = newUtf8StringOrThrow(environment, snapshot.mimeType);
    jobjectArray formatCapabilityArray = newStringArray(environment, snapshot.formatCapabilities);
    jobjectArray sessionCapabilityArray = newStringArray(environment, snapshot.sessionCapabilities);
    jobjectArray writerCapabilityArray = newStringArray(environment, snapshot.writerCapabilities);
    jobjectArray tagTypeArray = newStringArray(environment, snapshot.tagTypes);
    jobjectArray availableTagTypeArray = newStringArray(environment, snapshot.availableTagTypes);
    jobjectArray strippableTagTypeArray = newStringArray(environment, snapshot.strippableTagTypes);
    jobjectArray presentStructureArray = newStringArray(environment, snapshot.presentStructures);
    jobjectArray limitationArray = newStringArray(environment, snapshot.limitations);

    if (environment->ExceptionCheck()
            || formatName == nullptr
            || mimeType == nullptr
            || formatCapabilityArray == nullptr
            || sessionCapabilityArray == nullptr
            || writerCapabilityArray == nullptr
            || tagTypeArray == nullptr
            || availableTagTypeArray == nullptr
            || strippableTagTypeArray == nullptr
            || presentStructureArray == nullptr
            || limitationArray == nullptr) {
        if (formatName != nullptr) environment->DeleteLocalRef(formatName);
        if (mimeType != nullptr) environment->DeleteLocalRef(mimeType);
        if (formatCapabilityArray != nullptr) environment->DeleteLocalRef(formatCapabilityArray);
        if (sessionCapabilityArray != nullptr) environment->DeleteLocalRef(sessionCapabilityArray);
        if (writerCapabilityArray != nullptr) environment->DeleteLocalRef(writerCapabilityArray);
        if (tagTypeArray != nullptr) environment->DeleteLocalRef(tagTypeArray);
        if (availableTagTypeArray != nullptr) environment->DeleteLocalRef(availableTagTypeArray);
        if (strippableTagTypeArray != nullptr) environment->DeleteLocalRef(strippableTagTypeArray);
        if (presentStructureArray != nullptr) environment->DeleteLocalRef(presentStructureArray);
        if (limitationArray != nullptr) environment->DeleteLocalRef(limitationArray);
        return nullptr;
    }

    jclass dtoClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeFormatInfo"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(formatName);
        environment->DeleteLocalRef(mimeType);
        environment->DeleteLocalRef(formatCapabilityArray);
        environment->DeleteLocalRef(sessionCapabilityArray);
        environment->DeleteLocalRef(writerCapabilityArray);
        environment->DeleteLocalRef(tagTypeArray);
        environment->DeleteLocalRef(availableTagTypeArray);
        environment->DeleteLocalRef(strippableTagTypeArray);
        environment->DeleteLocalRef(presentStructureArray);
        environment->DeleteLocalRef(limitationArray);
        return nullptr;
    }

    jmethodID constructor = getMethodIdCached(environment,
            dtoClass,
            "<init>",
            "(Ljava/lang/String;Ljava/lang/String;"
            "[Ljava/lang/String;[Ljava/lang/String;[Ljava/lang/String;Z"
            "[Ljava/lang/String;[Ljava/lang/String;[Ljava/lang/String;"
            "[Ljava/lang/String;[Ljava/lang/String;)V"
    );
    jobject result = nullptr;
    if (constructor != nullptr && !environment->ExceptionCheck()) {
        result = environment->NewObject(
                dtoClass,
                constructor,
                formatName,
                mimeType,
                formatCapabilityArray,
                sessionCapabilityArray,
                writerCapabilityArray,
                snapshot.sessionWritable ? JNI_TRUE : JNI_FALSE,
                tagTypeArray,
                availableTagTypeArray,
                strippableTagTypeArray,
                presentStructureArray,
                limitationArray
        );
    }

    environment->DeleteLocalRef(dtoClass);
    environment->DeleteLocalRef(formatName);
    environment->DeleteLocalRef(mimeType);
    environment->DeleteLocalRef(formatCapabilityArray);
    environment->DeleteLocalRef(sessionCapabilityArray);
    environment->DeleteLocalRef(writerCapabilityArray);
    environment->DeleteLocalRef(tagTypeArray);
    environment->DeleteLocalRef(availableTagTypeArray);
    environment->DeleteLocalRef(strippableTagTypeArray);
    environment->DeleteLocalRef(presentStructureArray);
    environment->DeleteLocalRef(limitationArray);
    return result;
}


jobject newTagFamilySnapshot(
        JNIEnv *environment,
        const NativeTagFamilyRecord &record
) {
    jstring typeName = newUtf8StringOrThrow(environment, record.typeName);
    jobjectArray keys = newStringArray(environment, record.metadata.keys);
    jobjectArray values = newStringMatrix(environment, record.metadata.values);
    jobjectArray unsupported = newStringArray(environment, record.metadata.unsupported);
    jobjectArray complexKeys = newStringArray(environment, record.complexPropertyKeys);
    if (environment->ExceptionCheck() || typeName == nullptr || keys == nullptr
            || values == nullptr || unsupported == nullptr || complexKeys == nullptr) {
        if (typeName != nullptr) environment->DeleteLocalRef(typeName);
        if (keys != nullptr) environment->DeleteLocalRef(keys);
        if (values != nullptr) environment->DeleteLocalRef(values);
        if (unsupported != nullptr) environment->DeleteLocalRef(unsupported);
        if (complexKeys != nullptr) environment->DeleteLocalRef(complexKeys);
        return nullptr;
    }
    jclass dtoClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeTagFamilySnapshot"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(typeName);
        environment->DeleteLocalRef(keys);
        environment->DeleteLocalRef(values);
        environment->DeleteLocalRef(unsupported);
        environment->DeleteLocalRef(complexKeys);
        return nullptr;
    }
    jmethodID constructor = getMethodIdCached(environment,
            dtoClass, "<init>",
            "(Ljava/lang/String;[Ljava/lang/String;[[Ljava/lang/String;"
            "[Ljava/lang/String;[Ljava/lang/String;Z)V"
    );
    jobject result = nullptr;
    if (constructor != nullptr && !environment->ExceptionCheck()) {
        result = environment->NewObject(dtoClass, constructor, typeName, keys, values,
                unsupported, complexKeys, record.presentInSource ? JNI_TRUE : JNI_FALSE);
    }
    environment->DeleteLocalRef(dtoClass);
    environment->DeleteLocalRef(typeName);
    environment->DeleteLocalRef(keys);
    environment->DeleteLocalRef(values);
    environment->DeleteLocalRef(unsupported);
    environment->DeleteLocalRef(complexKeys);
    return result;
}

jobjectArray newTagFamilySnapshotArray(
        JNIEnv *environment,
        const std::vector<NativeTagFamilyRecord> &records
) {
    jclass dtoClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeTagFamilySnapshot"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
    if (records.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        environment->DeleteLocalRef(dtoClass);
        throw NativeFailure(kResourceLimit, "tagSnapshots",
                "The tag-family snapshot exceeds the JNI array limit.");
    }
    jobjectArray result = environment->NewObjectArray(
            static_cast<jsize>(records.size()), dtoClass, nullptr);
    if (result == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    for (size_t index = 0; index < records.size(); ++index) {
        ScopedJniLocalFrame itemFrame(environment, 16);
        if (!itemFrame.isActive()) {
            environment->DeleteLocalRef(result);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject item = newTagFamilySnapshot(environment, records[index]);
        if (item == nullptr || environment->ExceptionCheck()) {
            if (item != nullptr) environment->DeleteLocalRef(item);
            environment->DeleteLocalRef(result);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        environment->SetObjectArrayElement(result, static_cast<jsize>(index), item);
        environment->DeleteLocalRef(item);
        if (environment->ExceptionCheck()) {
            environment->DeleteLocalRef(result);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
    }
    environment->DeleteLocalRef(dtoClass);
    return result;
}

jobject newTagSnapshot(JNIEnv *environment, NativeSnapshot snapshot) {
    jobjectArray keys = newStringArray(environment, snapshot.keys);
    jobjectArray values = newStringMatrix(environment, snapshot.values);
    jobjectArray unsupported = newStringArray(environment, snapshot.unsupported);

    if (environment->ExceptionCheck()
            || keys == nullptr
            || values == nullptr
            || unsupported == nullptr) {
        if (keys != nullptr) environment->DeleteLocalRef(keys);
        if (values != nullptr) environment->DeleteLocalRef(values);
        if (unsupported != nullptr) environment->DeleteLocalRef(unsupported);
        return nullptr;
    }

    jclass dtoClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeTagSnapshot"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(keys);
        environment->DeleteLocalRef(values);
        environment->DeleteLocalRef(unsupported);
        return nullptr;
    }

    jmethodID constructor = getMethodIdCached(environment,
            dtoClass,
            "<init>",
            "([Ljava/lang/String;[[Ljava/lang/String;[Ljava/lang/String;)V"
    );
    jobject result = nullptr;
    if (constructor != nullptr && !environment->ExceptionCheck()) {
        result = environment->NewObject(
                dtoClass,
                constructor,
                keys,
                values,
                unsupported
        );
    }

    environment->DeleteLocalRef(dtoClass);
    environment->DeleteLocalRef(keys);
    environment->DeleteLocalRef(values);
    environment->DeleteLocalRef(unsupported);
    return result;
}



jobject newBatchReadResult(
        JNIEnv *environment,
        NativeBatchReadSnapshot snapshot
) {
    ScopedJniLocalFrame localFrame(environment, 32);
    if (!localFrame.isActive()) return nullptr;

    jobject properties = newTagSnapshot(environment, std::move(snapshot.properties));
    jobject audioProperties = snapshot.hasAudioProperties
            ? newAudioProperties(environment, snapshot.audioProperties) : nullptr;
    jobjectArray artworkInfo = snapshot.hasArtworkInfo
            ? newArtworkInfoArray(environment, snapshot.artworkInfo) : nullptr;
    jobject formatInfo = snapshot.hasFormatInfo
            ? newFormatInfo(environment, snapshot.formatInfo) : nullptr;
    if (properties == nullptr || environment->ExceptionCheck()
            || (snapshot.hasAudioProperties && audioProperties == nullptr)
            || (snapshot.hasArtworkInfo && artworkInfo == nullptr)
            || (snapshot.hasFormatInfo && formatInfo == nullptr)) {
        return nullptr;
    }

    jclass dtoClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeBatchReadResult");
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
    jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>",
            "(Lio/github/jub0h/taglib/android/internal/NativeTagSnapshot;"
            "Lio/github/jub0h/taglib/android/internal/NativeAudioProperties;"
            "[Lio/github/jub0h/taglib/android/internal/NativeArtworkInfo;"
            "Lio/github/jub0h/taglib/android/internal/NativeFormatInfo;)V");
    if (constructor == nullptr || environment->ExceptionCheck()) return nullptr;
    jobject result = environment->NewObject(
            dtoClass, constructor, properties, audioProperties, artworkInfo, formatInfo);
    if (result == nullptr || environment->ExceptionCheck()) return nullptr;
    return localFrame.pop(result);
}

jobject newNativeWriteResult(JNIEnv *environment, const TagLib::PropertyMap &properties) {
    const NativeWriteSnapshot snapshot = snapshotWriteResult(properties);
    jobjectArray keys = newStringArray(environment, snapshot.keys);
    jobjectArray values = newStringMatrix(environment, snapshot.values);
    if (environment->ExceptionCheck() || keys == nullptr || values == nullptr) {
        if (keys != nullptr) environment->DeleteLocalRef(keys);
        if (values != nullptr) environment->DeleteLocalRef(values);
        return nullptr;
    }

    jclass dtoClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeWriteResult"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(keys);
        environment->DeleteLocalRef(values);
        return nullptr;
    }
    jmethodID constructor = getMethodIdCached(environment,
            dtoClass,
            "<init>",
            "([Ljava/lang/String;[[Ljava/lang/String;)V"
    );
    jobject result = nullptr;
    if (constructor != nullptr && !environment->ExceptionCheck()) {
        result = environment->NewObject(dtoClass, constructor, keys, values);
    }
    environment->DeleteLocalRef(dtoClass);
    environment->DeleteLocalRef(keys);
    environment->DeleteLocalRef(values);
    return result;
}

} // namespace taglib_android::internal
