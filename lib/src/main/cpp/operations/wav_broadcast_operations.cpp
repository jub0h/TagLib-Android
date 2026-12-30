#include "native_bridge_internal.h"

#include "riff/wav/wavfile.h"

#include <cstdint>
#include <limits>
#include <string>

namespace taglib_android::internal {
namespace {

constexpr uint64_t kRiffChunkDataMaximum = 0xFFFFFFFFULL;

TagLib::RIFF::WAV::File *wavFile(TagLib::File *base, const char *operation) {
    auto *file = dynamic_cast<TagLib::RIFF::WAV::File *>(base);
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The detected WAV session did not expose a compatible RIFF WAV file.");
    }
    return file;
}

void validateBroadcastSize(
        uint64_t size,
        uint64_t metadataMaximum,
        const char *operation,
        const char *label
) {
    const std::string description = std::string("The WAV ") + label + " data";
    if (size > metadataMaximum) {
        throw NativeFailure(kResourceLimit, operation,
                description + " exceeds maxMetadataBytes.", 0,
                "maxMetadataBytes", static_cast<jlong>(size),
                static_cast<jlong>(metadataMaximum));
    }
    if (size > kRiffChunkDataMaximum) {
        throw NativeFailure(kResourceLimit, operation,
                description + " exceeds the RIFF chunk-size limit.", 0,
                "riffChunkDataBytes", static_cast<jlong>(size),
                static_cast<jlong>(kRiffChunkDataMaximum));
    }
    const uint64_t jniMaximum = static_cast<uint64_t>(std::numeric_limits<jsize>::max());
    if (size > jniMaximum) {
        throw NativeFailure(kResourceLimit, operation,
                description + " exceeds the JNI array/string limit.", 0,
                "jniArrayLength", static_cast<jlong>(size),
                static_cast<jlong>(jniMaximum));
    }
}

} // namespace

bool NativeSession::wavBroadcastInfo(NativeWavBroadcastInfo *result) {
    const char *operation = "wavBroadcastInfo";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The WAV broadcast-metadata output record must not be null.");
    }
    if (format_ != Format::WAV) {
        verifyStream(operation);
        return false;
    }
    TagLib::RIFF::WAV::File *file = wavFile(file_.get(), operation);
    result->hasBextData = wavBextPresentOverride_.value_or(file->hasBEXTData());
    result->hasIXMLData = wavIXMLPresentOverride_.value_or(file->hasiXMLData());
    verifyStream(operation);
    return true;
}

bool NativeSession::wavBextData(TagLib::ByteVector *result) {
    const char *operation = "wavBextData";
    ensureOpen(operation);
    if (format_ != Format::WAV) {
        throw NativeFailure(kInvalidArgument, operation,
                "WAV BEXT data is available only for WAV sessions.");
    }
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The WAV BEXT result destination must not be null.");
    }
    verifyBudgetState(operation);
    TagLib::RIFF::WAV::File *file = wavFile(file_.get(), operation);
    const bool present = wavBextPresentOverride_.value_or(file->hasBEXTData());
    if (!present) {
        verifyStream(operation);
        return false;
    }
    // TagLib returns BEXTData() by value, so this copy occurs before our
    // transport-size checks; the configured ceiling protects subsequent JNI copies.
    const TagLib::ByteVector value = file->BEXTData();
    validateBroadcastSize(static_cast<uint64_t>(value.size()), maxMetadataBytes_,
            operation, "BEXT");
    *result = value;
    verifyStream(operation);
    return true;
}

void NativeSession::setWavBextData(const TagLib::ByteVector &value) {
    const char *operation = "setWavBextData";
    ensureWritable(operation);
    if (format_ != Format::WAV) {
        throw NativeFailure(kInvalidArgument, operation,
                "WAV BEXT data is available only for WAV sessions.");
    }
    verifyBudgetState(operation);
    validateBroadcastSize(static_cast<uint64_t>(value.size()), maxMetadataBytes_,
            operation, "BEXT");
    TagLib::RIFF::WAV::File *file = wavFile(file_.get(), operation);
    saved_ = false;
    hasMutations_ = true;
    try {
        file->setBEXTData(value);
        wavBextPresentOverride_ = !value.isEmpty();
        verifyStream(operation);
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

bool NativeSession::wavIXMLData(std::string *result) {
    const char *operation = "wavIXMLData";
    ensureOpen(operation);
    if (format_ != Format::WAV) {
        throw NativeFailure(kInvalidArgument, operation,
                "WAV iXML data is available only for WAV sessions.");
    }
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The WAV iXML result destination must not be null.");
    }
    verifyBudgetState(operation);
    TagLib::RIFF::WAV::File *file = wavFile(file_.get(), operation);
    const bool present = wavIXMLPresentOverride_.value_or(file->hasiXMLData());
    if (!present) {
        verifyStream(operation);
        return false;
    }
    const std::string value = file->iXMLData().to8Bit(true);
    validateBroadcastSize(static_cast<uint64_t>(value.size()), maxMetadataBytes_,
            operation, "iXML");
    if (static_cast<uint64_t>(value.size()) > maxTextFieldBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "The WAV iXML data exceeds maxTextFieldBytes.", 0,
                "maxTextFieldBytes", static_cast<jlong>(value.size()),
                static_cast<jlong>(maxTextFieldBytes_));
    }
    if (value.find('\0') != std::string::npos) {
        throw NativeFailure(kInvalidFile, operation,
                "The existing WAV iXML data contains an embedded NUL character.");
    }
    *result = value;
    verifyStream(operation);
    return true;
}

void NativeSession::setWavIXMLData(const std::string &value) {
    const char *operation = "setWavIXMLData";
    ensureWritable(operation);
    if (format_ != Format::WAV) {
        throw NativeFailure(kInvalidArgument, operation,
                "WAV iXML data is available only for WAV sessions.");
    }
    verifyBudgetState(operation);
    validateBroadcastSize(static_cast<uint64_t>(value.size()), maxMetadataBytes_,
            operation, "iXML");
    if (static_cast<uint64_t>(value.size()) > maxTextFieldBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "The WAV iXML data exceeds maxTextFieldBytes.", 0,
                "maxTextFieldBytes", static_cast<jlong>(value.size()),
                static_cast<jlong>(maxTextFieldBytes_));
    }
    if (value.find('\0') != std::string::npos) {
        throw NativeFailure(kInvalidArgument, operation,
                "WAV iXML data must not contain embedded NUL characters.");
    }
    TagLib::RIFF::WAV::File *file = wavFile(file_.get(), operation);
    saved_ = false;
    hasMutations_ = true;
    try {
        file->setiXMLData(TagLib::String(value, TagLib::String::UTF8));
        wavIXMLPresentOverride_ = !value.empty();
        verifyStream(operation);
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

} // namespace taglib_android::internal
