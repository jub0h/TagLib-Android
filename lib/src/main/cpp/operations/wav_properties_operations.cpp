#include "native_bridge_internal.h"

#include "riff/wav/wavfile.h"
#include "riff/wav/wavproperties.h"

namespace taglib_android::internal {

bool NativeSession::wavAudioProperties(NativeWavAudioPropertiesRecord *result) {
    const char *operation = "wavAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The WAVE audio-properties output record is missing.");
    }
    if (format_ != Format::WAV) {
        verifyStream(operation);
        return false;
    }

    auto *file = dynamic_cast<TagLib::RIFF::WAV::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The WAVE session does not contain a valid RIFF/WAV file object.");
    }
    TagLib::RIFF::WAV::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }

    const int bitsPerSample = properties->bitsPerSample();
    result->formatId = properties->format();
    result->bitsPerSample = bitsPerSample > 0 ? bitsPerSample : -1;
    result->sampleFrames = static_cast<jlong>(properties->sampleFrames());

    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
