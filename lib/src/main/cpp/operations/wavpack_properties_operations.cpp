#include "native_bridge_internal.h"

#include "wavpack/wavpackfile.h"
#include "wavpack/wavpackproperties.h"

#include <cstdint>
#include <limits>

namespace taglib_android::internal {

bool NativeSession::wavPackAudioProperties(NativeWavPackAudioPropertiesRecord *result) {
    const char *operation = "wavPackAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The WavPack audio-properties output record is missing.");
    }
    if (format_ != Format::WAVPACK) {
        verifyStream(operation);
        return false;
    }

    auto *file = dynamic_cast<TagLib::WavPack::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The WavPack session does not contain a valid WavPack file object.");
    }
    TagLib::WavPack::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }

    const int version = properties->version();
    // TagLib 2.3.2 accepts stream versions 0x402 through 0x410. It assigns
    // the raw version before validating that range, so version alone is not
    // sufficient to prove that the initial block was accepted.
    constexpr int kMinSupportedVersion = 0x402;
    constexpr int kMaxSupportedVersion = 0x410;
    if (version < kMinSupportedVersion || version > kMaxSupportedVersion ||
        properties->channels() <= 0) {
        verifyStream(operation);
        return false;
    }

    result->version = static_cast<jint>(version);
    const int bitsPerSample = properties->bitsPerSample();
    if (bitsPerSample > 0) {
        result->bitsPerSample = static_cast<jint>(bitsPerSample);
    }
    result->isLossless = properties->isLossless();
    result->isDsd = properties->isDsd();

    const uint64_t sampleFrames = static_cast<uint64_t>(properties->sampleFrames());
    if (sampleFrames <= static_cast<uint64_t>(std::numeric_limits<jlong>::max())) {
        result->sampleFrames = static_cast<jlong>(sampleFrames);
    }

    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
