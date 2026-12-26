#include "native_bridge_internal.h"

#include "dsdiff/dsdifffile.h"
#include "dsdiff/dsdiffproperties.h"

namespace taglib_android::internal {

bool NativeSession::dsdiffAudioProperties(NativeDsdiffAudioPropertiesRecord *result) {
    const char *operation = "dsdiffAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The DSDIFF audio-properties output record is missing.");
    }
    if (format_ != Format::DSDIFF) {
        verifyStream(operation);
        return false;
    }

    auto *file = dynamic_cast<TagLib::DSDIFF::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The DSDIFF session does not contain a valid DSDIFF file object.");
    }
    TagLib::DSDIFF::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }

    const int bitsPerSample = properties->bitsPerSample();
    const long long sampleCount = properties->sampleCount();
    result->bitsPerSample = bitsPerSample > 0 ? bitsPerSample : -1;
    result->sampleCount = sampleCount >= 0 ? static_cast<jlong>(sampleCount) : -1;

    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
