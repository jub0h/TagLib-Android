#include "native_bridge_internal.h"

#include "riff/aiff/aifffile.h"
#include "riff/aiff/aiffproperties.h"

#include <string>

namespace taglib_android::internal {

bool NativeSession::aiffAudioProperties(NativeAiffAudioPropertiesRecord *result) {
    const char *operation = "aiffAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The AIFF audio-properties output record is missing.");
    }
    if (format_ != Format::AIFF) {
        verifyStream(operation);
        return false;
    }

    auto *file = dynamic_cast<TagLib::RIFF::AIFF::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The AIFF session does not contain a valid AIFF file object.");
    }
    TagLib::RIFF::AIFF::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }

    const TagLib::ByteVector compressionType = properties->compressionType();
    if (!compressionType.isEmpty() && compressionType.size() != 4U) {
        throw NativeFailure(kInvalidFile, operation,
                "TagLib returned an invalid AIFF compression type width.");
    }

    const TagLib::String compressionNameValue = properties->compressionName();
    if (static_cast<uint64_t>(compressionNameValue.size()) > maxTextFieldBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "The AIFF compression name exceeds maxTextFieldBytes.");
    }
    const std::string compressionName = compressionNameValue.to8Bit(true);
    if (compressionName.size() > maxTextFieldBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "The UTF-8 AIFF compression name exceeds maxTextFieldBytes.");
    }
    if (compressionName.size() > maxMetadataBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "The AIFF compression name exceeds maxMetadataBytes.");
    }
    if (compressionName.find('\0') != std::string::npos) {
        throw NativeFailure(kInvalidFile, operation,
                "The AIFF compression name contains an embedded NUL character.");
    }

    result->bitsPerSample = properties->bitsPerSample() > 0
            ? properties->bitsPerSample() : -1;
    result->sampleFrames = static_cast<jlong>(properties->sampleFrames());
    result->isAiffC = properties->isAiffC();
    result->compressionType.reserve(compressionType.size());
    for (unsigned int index = 0; index < compressionType.size(); ++index) {
        result->compressionType.push_back(
                static_cast<uint8_t>(static_cast<unsigned char>(compressionType[index])));
    }
    result->compressionName = compressionName;

    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
