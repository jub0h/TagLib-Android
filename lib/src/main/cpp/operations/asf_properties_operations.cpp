#include "native_bridge_internal.h"

#include "asf/asffile.h"
#include "asf/asfproperties.h"

#include <string>

namespace taglib_android::internal {

bool NativeSession::asfAudioProperties(NativeAsfAudioPropertiesRecord *result) {
    const char *operation = "asfAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The ASF audio-properties output record is missing.");
    }
    if (format_ != Format::ASF) {
        verifyStream(operation);
        return false;
    }

    auto *file = dynamic_cast<TagLib::ASF::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The ASF session does not contain a valid ASF file object.");
    }
    TagLib::ASF::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }

    if (static_cast<uint64_t>(properties->codecName().size()) > maxTextFieldBytes_
            || static_cast<uint64_t>(properties->codecDescription().size()) > maxTextFieldBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "An ASF codec text field exceeds maxTextFieldBytes.");
    }
    const std::string codecName = properties->codecName().to8Bit(true);
    const std::string codecDescription = properties->codecDescription().to8Bit(true);
    if (codecName.size() > maxTextFieldBytes_ || codecDescription.size() > maxTextFieldBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "An ASF codec text field exceeds maxTextFieldBytes.");
    }
    if (codecName.size() > maxMetadataBytes_
            || codecDescription.size() > maxMetadataBytes_ - codecName.size()) {
        throw NativeFailure(kResourceLimit, operation,
                "ASF codec text fields exceed maxMetadataBytes.");
    }
    if (codecName.find('\0') != std::string::npos
            || codecDescription.find('\0') != std::string::npos) {
        throw NativeFailure(kInvalidFile, operation,
                "An ASF codec text field contains an embedded NUL character.");
    }

    const int rawCodec = static_cast<int>(properties->codec());
    result->bitsPerSample = properties->bitsPerSample() > 0
            ? properties->bitsPerSample() : -1;
    result->codec = rawCodec >= static_cast<int>(TagLib::ASF::Properties::Unknown)
                    && rawCodec <= static_cast<int>(TagLib::ASF::Properties::WMA9Lossless)
            ? rawCodec : static_cast<jint>(TagLib::ASF::Properties::Unknown);
    result->codecName = codecName;
    result->codecDescription = codecDescription;
    result->isEncrypted = properties->isEncrypted();

    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
