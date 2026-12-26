#include "native_bridge_internal.h"

#include "mpc/mpcfile.h"
#include "mpc/mpcproperties.h"

#include <cstdint>
#include <limits>

namespace taglib_android::internal {

bool NativeSession::mpcAudioProperties(NativeMpcAudioPropertiesRecord *result) {
    const char *operation = "mpcAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The MPC audio-properties output record is missing.");
    }
    if (format_ != Format::MPC) {
        verifyStream(operation);
        return false;
    }

    auto *file = dynamic_cast<TagLib::MPC::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The MPC session does not contain a valid Musepack file object.");
    }
    TagLib::MPC::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }

    result->mpcVersion = properties->mpcVersion() > 0 ? properties->mpcVersion() : 0;
    result->totalFrames = static_cast<jlong>(properties->totalFrames());

    const uint64_t sampleFrames = static_cast<uint64_t>(properties->sampleFrames());
    if (sampleFrames <= static_cast<uint64_t>(std::numeric_limits<jlong>::max())) {
        result->sampleFrames = static_cast<jlong>(sampleFrames);
    }

    // TagLib normalizes ReplayGain values to signed Q8.8 dB units.
    // Preserve their signed values and zero defaults without inferring presence.
    result->trackGainQ8_8 = properties->trackGain();
    result->trackPeakQ8_8 = properties->trackPeak();
    result->albumGainQ8_8 = properties->albumGain();
    result->albumPeakQ8_8 = properties->albumPeak();

    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
