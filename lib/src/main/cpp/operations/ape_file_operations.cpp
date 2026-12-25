#include "native_bridge_internal.h"

#include "ape/apefile.h"
#include "ape/apeproperties.h"

#include <algorithm>

namespace taglib_android::internal {

bool NativeSession::apeFileInfo(NativeApeFileInfoRecord *result) {
    ensureOpen("apeFileInfo");
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, "apeFileInfo",
                "The APE file-info output record is missing.");
    }
    if (format_ != Format::APE) {
        verifyStream("apeFileInfo");
        return false;
    }

    auto *file = dynamic_cast<TagLib::APE::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, "apeFileInfo",
                "The APE session does not contain a valid APE file object.");
    }

    // The session snapshot is captured from APE::File's has*Tag methods at
    // open time, so later Working Copy saves cannot rewrite source presence.
    result->hasApeTag = std::find(sourcePresentTagTypes_.begin(),
            sourcePresentTagTypes_.end(), "APE_V2") != sourcePresentTagTypes_.end();
    result->hasID3v1Tag = std::find(sourcePresentTagTypes_.begin(),
            sourcePresentTagTypes_.end(), "ID3V1") != sourcePresentTagTypes_.end();
    verifyStream("apeFileInfo");
    return true;
}

bool NativeSession::apeAudioProperties(NativeApeAudioPropertiesRecord *result) {
    ensureOpen("apeAudioProperties");
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, "apeAudioProperties",
                "The APE audio-properties output record is missing.");
    }
    if (format_ != Format::APE) {
        verifyStream("apeAudioProperties");
        return false;
    }

    auto *file = dynamic_cast<TagLib::APE::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, "apeAudioProperties",
                "The APE session does not contain a valid APE file object.");
    }
    TagLib::APE::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream("apeAudioProperties");
        return false;
    }

    // TagLib uses zero defaults when a measurement could not be parsed.
    // Normalize signed fields that may originate in malformed headers.
    result->version = std::max(properties->version(), 0);
    result->bitsPerSample = std::max(properties->bitsPerSample(), 0);
    result->sampleFrames = static_cast<jlong>(properties->sampleFrames());
    result->durationMillis = static_cast<jlong>(std::max(properties->lengthInMilliseconds(), 0));
    result->bitrateKbps = std::max(properties->bitrate(), 0);
    result->sampleRateHz = std::max(properties->sampleRate(), 0);
    result->channels = std::max(properties->channels(), 0);

    verifyStream("apeAudioProperties");
    return true;
}

} // namespace taglib_android::internal
