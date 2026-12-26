#include "native_bridge_internal.h"

#include "dsf/dsffile.h"
#include "dsf/dsfproperties.h"

namespace taglib_android::internal {

bool NativeSession::dsfAudioProperties(NativeDsfAudioPropertiesRecord *result) {
    const char *operation = "dsfAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The DSF audio-properties output record is missing.");
    }
    if (format_ != Format::DSF) {
        verifyStream(operation);
        return false;
    }

    auto *file = dynamic_cast<TagLib::DSF::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The DSF session does not contain a valid DSF file object.");
    }
    TagLib::DSF::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }

    result->formatVersion = properties->formatVersion();
    result->formatId = properties->formatID();
    result->channelType = properties->channelType();
    result->bitsPerSample = properties->bitsPerSample();
    result->sampleCount = static_cast<jlong>(properties->sampleCount());
    result->blockSizePerChannel = properties->blockSizePerChannel();

    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
