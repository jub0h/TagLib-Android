#include "native_bridge_internal.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeParseFlacPicture(
        JNIEnv *environment, jclass bridgeClass, jbyteArray payload
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        if (payload == nullptr) {
            throw NativeFailure(kInvalidArgument, "parseFlacPicture", "payload must not be null.");
        }
        const jsize byteCount = environment->GetArrayLength(payload);
        constexpr jsize kMaximumPayload = 0x00FFFFFF;
        if (byteCount < 0 || byteCount > kMaximumPayload) {
            throw NativeFailure(kResourceLimit, "parseFlacPicture",
                    "FLAC metadata block payload exceeds 0xFFFFFF bytes.", 0,
                    "maxFlacMetadataBlockBytes", byteCount, kMaximumPayload);
        }
        std::vector<jbyte> bytes(static_cast<size_t>(byteCount));
        if (byteCount > 0) {
            environment->GetByteArrayRegion(payload, 0, byteCount, bytes.data());
            if (environment->ExceptionCheck()) return nullptr;
        }
        if (bytes.size() < 32U) {
            throw NativeFailure(kInvalidFile, "parseFlacPicture",
                    "The FLAC PICTURE metadata block payload is truncated.");
        }
        const auto readUInt32 = [&bytes](size_t offset) -> uint32_t {
            return (static_cast<uint32_t>(static_cast<uint8_t>(bytes[offset])) << 24U)
                    | (static_cast<uint32_t>(static_cast<uint8_t>(bytes[offset + 1U])) << 16U)
                    | (static_cast<uint32_t>(static_cast<uint8_t>(bytes[offset + 2U])) << 8U)
                    | static_cast<uint32_t>(static_cast<uint8_t>(bytes[offset + 3U]));
        };
        size_t offset = 0U;
        const uint32_t encodedPictureType = readUInt32(offset);
        offset += 4U;
        if (encodedPictureType > 31U) {
            throw NativeFailure(kInvalidFile, "parseFlacPicture",
                    "The FLAC PICTURE type is outside TagLib's supported enum range.");
        }
        const uint32_t mimeLength = readUInt32(offset);
        offset += 4U;
        if (static_cast<uint64_t>(mimeLength) > bytes.size() - offset
                || bytes.size() - offset - static_cast<size_t>(mimeLength) < 24U) {
            throw NativeFailure(kInvalidFile, "parseFlacPicture",
                    "The FLAC PICTURE MIME type length is invalid.");
        }
        offset += static_cast<size_t>(mimeLength);
        const uint32_t descriptionLength = readUInt32(offset);
        offset += 4U;
        if (static_cast<uint64_t>(descriptionLength) > bytes.size() - offset
                || bytes.size() - offset - static_cast<size_t>(descriptionLength) < 20U) {
            throw NativeFailure(kInvalidFile, "parseFlacPicture",
                    "The FLAC PICTURE description length is invalid.");
        }
        offset += static_cast<size_t>(descriptionLength);
        const uint32_t width = readUInt32(offset);
        const uint32_t height = readUInt32(offset + 4U);
        const uint32_t colorDepth = readUInt32(offset + 8U);
        const uint32_t numberOfColors = readUInt32(offset + 12U);
        const uint32_t imageLength = readUInt32(offset + 16U);
        offset += 20U;
        if (width > static_cast<uint32_t>(std::numeric_limits<jint>::max())
                || height > static_cast<uint32_t>(std::numeric_limits<jint>::max())
                || colorDepth > static_cast<uint32_t>(std::numeric_limits<jint>::max())
                || numberOfColors > static_cast<uint32_t>(std::numeric_limits<jint>::max())
                || static_cast<uint64_t>(imageLength) != bytes.size() - offset) {
            throw NativeFailure(kInvalidFile, "parseFlacPicture",
                    "The FLAC PICTURE dimensions or image data length are invalid.");
        }
        const char *inputData = bytes.empty()
                ? "" : reinterpret_cast<const char *>(bytes.data());
        const TagLib::ByteVector input(inputData, static_cast<unsigned int>(bytes.size()));
        TagLib::FLAC::Picture picture;
        if (!picture.parse(input)) {
            throw NativeFailure(kInvalidFile, "parseFlacPicture",
                    "The FLAC PICTURE metadata block payload is malformed.");
        }
        const TagLib::ByteVector image = picture.data();
        if (image.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "parseFlacPicture",
                    "The FLAC picture data exceeds the JNI array limit.");
        }
        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeFlacMetadataBlock");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>",
                "(IIJLjava/lang/String;Ljava/lang/String;IIII[B)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        const std::string mime = picture.mimeType().to8Bit(true);
        const std::string description = picture.description().to8Bit(true);
        jstring mimeString = newUtf8StringOrThrow(environment, mime);
        jstring descriptionString = newUtf8StringOrThrow(environment, description);
        jbyteArray imageData = environment->NewByteArray(static_cast<jsize>(image.size()));
        if (mimeString == nullptr || descriptionString == nullptr || imageData == nullptr
                || environment->ExceptionCheck()) {
            if (mimeString != nullptr) environment->DeleteLocalRef(mimeString);
            if (descriptionString != nullptr) environment->DeleteLocalRef(descriptionString);
            if (imageData != nullptr) environment->DeleteLocalRef(imageData);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        if (!image.isEmpty()) {
            environment->SetByteArrayRegion(imageData, 0, static_cast<jsize>(image.size()),
                    reinterpret_cast<const jbyte *>(image.data()));
        }
        jobject result = nullptr;
        if (!environment->ExceptionCheck()) {
            result = environment->NewObject(dtoClass, constructor,
                    static_cast<jint>(picture.code()), static_cast<jint>(picture.type()),
                    static_cast<jlong>(input.size()), mimeString, descriptionString,
                    static_cast<jint>(picture.width()), static_cast<jint>(picture.height()),
                    static_cast<jint>(picture.colorDepth()), static_cast<jint>(picture.numColors()),
                    imageData);
        }
        environment->DeleteLocalRef(mimeString);
        environment->DeleteLocalRef(descriptionString);
        environment->DeleteLocalRef(imageData);
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "parseFlacPicture");
        return nullptr;
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRenderFlacPicture(
        JNIEnv *environment, jclass bridgeClass, jint pictureType, jstring mimeType,
        jstring description, jint width, jint height, jint colorDepth,
        jint numberOfColors, jbyteArray data
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        constexpr jsize kMaximumPayload = 0x00FFFFFF;
        constexpr uint64_t kMaximumTextBytes = 1024ULL * 1024ULL;
        if (pictureType < 0 || pictureType > 31 || width < 0 || height < 0
                || colorDepth < 0 || numberOfColors < 0 || data == nullptr) {
            throw NativeFailure(kInvalidArgument, "renderFlacPicture",
                    "The FLAC PICTURE fields contain an invalid value.");
        }
        const std::string mime = readJavaString(environment, mimeType, "mimeType",
                "renderFlacPicture", kMaximumTextBytes);
        const std::string text = readJavaString(environment, description, "description",
                "renderFlacPicture", kMaximumTextBytes);
        if (environment->ExceptionCheck()) return nullptr;
        const jsize byteCount = environment->GetArrayLength(data);
        if (byteCount < 0 || byteCount > kMaximumPayload) {
            throw NativeFailure(kResourceLimit, "renderFlacPicture",
                    "FLAC picture data exceeds 0xFFFFFF bytes.", 0,
                    "maxFlacMetadataBlockBytes", byteCount, kMaximumPayload);
        }
        std::vector<jbyte> bytes(static_cast<size_t>(byteCount));
        if (byteCount > 0) {
            environment->GetByteArrayRegion(data, 0, byteCount, bytes.data());
            if (environment->ExceptionCheck()) return nullptr;
        }
        TagLib::FLAC::Picture picture;
        picture.setType(static_cast<TagLib::FLAC::Picture::Type>(pictureType));
        picture.setMimeType(TagLib::String(mime, TagLib::String::UTF8));
        picture.setDescription(TagLib::String(text, TagLib::String::UTF8));
        picture.setWidth(width);
        picture.setHeight(height);
        picture.setColorDepth(colorDepth);
        picture.setNumColors(numberOfColors);
        const char *imageData = bytes.empty()
                ? "" : reinterpret_cast<const char *>(bytes.data());
        picture.setData(TagLib::ByteVector(imageData, static_cast<unsigned int>(bytes.size())));
        const TagLib::ByteVector rendered = picture.render();
        if (rendered.size() > static_cast<unsigned int>(kMaximumPayload)) {
            throw NativeFailure(kResourceLimit, "renderFlacPicture",
                    "The serialized FLAC PICTURE payload exceeds 0xFFFFFF bytes.", 0,
                    "maxFlacMetadataBlockBytes", static_cast<jlong>(rendered.size()),
                    kMaximumPayload);
        }
        jbyteArray result = environment->NewByteArray(static_cast<jsize>(rendered.size()));
        if (result == nullptr || environment->ExceptionCheck()) return nullptr;
        if (!rendered.isEmpty()) {
            environment->SetByteArrayRegion(result, 0, static_cast<jsize>(rendered.size()),
                    reinterpret_cast<const jbyte *>(rendered.data()));
        }
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "renderFlacPicture");
        return nullptr;
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRenderFlacUnknown(
        JNIEnv *environment, jclass bridgeClass, jint typeCode, jbyteArray payload
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        constexpr jsize kMaximumPayload = 0x00FFFFFF;
        if (typeCode < 7 || typeCode > 126 || payload == nullptr) {
            throw NativeFailure(kInvalidArgument, "renderFlacUnknown",
                    "Unknown FLAC metadata block type must be in 7..126 and payload must not be null.");
        }
        const jsize byteCount = environment->GetArrayLength(payload);
        if (byteCount < 0 || byteCount > kMaximumPayload) {
            throw NativeFailure(kResourceLimit, "renderFlacUnknown",
                    "FLAC metadata block payload exceeds 0xFFFFFF bytes.", 0,
                    "maxFlacMetadataBlockBytes", byteCount, kMaximumPayload);
        }
        std::vector<jbyte> bytes(static_cast<size_t>(byteCount));
        if (byteCount > 0) {
            environment->GetByteArrayRegion(payload, 0, byteCount, bytes.data());
            if (environment->ExceptionCheck()) return nullptr;
        }
        const char *inputData = bytes.empty()
                ? "" : reinterpret_cast<const char *>(bytes.data());
        const TagLib::ByteVector input(inputData, static_cast<unsigned int>(bytes.size()));
        const TagLib::FLAC::UnknownMetadataBlock block(typeCode, input);
        const TagLib::ByteVector rendered = block.render();
        jbyteArray result = environment->NewByteArray(static_cast<jsize>(rendered.size()));
        if (result == nullptr || environment->ExceptionCheck()) return nullptr;
        if (!rendered.isEmpty()) {
            environment->SetByteArrayRegion(result, 0, static_cast<jsize>(rendered.size()),
                    reinterpret_cast<const jbyte *>(rendered.data()));
        }
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "renderFlacUnknown");
        return nullptr;
    }
}
