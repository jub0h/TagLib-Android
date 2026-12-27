#include "native_bridge_internal.h"

#include "matroska/matroskafile.h"
#include "matroska/matroskaproperties.h"

namespace taglib_android::internal {

bool NativeSession::matroskaAudioProperties(NativeMatroskaAudioPropertiesRecord *result) {
    constexpr const char *operation = "matroskaAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The Matroska audio-properties output record is missing.");
    }
    if (format_ != Format::MATROSKA) {
        verifyStream(operation);
        return false;
    }

    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    verifyBudgetState(operation);

    auto *file = dynamic_cast<TagLib::Matroska::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The Matroska session does not contain a valid Matroska file object.");
    }
    auto *properties = dynamic_cast<TagLib::Matroska::Properties *>(file->audioProperties());
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }

    uint64_t totalTextBytes = 0U;
    auto copyText = [&](const TagLib::String &value, const char *field) -> std::string {
        std::string converted = value.to8Bit(true);
        const uint64_t size = static_cast<uint64_t>(converted.size());
        if (size > maxTextFieldBytes_) {
            throw NativeFailure(kResourceLimit, operation,
                    std::string("The Matroska ") + field
                            + " exceeds maxTextFieldBytes.",
                    0, "maxTextFieldBytes",
                    static_cast<jlong>(std::min<uint64_t>(
                            size, static_cast<uint64_t>(std::numeric_limits<jlong>::max()))),
                    static_cast<jlong>(maxTextFieldBytes_));
        }
        if (size > maxMetadataBytes_ - std::min(totalTextBytes, maxMetadataBytes_)) {
            throw NativeFailure(kResourceLimit, operation,
                    "The Matroska text snapshot exceeds maxMetadataBytes.",
                    0, "maxMetadataBytes",
                    static_cast<jlong>(std::min<uint64_t>(
                            totalTextBytes + size,
                            static_cast<uint64_t>(std::numeric_limits<jlong>::max()))),
                    static_cast<jlong>(maxMetadataBytes_));
        }
        totalTextBytes += size;
        return converted;
    };

    result->docType = copyText(properties->docType(), "document type");
    result->docTypeVersion = static_cast<jint>(properties->docTypeVersion());
    result->codecName = copyText(properties->codecName(), "codec identifier");
    result->segmentTitle = copyText(properties->title(), "Segment title");
    result->bitsPerSample = static_cast<jint>(properties->bitsPerSample());

    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
