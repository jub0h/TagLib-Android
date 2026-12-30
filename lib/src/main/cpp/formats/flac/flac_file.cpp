#include "native_bridge_internal.h"

namespace taglib_android::internal {

bool NativeSession::flacMetadataInfo(NativeFlacMetadataInfo *result) {
    const char *operation = "flacMetadataInfo";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The FLAC metadata information destination must not be null.");
    }
    auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
    if (file == nullptr) {
        verifyStream(operation);
        return false;
    }
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);
    result->hasID3v1Tag = file->hasID3v1Tag();
    result->hasID3v2Tag = file->hasID3v2Tag();
    result->hasXiphComment = file->hasXiphComment();
    result->hasIXMLData = file->hasiXMLData();
    result->hasBEXTData = file->hasBEXTData();
    verifyStream(operation);
    return true;
}


bool NativeSession::flacAudioProperties(NativeFlacAudioProperties *result) {
    const char *operation = "flacAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The FLAC audio properties destination must not be null.");
    }
    auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
    if (file == nullptr) {
        verifyStream(operation);
        return false;
    }
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    auto *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }
    result->bitsPerSample = properties->bitsPerSample();
    result->sampleFrames = properties->sampleFrames();
    result->signature = properties->signature();
    if (result->signature.size() > maxMetadataBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "The FLAC stream signature exceeds maxMetadataBytes.", 0,
                "maxMetadataBytes", static_cast<jlong>(result->signature.size()),
                static_cast<jlong>(maxMetadataBytes_));
    }
    verifyStream(operation);
    return true;
}


bool NativeSession::oggFlacAudioProperties(NativeFlacAudioProperties *result) {
    const char *operation = "oggFlacAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The Ogg FLAC audio properties destination must not be null.");
    }
    auto *file = dynamic_cast<TagLib::Ogg::FLAC::File *>(file_.get());
    if (file == nullptr) {
        verifyStream(operation);
        return false;
    }
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);
    auto *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }
    result->bitsPerSample = properties->bitsPerSample();
    result->sampleFrames = properties->sampleFrames();
    result->signature = properties->signature();
    if (!result->signature.isEmpty() && result->signature.size() != 16U) {
        throw NativeFailure(kParserIncomplete, operation,
                "TagLib returned an incomplete Ogg FLAC STREAMINFO signature.");
    }
    if (result->signature.size() > maxMetadataBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "The Ogg FLAC stream signature exceeds maxMetadataBytes.", 0,
                "maxMetadataBytes", static_cast<jlong>(result->signature.size()),
                static_cast<jlong>(maxMetadataBytes_));
    }
    verifyStream(operation);
    return true;
}


bool NativeSession::flacIXMLData(std::string *result) {
    const char *operation = "flacIXMLData";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The iXML result destination must not be null.");
    }
    auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
    if (file == nullptr) {
        verifyStream(operation);
        return false;
    }
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);
    const std::string value = file->iXMLData().to8Bit(true);
    if (value.size() > maxTextFieldBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "The FLAC iXML data exceeds maxTextFieldBytes.", 0,
                "maxTextFieldBytes", static_cast<jlong>(value.size()),
                static_cast<jlong>(maxTextFieldBytes_));
    }
    if (value.size() > maxMetadataBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "The FLAC iXML data exceeds maxMetadataBytes.", 0,
                "maxMetadataBytes", static_cast<jlong>(value.size()),
                static_cast<jlong>(maxMetadataBytes_));
    }
    *result = value;
    verifyStream(operation);
    return true;
}


bool NativeSession::flacBEXTData(TagLib::ByteVector *result) {
    const char *operation = "flacBEXTData";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The BEXT result destination must not be null.");
    }
    auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
    if (file == nullptr) {
        verifyStream(operation);
        return false;
    }
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);
    const TagLib::ByteVector value = file->BEXTData();
    if (value.size() > maxMetadataBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "The FLAC BEXT data exceeds maxMetadataBytes.", 0,
                "maxMetadataBytes", static_cast<jlong>(value.size()),
                static_cast<jlong>(maxMetadataBytes_));
    }
    *result = value;
    verifyStream(operation);
    return true;
}


void NativeSession::setFlacIXMLData(const std::string &value) {
    const char *operation = "setFlacIXMLData";
    ensureWritable(operation);
    auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "iXML metadata is supported only by native FLAC files.");
    }
    verifyBudgetState(operation);
    if (value.size() > maxTextFieldBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "The FLAC iXML data exceeds maxTextFieldBytes.", 0,
                "maxTextFieldBytes", static_cast<jlong>(value.size()),
                static_cast<jlong>(maxTextFieldBytes_));
    }
    if (value.size() > maxMetadataBytes_ || value.size() > 0x00FFFFFFULL - 12ULL) {
        throw NativeFailure(kResourceLimit, operation,
                "The FLAC iXML data exceeds the configured metadata or FLAC block limit.", 0,
                "maxMetadataBytes", static_cast<jlong>(value.size()),
                static_cast<jlong>(std::min<uint64_t>(maxMetadataBytes_, 0x00FFFFFFULL - 12ULL)));
    }
    saved_ = false;
    hasMutations_ = true;
    try {
        file->setiXMLData(TagLib::String(value, TagLib::String::UTF8));
        verifyStream(operation);
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}


void NativeSession::setFlacBEXTData(const TagLib::ByteVector &value) {
    const char *operation = "setFlacBEXTData";
    ensureWritable(operation);
    auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "BEXT metadata is supported only by native FLAC files.");
    }
    verifyBudgetState(operation);
    if (value.size() > maxMetadataBytes_ || static_cast<uint64_t>(value.size()) > 0x00FFFFFFULL - 12ULL) {
        throw NativeFailure(kResourceLimit, operation,
                "The FLAC BEXT data exceeds the configured metadata or FLAC block limit.", 0,
                "maxMetadataBytes", static_cast<jlong>(value.size()),
                static_cast<jlong>(std::min<uint64_t>(maxMetadataBytes_, 0x00FFFFFFULL - 12ULL)));
    }
    saved_ = false;
    hasMutations_ = true;
    try {
        file->setBEXTData(value);
        verifyStream(operation);
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

} // namespace taglib_android::internal
