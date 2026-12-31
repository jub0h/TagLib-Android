#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetFlacMetadataInfo(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeFlacMetadataInfo info;
        if (!session->flacMetadataInfo(&info)) return nullptr;
        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeFlacMetadataInfo");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>", "(ZZZZZ)V");
        jobject result = nullptr;
        if (constructor != nullptr && !environment->ExceptionCheck()) {
            result = environment->NewObject(dtoClass, constructor,
                    info.hasID3v1Tag ? JNI_TRUE : JNI_FALSE,
                    info.hasID3v2Tag ? JNI_TRUE : JNI_FALSE,
                    info.hasXiphComment ? JNI_TRUE : JNI_FALSE,
                    info.hasIXMLData ? JNI_TRUE : JNI_FALSE,
                    info.hasBEXTData ? JNI_TRUE : JNI_FALSE);
        }
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "flacMetadataInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetOggContainerInfo(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::vector<NativeOggPageRecord> pages;
        std::vector<NativeOggStreamRecord> streams;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            if (!session->oggContainerInfo(&pages, &streams)) return nullptr;
        }
        if (pages.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())
                || streams.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "oggContainerInfo",
                    "The Ogg page or stream count exceeds the JNI array limit.");
        }

        jclass pageClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeOggPageInfo");
        jclass streamClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeOggLogicalStreamInfo");
        jclass containerClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeOggContainerInfo");
        if (pageClass == nullptr || streamClass == nullptr || containerClass == nullptr
                || environment->ExceptionCheck()) return nullptr;
        jmethodID pageCtor = getMethodIdCached(environment, pageClass, "<init>",
                "(JIIIJJJZZZZ[I)V");
        jmethodID streamCtor = getMethodIdCached(environment, streamClass, "<init>",
                "(JIJJJJZZ)V");
        jmethodID containerCtor = getMethodIdCached(environment, containerClass, "<init>",
                "([Lio/github/jub0h/taglib/android/internal/NativeOggPageInfo;"
                "[Lio/github/jub0h/taglib/android/internal/NativeOggLogicalStreamInfo;)V");
        if (pageCtor == nullptr || streamCtor == nullptr || containerCtor == nullptr
                || environment->ExceptionCheck()) return nullptr;

        jobjectArray pageArray = environment->NewObjectArray(
                static_cast<jsize>(pages.size()), pageClass, nullptr);
        jobjectArray streamArray = environment->NewObjectArray(
                static_cast<jsize>(streams.size()), streamClass, nullptr);
        if (pageArray == nullptr || streamArray == nullptr || environment->ExceptionCheck()) {
            return nullptr;
        }
        for (size_t index = 0; index < pages.size(); ++index) {
            ScopedJniLocalFrame itemFrame(environment, 16);
            if (!itemFrame.isActive()) return nullptr;
            const auto &page = pages[index];
            jintArray fragments = environment->NewIntArray(
                    static_cast<jsize>(page.packetFragmentSizes.size()));
            if (fragments == nullptr || environment->ExceptionCheck()) return nullptr;
            if (!page.packetFragmentSizes.empty()) {
                environment->SetIntArrayRegion(fragments, 0,
                        static_cast<jsize>(page.packetFragmentSizes.size()),
                        page.packetFragmentSizes.data());
            }
            jobject item = environment->NewObject(pageClass, pageCtor,
                    static_cast<jlong>(page.fileOffset),
                    static_cast<jint>(page.pageSizeBytes),
                    static_cast<jint>(page.headerSizeBytes),
                    static_cast<jint>(page.dataSizeBytes),
                    static_cast<jlong>(page.streamSerialNumber),
                    static_cast<jlong>(page.pageSequenceNumber),
                    static_cast<jlong>(page.absoluteGranularPosition),
                    page.firstPacketContinued ? JNI_TRUE : JNI_FALSE,
                    page.lastPacketCompleted ? JNI_TRUE : JNI_FALSE,
                    page.firstPageOfStream ? JNI_TRUE : JNI_FALSE,
                    page.lastPageOfStream ? JNI_TRUE : JNI_FALSE,
                    fragments);
            environment->DeleteLocalRef(fragments);
            if (item == nullptr || environment->ExceptionCheck()) return nullptr;
            environment->SetObjectArrayElement(pageArray, static_cast<jsize>(index), item);
            environment->DeleteLocalRef(item);
            if (environment->ExceptionCheck()) return nullptr;
        }
        for (size_t index = 0; index < streams.size(); ++index) {
            ScopedJniLocalFrame itemFrame(environment, 8);
            if (!itemFrame.isActive()) return nullptr;
            const auto &stream = streams[index];
            jobject item = environment->NewObject(streamClass, streamCtor,
                    static_cast<jlong>(stream.serialNumber),
                    static_cast<jint>(stream.pageCount),
                    static_cast<jlong>(stream.firstPageSequenceNumber),
                    static_cast<jlong>(stream.lastPageSequenceNumber),
                    static_cast<jlong>(stream.firstGranulePosition),
                    static_cast<jlong>(stream.lastGranulePosition),
                    stream.hasBeginningOfStream ? JNI_TRUE : JNI_FALSE,
                    stream.hasEndOfStream ? JNI_TRUE : JNI_FALSE);
            if (item == nullptr || environment->ExceptionCheck()) return nullptr;
            environment->SetObjectArrayElement(streamArray, static_cast<jsize>(index), item);
            environment->DeleteLocalRef(item);
            if (environment->ExceptionCheck()) return nullptr;
        }
        jobject result = environment->NewObject(containerClass, containerCtor,
                pageArray, streamArray);
        environment->DeleteLocalRef(pageArray);
        environment->DeleteLocalRef(streamArray);
        environment->DeleteLocalRef(pageClass);
        environment->DeleteLocalRef(streamClass);
        environment->DeleteLocalRef(containerClass);
        session->verifyStream("oggContainerInfo");
        return result;
    } catch (...) {
        throwCurrentException(environment, "oggContainerInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeReadOggPage(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint index
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeOggPageRecord page;
        TagLib::ByteVector bytes;
        if (!session->readOggPage(index, &page, &bytes)) return nullptr;

        jclass pageClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeOggPageInfo");
        jclass dataClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeOggPageData");
        if (pageClass == nullptr || dataClass == nullptr || environment->ExceptionCheck()) {
            return nullptr;
        }
        jmethodID pageCtor = getMethodIdCached(environment, pageClass, "<init>",
                "(JIIIJJJZZZZ[I)V");
        jmethodID dataCtor = getMethodIdCached(environment, dataClass, "<init>",
                "(Lio/github/jub0h/taglib/android/internal/NativeOggPageInfo;[B)V");
        if (pageCtor == nullptr || dataCtor == nullptr || environment->ExceptionCheck()) {
            return nullptr;
        }
        jintArray fragments = environment->NewIntArray(
                static_cast<jsize>(page.packetFragmentSizes.size()));
        if (fragments == nullptr || environment->ExceptionCheck()) return nullptr;
        if (!page.packetFragmentSizes.empty()) {
            environment->SetIntArrayRegion(fragments, 0,
                    static_cast<jsize>(page.packetFragmentSizes.size()),
                    page.packetFragmentSizes.data());
        }
        jobject pageObject = environment->NewObject(pageClass, pageCtor,
                static_cast<jlong>(page.fileOffset),
                static_cast<jint>(page.pageSizeBytes),
                static_cast<jint>(page.headerSizeBytes),
                static_cast<jint>(page.dataSizeBytes),
                static_cast<jlong>(page.streamSerialNumber),
                static_cast<jlong>(page.pageSequenceNumber),
                static_cast<jlong>(page.absoluteGranularPosition),
                page.firstPacketContinued ? JNI_TRUE : JNI_FALSE,
                page.lastPacketCompleted ? JNI_TRUE : JNI_FALSE,
                page.firstPageOfStream ? JNI_TRUE : JNI_FALSE,
                page.lastPageOfStream ? JNI_TRUE : JNI_FALSE,
                fragments);
        environment->DeleteLocalRef(fragments);
        if (pageObject == nullptr || environment->ExceptionCheck()) return nullptr;
        jbyteArray data = environment->NewByteArray(static_cast<jsize>(bytes.size()));
        if (data == nullptr || environment->ExceptionCheck()) return nullptr;
        if (!bytes.isEmpty()) {
            environment->SetByteArrayRegion(data, 0, static_cast<jsize>(bytes.size()),
                    reinterpret_cast<const jbyte *>(bytes.data()));
        }
        jobject result = environment->NewObject(dataClass, dataCtor, pageObject, data);
        environment->DeleteLocalRef(pageObject);
        environment->DeleteLocalRef(data);
        environment->DeleteLocalRef(pageClass);
        environment->DeleteLocalRef(dataClass);
        session->verifyStream("readOggPage");
        return result;
    } catch (...) {
        throwCurrentException(environment, "readOggPage");
        return nullptr;
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetFlacIXMLData(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        std::string value;
        if (!session->flacIXMLData(&value)) return nullptr;
        return newUtf8StringOrThrow(environment, value);
    } catch (...) {
        throwCurrentException(environment, "flacIXMLData");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetFlacIXMLData(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring valueObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string value = valueObject == nullptr ? std::string()
                : readJavaString(environment, valueObject, "iXML data", "setFlacIXMLData",
                        session->maxTextFieldBytes());
        if (environment->ExceptionCheck()) return;
        session->setFlacIXMLData(value);
    } catch (...) {
        throwCurrentException(environment, "setFlacIXMLData");
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetFlacBextData(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        TagLib::ByteVector value;
        if (!session->flacBEXTData(&value)) return nullptr;
        if (value.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "flacBEXTData",
                    "The FLAC BEXT data exceeds the JNI array limit.");
        }
        jbyteArray result = environment->NewByteArray(static_cast<jsize>(value.size()));
        if (result == nullptr || environment->ExceptionCheck()) return nullptr;
        if (!value.isEmpty()) {
            environment->SetByteArrayRegion(result, 0, static_cast<jsize>(value.size()),
                    reinterpret_cast<const jbyte *>(value.data()));
        }
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "flacBEXTData");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetFlacBextData(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jbyteArray valueObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        std::vector<jbyte> bytes;
        if (valueObject != nullptr) {
            const jsize count = environment->GetArrayLength(valueObject);
            if (count < 0 || static_cast<uint64_t>(count) > session->maxMetadataBytes()
                    || static_cast<uint64_t>(count) > 0x00FFFFFFULL - 12ULL) {
                throw NativeFailure(kResourceLimit, "setFlacBEXTData",
                        "The FLAC BEXT data exceeds the configured metadata or FLAC block limit.", 0,
                        "maxMetadataBytes", count,
                        static_cast<jlong>(std::min<uint64_t>(session->maxMetadataBytes(), 0x00FFFFFFULL - 12ULL)));
            }
            bytes.resize(static_cast<size_t>(count));
            if (count > 0) {
                environment->GetByteArrayRegion(valueObject, 0, count, bytes.data());
                if (environment->ExceptionCheck()) return;
            }
        }
        const char *data = bytes.empty() ? "" : reinterpret_cast<const char *>(bytes.data());
        session->setFlacBEXTData(TagLib::ByteVector(data, static_cast<unsigned int>(bytes.size())));
    } catch (...) {
        throwCurrentException(environment, "setFlacBEXTData");
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetXiphCommentInfo(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeXiphCommentInfo info;
        if (!session->xiphCommentInfo(&info)) return nullptr;

        jstring vendorId = newUtf8StringOrThrow(environment, info.vendorId);
        if (vendorId == nullptr || environment->ExceptionCheck()) return nullptr;
        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeXiphCommentInfo");
        if (dtoClass == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(vendorId);
            return nullptr;
        }
        jmethodID constructor = getMethodIdCached(environment,
                dtoClass, "<init>", "(Ljava/lang/String;J)V");
        jobject result = nullptr;
        if (constructor != nullptr && !environment->ExceptionCheck()) {
            result = environment->NewObject(dtoClass, constructor, vendorId,
                    static_cast<jlong>(info.fieldCount));
        }
        environment->DeleteLocalRef(dtoClass);
        environment->DeleteLocalRef(vendorId);
        return result;
    } catch (...) {
        throwCurrentException(environment, "xiphCommentInfo");
        return nullptr;
    }
}
