#include "native_bridge_internal.h"

#include "shorten/shortenfile.h"
#include "shorten/shortenproperties.h"

#include <cstdint>
#include <limits>

namespace taglib_android::internal {

bool NativeSession::shortenAudioProperties(NativeShortenAudioPropertiesRecord *result) {
    const char *operation = "shortenAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The Shorten audio-properties output record is missing.");
    }
    if (format_ != Format::SHORTEN) {
        verifyStream(operation);
        return false;
    }

    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);

    auto *file = dynamic_cast<TagLib::Shorten::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The Shorten session does not contain a valid Shorten file object.");
    }
    TagLib::Shorten::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }

    const int version = properties->shortenVersion();
    if (version < 1 || version > 3) {
        verifyStream(operation);
        return false;
    }

    result->shortenVersion = static_cast<jint>(version);
    result->fileType = static_cast<jint>(properties->fileType());
    result->bitsPerSample = static_cast<jint>(properties->bitsPerSample());

    const uint64_t sampleFrames = static_cast<uint64_t>(properties->sampleFrames());
    if (sampleFrames <= static_cast<uint64_t>(std::numeric_limits<jlong>::max())) {
        result->sampleFrames = static_cast<jlong>(sampleFrames);
    }

    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
