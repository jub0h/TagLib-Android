#include "native_bridge_internal.h"

namespace taglib_android::internal {

bool NativeSession::xiphCommentInfo(NativeXiphCommentInfo *result) {
    const char *operation = "xiphCommentInfo";
    ensureOpen(operation);
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The XiphComment result destination must not be null.");
    }

    const std::vector<std::string> available = availableTagTypes();
    if (std::find(available.begin(), available.end(), "XIPH_COMMENT") == available.end()) {
        verifyStream(operation);
        return false;
    }
    auto *tag = dynamic_cast<TagLib::Ogg::XiphComment *>(
            tagForTypeIfPresent("XIPH_COMMENT", operation));
    if (tag == nullptr) {
        verifyStream(operation);
        return false;
    }

    uint64_t metadataBytes = 0U;
    uint64_t metadataStrings = 0U;
    uint64_t textValueCount = 0U;
    auto accountText = [&](const TagLib::String &value, bool countAsField) {
        const std::string utf8 = value.to8Bit(true);
        const uint64_t size = static_cast<uint64_t>(utf8.size());
        if (size > maxTextFieldBytes_) {
            throw NativeFailure(kResourceLimit, operation,
                    "XiphComment text exceeded maxTextFieldBytes.", 0,
                    "maxTextFieldBytes", static_cast<jlong>(size),
                    static_cast<jlong>(maxTextFieldBytes_));
        }
        if (size > maxMetadataBytes_ - std::min(metadataBytes, maxMetadataBytes_)) {
            const uint64_t attempted = size > std::numeric_limits<uint64_t>::max() - metadataBytes
                    ? std::numeric_limits<uint64_t>::max() : metadataBytes + size;
            throw NativeFailure(kResourceLimit, operation,
                    "XiphComment metadata exceeded maxMetadataBytes.", 0,
                    "maxMetadataBytes", static_cast<jlong>(attempted),
                    static_cast<jlong>(maxMetadataBytes_));
        }
        metadataBytes += size;
        if (countAsField && ++metadataStrings > maxTextFields_) {
            throw NativeFailure(kResourceLimit, operation,
                    "XiphComment metadata exceeded maxTextFields.", 0,
                    "maxTextFields", static_cast<jlong>(metadataStrings),
                    static_cast<jlong>(maxTextFields_));
        }
        return utf8;
    };

    NativeXiphCommentInfo snapshot;
    snapshot.vendorId = accountText(tag->vendorID(), false);
    const TagLib::Ogg::FieldListMap &fields = tag->fieldListMap();
    for (auto iterator = fields.cbegin(); iterator != fields.cend(); ++iterator) {
        (void) accountText(iterator->first, true);
        const uint64_t valueCount = static_cast<uint64_t>(iterator->second.size());
        if (valueCount > maxTextFields_ - std::min(textValueCount, maxTextFields_)) {
            const uint64_t attempted = valueCount > std::numeric_limits<uint64_t>::max() - textValueCount
                    ? std::numeric_limits<uint64_t>::max() : textValueCount + valueCount;
            throw NativeFailure(kResourceLimit, operation,
                    "XiphComment values exceeded maxTextFields.", 0,
                    "maxTextFields", static_cast<jlong>(attempted),
                    static_cast<jlong>(maxTextFields_));
        }
        textValueCount += valueCount;
        for (const TagLib::String &value : iterator->second) {
            (void) accountText(value, true);
        }
    }

    snapshot.fieldCount = static_cast<uint64_t>(tag->fieldCount());
    if (snapshot.fieldCount < textValueCount) {
        throw NativeFailure(kParserIncomplete, operation,
                "TagLib returned an inconsistent XiphComment field count.");
    }
    const uint64_t pictureCount = snapshot.fieldCount - textValueCount;
    if (pictureCount > maxArtworkCount_) {
        throw NativeFailure(kResourceLimit, operation,
                "XiphComment picture records exceeded maxArtworkCount.", 0,
                "maxArtworkCount", static_cast<jlong>(pictureCount),
                static_cast<jlong>(maxArtworkCount_));
    }

    *result = std::move(snapshot);
    verifyStream(operation);
    return true;
}


bool NativeSession::vorbisAudioProperties(NativeVorbisAudioProperties *result) {
    const char *operation = "vorbisAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The Vorbis audio properties destination must not be null.");
    }
    auto *file = dynamic_cast<TagLib::Ogg::Vorbis::File *>(file_.get());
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
    result->vorbisVersion = properties->vorbisVersion();
    result->bitrateMaximum = properties->bitrateMaximum();
    result->bitrateNominal = properties->bitrateNominal();
    result->bitrateMinimum = properties->bitrateMinimum();
    verifyStream(operation);
    return true;
}


bool NativeSession::opusAudioProperties(NativeOpusAudioProperties *result) {
    const char *operation = "opusAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The Opus audio properties destination must not be null.");
    }
    auto *file = dynamic_cast<TagLib::Ogg::Opus::File *>(file_.get());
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
    result->opusVersion = properties->opusVersion();
    result->inputSampleRate = properties->inputSampleRate();
    result->outputGain = properties->outputGain();
    verifyStream(operation);
    return true;
}


bool NativeSession::speexAudioProperties(NativeSpeexAudioProperties *result) {
    const char *operation = "speexAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The Speex audio properties destination must not be null.");
    }
    auto *file = dynamic_cast<TagLib::Ogg::Speex::File *>(file_.get());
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
    result->speexVersion = properties->speexVersion();
    result->bitrateNominal = properties->bitrateNominal();
    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
