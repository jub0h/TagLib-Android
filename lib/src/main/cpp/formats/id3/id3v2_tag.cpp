#include "native_bridge_internal.h"

namespace taglib_android::internal {

TagLib::ID3v2::Tag *NativeSession::id3v2TagIfPresent() const {
    switch (format_) {
        case Format::MPEG: {
            auto *file = dynamic_cast<TagLib::MPEG::File *>(file_.get());
            return file == nullptr ? nullptr : file->ID3v2Tag(false);
        }
        case Format::FLAC: {
            auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
            return file == nullptr ? nullptr : file->ID3v2Tag(false);
        }
        case Format::WAV: {
            auto *file = dynamic_cast<TagLib::RIFF::WAV::File *>(file_.get());
            if (file == nullptr) return nullptr;
            TagLib::ID3v2::Tag *tag = file->ID3v2Tag();
            return tag != nullptr && (file->hasID3v2Tag() || !tag->isEmpty())
                    ? tag : nullptr;
        }
        case Format::AIFF: {
            auto *file = dynamic_cast<TagLib::RIFF::AIFF::File *>(file_.get());
            if (file == nullptr) return nullptr;
            TagLib::ID3v2::Tag *tag = file->tag();
            return tag != nullptr && (file->hasID3v2Tag() || !tag->isEmpty())
                    ? tag : nullptr;
        }
        case Format::DSDIFF: {
            auto *file = dynamic_cast<TagLib::DSDIFF::File *>(file_.get());
            if (file == nullptr) return nullptr;
            TagLib::ID3v2::Tag *tag = file->ID3v2Tag();
            return tag != nullptr && (file->hasID3v2Tag()
                    || dsdiffId3v2TagCreated_ || !tag->isEmpty()) ? tag : nullptr;
        }
        case Format::DSF: {
            auto *file = dynamic_cast<TagLib::DSF::File *>(file_.get());
            if (file == nullptr) return nullptr;
            TagLib::ID3v2::Tag *tag = file->tag();
            return tag != nullptr && (!tag->isEmpty() || dsfId3v2TagCreated_)
                    ? tag : nullptr;
        }
        case Format::TRUEAUDIO: {
            auto *file = dynamic_cast<TagLib::TrueAudio::File *>(file_.get());
            return file == nullptr ? nullptr : file->ID3v2Tag(false);
        }
        case Format::OGG_OPUS:
        case Format::OGG_VORBIS:
        case Format::OGG_FLAC:
        case Format::MP4:
        case Format::APE:
        case Format::ASF:
        case Format::MPC:
        case Format::OGG_SPEEX:
        case Format::SHORTEN:
        case Format::WAVPACK:
        case Format::MOD:
        case Format::IT:
        case Format::S3M:
        case Format::XM:
        case Format::MATROSKA:
            return nullptr;
    }
    return nullptr;
}


bool NativeSession::id3v2TagInfo(NativeId3v2Info *result) {
    ensureOpen("id3v2TagInfo");
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, "id3v2TagInfo",
                "The ID3v2 information destination is invalid.");
    }
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("id3v2TagInfo");
    TagLib::ID3v2::Tag *tag = id3v2TagIfPresent();
    if (tag == nullptr) return false;

    const TagLib::ID3v2::Header *header = tag->header();
    if (header == nullptr) return false;
    result->majorVersion = static_cast<jint>(header->majorVersion());
    result->revisionNumber = static_cast<jint>(header->revisionNumber());
    result->unsynchronisation = header->unsynchronisation();
    result->hasExtendedHeader = header->extendedHeader();
    result->experimentalIndicator = header->experimentalIndicator();
    result->footerPresent = header->footerPresent();
    result->tagSizeBytes = static_cast<jlong>(header->tagSize());
    result->completeTagSizeBytes = static_cast<jlong>(header->completeTagSize());
    if (result->hasExtendedHeader) {
        const TagLib::ID3v2::ExtendedHeader *extended = tag->extendedHeader();
        if (extended != nullptr && extended->size() > 0U) {
            result->extendedHeaderSizeBytes = static_cast<jint>(extended->size());
        }
    } else {
        result->extendedHeaderSizeBytes = 0;
    }

    uint64_t frameBytes = 0U;
    bool paddingReliable = !result->unsynchronisation;
    for (const TagLib::ID3v2::Frame *frame : tag->frameList()) {
        if (frame == nullptr) continue;
        if (result->frameIdsInOrder.size() >= maxTextFields_) {
            throw NativeFailure(kResourceLimit, "id3v2TagInfo",
                    "The ID3v2 frame list exceeds the session metadata item budget.", 0,
                    "maxTextFields", static_cast<jlong>(result->frameIdsInOrder.size() + 1U),
                    static_cast<jlong>(maxTextFields_));
        }
        const TagLib::ByteVector frameId = frame->frameID();
        result->frameIdsInOrder.push_back(
                TagLib::String(frameId, TagLib::String::Latin1).to8Bit(true));
        if (frame->header()->unsynchronisation()
                || frame->header()->version() != header->majorVersion()) {
            paddingReliable = false;
        }
        const uint64_t frameSize = static_cast<uint64_t>(frame->size())
                + static_cast<uint64_t>(frame->headerSize());
        if (frameSize > std::numeric_limits<uint64_t>::max() - frameBytes) {
            frameBytes = std::numeric_limits<uint64_t>::max();
        } else {
            frameBytes += frameSize;
        }
    }

    const uint64_t extendedBytes = result->extendedHeaderSizeBytes < 0
            ? std::numeric_limits<uint64_t>::max()
            : static_cast<uint64_t>(result->extendedHeaderSizeBytes);
    const uint64_t declaredBody = static_cast<uint64_t>(header->tagSize());
    if (paddingReliable && extendedBytes <= declaredBody
            && frameBytes <= declaredBody - extendedBytes) {
        result->paddingBytes = static_cast<jlong>(declaredBody - extendedBytes - frameBytes);
    }
    verifyStream("id3v2TagInfo");
    return true;
}

} // namespace taglib_android::internal
