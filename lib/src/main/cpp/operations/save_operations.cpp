#include "native_bridge_internal.h"

#include <cstdint>
#include <limits>
#include <string>

namespace taglib_android::internal {

bool NativeSession::saveAndVerify(
        jint requestedId3v2Version,
        jint requestedMatroskaWriteStyle
) {
    ensureOpen("save");
    if (requestedId3v2Version != 0
            && requestedId3v2Version != 3 && requestedId3v2Version != 4) {
        throw NativeFailure(kInvalidArgument, "save",
                "The requested ID3v2 version must be 3 or 4.");
    }
    if (requestedMatroskaWriteStyle < 0 || requestedMatroskaWriteStyle > 3) {
        throw NativeFailure(kInvalidArgument, "save",
                "The Matroska write style is outside the supported range.");
    }
    if (requestedMatroskaWriteStyle != 0 && format_ != Format::MATROSKA) {
        throw NativeFailure(kSaveRejected, "save",
                "A Matroska write style can only be used with Matroska sessions.");
    }
    if (format_ == Format::MATROSKA) {
        if (requestedId3v2Version != 0) {
            throw NativeFailure(kSaveRejected, "save",
                    "Matroska does not use the ID3v2 versioned-save operation.");
        }
        if (file_->readOnly() || stream_->readOnly()) {
            throw NativeFailure(kReadOnly, "save",
                    "Saving requires a Context-backed writable Working Copy.");
        }
        if (!matroskaTagsModified_ && !matroskaChaptersModified_
                && !matroskaAttachmentsModified_) {
            // Keep unchanged Matroska Working Copies byte-identical. The
            // upstream serializer is entered only after a guarded Tags,
            // Chapters, or Attachments mutation.
            verifyStream("save");
            saved_ = true;
            saveCompleted_ = true;
            hasMutations_ = false;
            return false;
        }
    }
    ensureWritable("save");
    if (requestedId3v2Version != 0
            && format_ != Format::MPEG && format_ != Format::WAV
            && format_ != Format::AIFF && format_ != Format::DSF
            && format_ != Format::DSDIFF) {
        throw NativeFailure(kSaveRejected, "save",
                "The detected format does not expose a version-selectable ID3v2 save operation in TagLib 2.3.2.");
    }
    try {
        saved_ = false;
        verifyBudgetState("save");
        if (format_ == Format::MATROSKA) {
            (void) matroskaSimpleTags();
            (void) matroskaChapterEditions();
            (void) matroskaAttachments();
        }
        (void) tagSnapshot();
        if (format_ != Format::MOD && format_ != Format::IT
                && format_ != Format::S3M && format_ != Format::XM
                && format_ != Format::MATROSKA) {
            (void) artworkSnapshot("save");
        }

        if (format_ == Format::OGG_VORBIS || format_ == Format::OGG_OPUS
                || format_ == Format::OGG_SPEEX || format_ == Format::OGG_FLAC) {
            // tagSnapshot() validates the normalized properties, while this
            // Xiph-specific pass also accounts for the vendor ID and field count.
            NativeXiphCommentInfo xiphInfo;
            (void) xiphCommentInfo(&xiphInfo);
        }

        constexpr uint64_t kFlacMetadataBlockMaximum = 0x00FFFFFFULL;
        if (auto *wav = dynamic_cast<TagLib::RIFF::WAV::File *>(file_.get())) {
            // TagLib's WAV writer removes present-empty broadcast chunks on save.
            // Reject unchanged instances rather than silently losing source data.
            const bool hasBext = wavBextPresentOverride_.value_or(wav->hasBEXTData());
            if (hasBext) {
                const TagLib::ByteVector bext = wav->BEXTData();
                const uint64_t bextSize = static_cast<uint64_t>(bext.size());
                if (bext.isEmpty()) {
                    throw NativeFailure(kSaveRejected, "save",
                            "The present-empty WAV BEXT chunk cannot be preserved by TagLib 2.3.2; explicitly replace or remove it before saving.");
                }
                if (bextSize > maxMetadataBytes_) {
                    throw NativeFailure(kResourceLimit, "save",
                            "The WAV BEXT data exceeds maxMetadataBytes.", 0,
                            "maxMetadataBytes", static_cast<jlong>(bextSize),
                            static_cast<jlong>(maxMetadataBytes_));
                }
                if (bextSize > 0xFFFFFFFFULL
                        || bextSize > static_cast<uint64_t>(std::numeric_limits<jsize>::max())) {
                    throw NativeFailure(kResourceLimit, "save",
                            "The WAV BEXT data exceeds the RIFF chunk-size or JNI array limit.");
                }
            }

            const bool hasIXML = wavIXMLPresentOverride_.value_or(wav->hasiXMLData());
            if (hasIXML) {
                const std::string ixml = wav->iXMLData().to8Bit(true);
                const uint64_t ixmlSize = static_cast<uint64_t>(ixml.size());
                if (ixml.empty()) {
                    throw NativeFailure(kSaveRejected, "save",
                            "The present-empty WAV iXML chunk cannot be preserved by TagLib 2.3.2; explicitly replace or remove it before saving.");
                }
                if (ixmlSize > maxMetadataBytes_) {
                    throw NativeFailure(kResourceLimit, "save",
                            "The WAV iXML data exceeds maxMetadataBytes.", 0,
                            "maxMetadataBytes", static_cast<jlong>(ixmlSize),
                            static_cast<jlong>(maxMetadataBytes_));
                }
                if (ixmlSize > maxTextFieldBytes_) {
                    throw NativeFailure(kResourceLimit, "save",
                            "The WAV iXML data exceeds maxTextFieldBytes.", 0,
                            "maxTextFieldBytes", static_cast<jlong>(ixmlSize),
                            static_cast<jlong>(maxTextFieldBytes_));
                }
                if (ixmlSize > 0xFFFFFFFFULL
                        || ixmlSize > static_cast<uint64_t>(std::numeric_limits<jsize>::max())) {
                    throw NativeFailure(kResourceLimit, "save",
                            "The WAV iXML data exceeds the RIFF chunk-size or JNI string limit.");
                }
                if (ixml.find('\0') != std::string::npos) {
                    throw NativeFailure(kSaveRejected, "save",
                            "The existing WAV iXML data contains an embedded NUL character.");
                }
            }
        }

        if (auto *oggFlac = dynamic_cast<TagLib::Ogg::FLAC::File *>(file_.get())) {
            if (!oggFlac->hasXiphComment()) {
                throw NativeFailure(kSaveRejected, "save",
                        "TagLib 2.3.2 cannot save Ogg FLAC files without an existing Vorbis-comment packet.");
            }
            const TagLib::ByteVector renderedComment = oggFlac->tag()->render(false);
            if (static_cast<uint64_t>(renderedComment.size()) > kFlacMetadataBlockMaximum) {
                throw NativeFailure(kSaveRejected, "save",
                        "The Ogg FLAC comment packet exceeds the format limit; saving was rejected to prevent TagLib from removing embedded pictures.");
            }
        }
        if (auto *flac = dynamic_cast<TagLib::FLAC::File *>(file_.get())) {
            TagLib::Ogg::XiphComment *xiphComment = flac->xiphComment(true);
            if (!flac->hasXiphComment()) {
                TagLib::Tag::duplicate(flac->tag(), xiphComment, false);
            }
            const TagLib::ByteVector renderedComment = xiphComment->render(false);
            if (static_cast<uint64_t>(renderedComment.size()) > kFlacMetadataBlockMaximum) {
                throw NativeFailure(kSaveRejected, "save",
                        "The FLAC Vorbis-comment block exceeds the format limit.");
            }
            for (TagLib::FLAC::Picture *picture : flac->pictureList()) {
                if (picture != nullptr && static_cast<uint64_t>(picture->render().size())
                        > kFlacMetadataBlockMaximum) {
                    throw NativeFailure(kSaveRejected, "save",
                            "A FLAC picture block exceeds the format limit; saving was rejected to prevent TagLib from silently dropping it.");
                }
            }
            const TagLib::ByteVector bextData = flac->BEXTData();
            const TagLib::ByteVector xmlData = flac->iXMLData().data(TagLib::String::UTF8);
            if ((!bextData.isEmpty() && static_cast<uint64_t>(bextData.size()) + 12ULL
                        > kFlacMetadataBlockMaximum)
                    || (!xmlData.isEmpty() && static_cast<uint64_t>(xmlData.size()) + 12ULL
                        > kFlacMetadataBlockMaximum)) {
                throw NativeFailure(kSaveRejected, "save",
                        "A FLAC broadcast-metadata block exceeds the format limit.");
            }
        }

        TagLib::ID3v2::Tag *id3v2Tag = id3v2TagIfPresent();
        if (id3v2Tag != nullptr) {
            // AIFF and DSF save remove the source ID3 metadata when their tag is
            // empty, without rendering the original header or frames. Those
            // source-only flags do not need to survive a complete tag removal.
            const bool removingEmptyTag =
                    (format_ == Format::AIFF || format_ == Format::DSF)
                    && id3v2Tag->isEmpty();
            if (!removingEmptyTag) {
                const TagLib::ID3v2::Header *header = id3v2Tag->header();
                if (header != nullptr && (header->unsynchronisation()
                        || header->extendedHeader() || header->footerPresent()
                        || header->revisionNumber() != 0U)) {
                    throw NativeFailure(kSaveRejected, "save",
                            "Saving this ID3v2 tag was rejected because TagLib 2.3.2 cannot preserve its revision number, tag-level unsynchronisation, extended header, or footer.");
                }
                if (header != nullptr) {
                    for (const TagLib::ID3v2::Frame *frame : id3v2Tag->frameList()) {
                        if (frame != nullptr && frame->frameID().size() != 4U) {
                            throw NativeFailure(kSaveRejected, "save",
                                    "Saving this ID3v2 tag was rejected because TagLib 2.3.2 would discard a frame whose identifier is not four bytes.");
                        }
                        if (frame != nullptr && frame->header() != nullptr) {
                            const TagLib::ID3v2::Frame::Header *frameHeader = frame->header();
                            if (frameHeader->tagAlterPreservation()) {
                                throw NativeFailure(kSaveRejected, "save",
                                        "Saving this ID3v2 tag was rejected because TagLib 2.3.2 would discard a frame marked for removal when the tag is altered.");
                            }
                            if (frameHeader->fileAlterPreservation() || frameHeader->readOnly()
                                    || frameHeader->groupingIdentity() || frameHeader->compression()
                                    || frameHeader->encryption() || frameHeader->unsynchronisation()
                                    || frameHeader->dataLengthIndicator()) {
                                throw NativeFailure(kSaveRejected, "save",
                                        "Saving this ID3v2 tag was rejected because TagLib 2.3.2 clears ID3v2 frame status/format flags when rendering frames.");
                            }
                        }
                    }
                }
            }
        }

        const auto *dsfFile = format_ == Format::DSF
                ? dynamic_cast<TagLib::DSF::File *>(file_.get()) : nullptr;
        const bool skipEmptyDsfSave = dsfFile != nullptr
                && dsfFile->tag() != nullptr
                && dsfFile->tag()->isEmpty()
                && !dsfHasPersistedId3v2Frames_;

        bool saveAccepted = false;
        {
            taglib_android::ScopedContainerBudget containerScope(containerBudget_);
            taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
            if (skipEmptyDsfSave) {
                // DSF::File::save() truncates at the declared file size even
                // when no metadata exists. Avoid rewriting an unchanged empty
                // tag so undeclared trailing bytes are not discarded.
                saveAccepted = true;
            } else if (requestedId3v2Version == 0) {
                if (format_ == Format::MATROSKA) {
                    auto *matroskaFile = dynamic_cast<TagLib::Matroska::File *>(file_.get());
                    if (matroskaFile == nullptr) {
                        throw NativeFailure(kInvalidFile, "save",
                                "The Matroska parser is unavailable during serialization.");
                    }
                    if (requestedMatroskaWriteStyle == 0) {
                        saveAccepted = matroskaFile->save();
                    } else {
                        const auto style = static_cast<TagLib::Matroska::WriteStyle>(
                                requestedMatroskaWriteStyle - 1);
                        saveAccepted = matroskaFile->save(style);
                    }
                } else {
                    saveAccepted = file_->save();
                }
            } else {
                const TagLib::ID3v2::Version version = requestedId3v2Version == 3
                        ? TagLib::ID3v2::v3 : TagLib::ID3v2::v4;
                switch (format_) {
                    case Format::MPEG: {
                        auto *file = dynamic_cast<TagLib::MPEG::File *>(file_.get());
                        saveAccepted = file != nullptr && file->save(
                                TagLib::MPEG::File::AllTags,
                                TagLib::MPEG::File::StripOthers,
                                version,
                                TagLib::MPEG::File::Duplicate);
                        break;
                    }
                    case Format::WAV: {
                        auto *file = dynamic_cast<TagLib::RIFF::WAV::File *>(file_.get());
                        saveAccepted = file != nullptr && file->save(
                                TagLib::RIFF::WAV::File::AllTags,
                                TagLib::RIFF::WAV::File::StripOthers,
                                version);
                        break;
                    }
                    case Format::AIFF: {
                        auto *file = dynamic_cast<TagLib::RIFF::AIFF::File *>(file_.get());
                        saveAccepted = file != nullptr && file->save(version);
                        break;
                    }
                    case Format::DSF: {
                        auto *file = dynamic_cast<TagLib::DSF::File *>(file_.get());
                        saveAccepted = file != nullptr && file->save(version);
                        break;
                    }
                    case Format::DSDIFF: {
                        auto *file = dynamic_cast<TagLib::DSDIFF::File *>(file_.get());
                        saveAccepted = file != nullptr && file->save(
                                TagLib::DSDIFF::File::AllTags,
                                TagLib::File::StripOthers,
                                version);
                        break;
                    }
                    case Format::MATROSKA:
                        saveAccepted = false;
                        break;
                    case Format::FLAC:
                    case Format::OGG_OPUS:
                    case Format::OGG_VORBIS:
                    case Format::OGG_FLAC:
                    case Format::MP4:
                    case Format::APE:
                    case Format::ASF:
                    case Format::MPC:
                    case Format::OGG_SPEEX:
                    case Format::SHORTEN:
                    case Format::TRUEAUDIO:
                    case Format::WAVPACK:
                    case Format::MOD:
                    case Format::IT:
                    case Format::S3M:
                    case Format::XM:
                        throw NativeFailure(kSaveRejected, "save",
                                "The detected format does not expose a version-selectable ID3v2 save operation in TagLib 2.3.2.");
                }
            }
        }
        verifyBudgetState("save");
        if (stream_->hasError()) {
            throwStreamFailure("save", *stream_);
        }
        if (!saveAccepted) {
            throw NativeFailure(kSaveRejected, "save",
                    "TagLib rejected saving this format or metadata state.",
                    0, {}, -1, -1, false, NativeFailureStage::Writer);
        }
        if (format_ == Format::MP4 && mp4TagStripPending_) {
            auto *mp4File = dynamic_cast<TagLib::MP4::File *>(file_.get());
            if (mp4File == nullptr || !mp4File->strip(TagLib::MP4::File::MP4)
                    || mp4File->hasMP4Tag() || !verifyMp4TagStripped()) {
                throw NativeFailure(kWriteFailed, "save",
                        "The pending MP4 metadata strip could not be re-applied and verified after TagLib save.");
            }
            verifyStream("save");
        }
        constexpr uint64_t kId3v2MaximumBodySize = 0x0FFFFFFFULL;
        if (TagLib::ID3v2::Tag *savedId3v2Tag = id3v2TagIfPresent()) {
            const uint64_t renderedBodySize =
                    static_cast<uint64_t>(savedId3v2Tag->header()->tagSize());
            if (renderedBodySize > kId3v2MaximumBodySize) {
                throw NativeFailure(kSaveRejected, "save",
                        "The rendered ID3v2 body exceeds the 28-bit synchsafe size limit; the Working Copy will not be published.",
                        0, "maxId3v2TagBodyBytes",
                        static_cast<jlong>(renderedBodySize),
                        static_cast<jlong>(kId3v2MaximumBodySize),
                        false, NativeFailureStage::Writer);
            }
        }
        int syncResult;
        do {
            syncResult = ::fsync(stream_->descriptor());
        } while (syncResult != 0 && errno == EINTR);
        if (syncResult != 0) {
            const int error = errno;
            throw NativeFailure(writeFailureCode(error),
                    "save", "Unable to synchronize the saved working copy.", error,
                    {}, -1, -1, false, NativeFailureStage::StreamIo);
        }

        const uint64_t consumedScanBytes = saturatedMetricSum(streamBytesReadBase_, stream_->bytesRead());
        const uint64_t consumedScanReads = saturatedMetricSum(streamReadCallsBase_, stream_->readCalls());
        const uint64_t consumedScanSeeks = saturatedMetricSum(streamSeekCallsBase_, stream_->seekCalls());
        if (consumedScanBytes >= scanLimits_.maxScanBytes
                || consumedScanReads >= scanLimits_.maxScanReadOperations
                || consumedScanSeeks >= scanLimits_.maxScanSeekOperations) {
            const char *resource = consumedScanBytes >= scanLimits_.maxScanBytes
                    ? "maxScanBytes"
                    : (consumedScanReads >= scanLimits_.maxScanReadOperations
                            ? "maxScanReadOperations" : "maxScanSeekOperations");
            const uint64_t actual = std::string(resource) == "maxScanBytes"
                    ? consumedScanBytes : (std::string(resource) == "maxScanReadOperations"
                            ? consumedScanReads : consumedScanSeeks);
            const uint64_t maximum = std::string(resource) == "maxScanBytes"
                    ? scanLimits_.maxScanBytes : (std::string(resource) == "maxScanReadOperations"
                            ? scanLimits_.maxScanReadOperations : scanLimits_.maxScanSeekOperations);
            throw NativeFailure(kResourceLimit, "save",
                    "The session scan budget is exhausted before saved-file validation.", 0,
                    resource, static_cast<jlong>(actual), static_cast<jlong>(maximum));
        }
        taglib_android::ScanBudgetLimits remainingScanLimits;
        remainingScanLimits.maxScanBytes = scanLimits_.maxScanBytes - consumedScanBytes;
        remainingScanLimits.maxScanReadOperations = scanLimits_.maxScanReadOperations - consumedScanReads;
        remainingScanLimits.maxScanSeekOperations = scanLimits_.maxScanSeekOperations - consumedScanSeeks;

        const int duplicate = duplicateDescriptor(stream_->descriptor());
        if (duplicate < 0) {
            const int error = errno;
            throw NativeFailure(kWriteFailed, "save",
                    "Unable to reopen the saved working copy for validation.", error,
                    {}, -1, -1, false, NativeFailureStage::Reopen);
        }
        ScopedFd duplicateGuard(duplicate);
        auto validationStream = std::make_unique<taglib_android::CheckedFdIOStream>(
                duplicateGuard.get(), false, maxSingleReadBytes_, remainingScanLimits);
        (void) duplicateGuard.release();
        if (!validationStream->isOpen() || validationStream->hasError()) {
            const int error = validationStream->errorNumber();
            throw NativeFailure(kWriteFailed, "save",
                    "Unable to initialize the saved working-copy validation stream.", error,
                    {}, -1, -1, false, NativeFailureStage::Reopen);
        }

        taglib_android::ContainerBudgetState validationContainer = containerBudget_;
        validationContainer.resourceLimitExceeded = false;
        validationContainer.resourceName.clear();
        validationContainer.detail.clear();
        validationContainer.actualValue = -1;
        validationContainer.maximumValue = -1;
        taglib_android::CompressionBudgetState validationCompression = compressionBudget_;
        validationCompression.failure = taglib_android::CompressionFailure::None;
        validationCompression.resourceName.clear();
        validationCompression.detail.clear();
        validationCompression.actualValue = -1;
        validationCompression.maximumValue = -1;
        Format validatedFormat = format_;
        std::unique_ptr<TagLib::File> validationFile;
        TagLib::AudioProperties *validatedAudioProperties = nullptr;
        {
            taglib_android::ScopedContainerBudget containerScope(validationContainer);
            taglib_android::ScopedCompressionBudget compressionScope(validationCompression);
            validationFile = createParser(
                    validationStream.get(), &validatedFormat,
                    matroskaReadStyle_, audioPropertiesReadStyle_);
            if (validationFile != nullptr && validationFile->isOpen() && validationFile->isValid()) {
                validatedAudioProperties = validationFile->audioProperties();
            }
        }
        containerBudget_ = std::move(validationContainer);
        compressionBudget_ = std::move(validationCompression);
        if (containerBudget_.resourceLimitExceeded) {
            throw NativeFailure(kResourceLimit, "save", containerBudget_.detail, 0,
                    containerBudget_.resourceName, containerBudget_.actualValue,
                    containerBudget_.maximumValue);
        }
        if (compressionBudget_.failure == taglib_android::CompressionFailure::ResourceLimit) {
            throw NativeFailure(kResourceLimit, "save", compressionBudget_.detail, 0,
                    compressionBudget_.resourceName, compressionBudget_.actualValue,
                    compressionBudget_.maximumValue);
        }
        if (compressionBudget_.failure == taglib_android::CompressionFailure::InvalidData) {
            throw NativeFailure(kParserIncomplete, "save", compressionBudget_.detail,
                    0, {}, -1, -1, false, NativeFailureStage::Reopen);
        }
        if (validationStream->hasError()) {
            throwStreamFailure("validateSavedCopy", *validationStream);
        }
        if (validationFile == nullptr || !validationFile->isOpen()
                || !validationFile->isValid() || validatedFormat != format_
                || validatedAudioProperties == nullptr) {
            throw NativeFailure(kInvalidFile, "save",
                    "The saved working copy failed TagLib parser validation.",
                    0, {}, -1, -1, false, NativeFailureStage::Reopen);
        }

        file_.reset();
        if (stream_ != nullptr) {
            streamBytesReadBase_ = saturatedMetricSum(streamBytesReadBase_, stream_->bytesRead());
            streamReadCallsBase_ = saturatedMetricSum(streamReadCallsBase_, stream_->readCalls());
            streamSeekCallsBase_ = saturatedMetricSum(streamSeekCallsBase_, stream_->seekCalls());
            const int closeError = stream_->closeDescriptor();
            stream_.reset();
            if (closeError != 0) {
                throw NativeFailure(kWriteFailed, "save",
                        "Unable to release the previous working-copy stream.", closeError,
                        {}, -1, -1, false, NativeFailureStage::Reopen);
            }
        }
        stream_ = std::move(validationStream);
        file_ = std::move(validationFile);
        saved_ = true;
        saveCompleted_ = true;
        hasMutations_ = false;
        matroskaTagsModified_ = false;
        matroskaChaptersModified_ = false;
        matroskaAttachmentsModified_ = false;
        dsfId3v2TagCreated_ = false;
        if (format_ == Format::DSF) {
            auto *savedDsfFile = dynamic_cast<TagLib::DSF::File *>(file_.get());
            dsfHasPersistedId3v2Frames_ = savedDsfFile != nullptr
                    && savedDsfFile->tag() != nullptr && !savedDsfFile->tag()->isEmpty();
        }
        wavBextPresentOverride_.reset();
        wavIXMLPresentOverride_.reset();
        mp4AtomChangesPending_ = false;
        mp4AtomSnapshotValid_ = false;
        mp4AtomSnapshot_.clear();
        return true;
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

} // namespace taglib_android::internal
