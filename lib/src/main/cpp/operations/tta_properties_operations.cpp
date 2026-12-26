#include "native_bridge_internal.h"

#include "trueaudio/trueaudiofile.h"
#include "trueaudio/trueaudioproperties.h"

#include <cstdint>
#include <limits>

namespace taglib_android::internal {

bool NativeSession::ttaAudioProperties(NativeTtaAudioPropertiesRecord *result) {
    const char *operation = "ttaAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The TrueAudio audio-properties output record is missing.");
    }
    if (format_ != Format::TRUEAUDIO) {
        verifyStream(operation);
        return false;
    }

    auto *file = dynamic_cast<TagLib::TrueAudio::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The TrueAudio session does not contain a valid TrueAudio file object.");
    }
    TagLib::TrueAudio::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }

    const int version = properties->ttaVersion();
    if (version > 0) {
        result->ttaVersion = static_cast<jint>(version);
    }

    // TagLib 2.3.2 only parses the technical fields in complete TTA version 1 headers.
    // A positive sample rate and channel count distinguish a parsed header from
    // a short TTA1 prefix, for which TagLib leaves all format fields at zero.
    const bool hasParsedVersionOneHeader = version == 1
            && properties->sampleRate() > 0
            && properties->channels() > 0;
    if (hasParsedVersionOneHeader) {
        const int bitsPerSample = properties->bitsPerSample();
        if (bitsPerSample > 0) {
            result->bitsPerSample = static_cast<jint>(bitsPerSample);
        }

        const uint64_t sampleFrames = static_cast<uint64_t>(properties->sampleFrames());
        if (sampleFrames <= static_cast<uint64_t>(std::numeric_limits<jlong>::max())) {
            result->sampleFrames = static_cast<jlong>(sampleFrames);
        }
    }

    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
