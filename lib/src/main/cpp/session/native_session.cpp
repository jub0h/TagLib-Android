#include "native_bridge_internal.h"

#include "mod/modtag.h"
#include "matroska/matroskatag.h"

namespace taglib_android::internal {

NativeSession::NativeSession(
        ScopedFd sourceDescriptor,
        std::unique_ptr<taglib_android::CheckedFdIOStream> stream,
        std::unique_ptr<TagLib::File> file,
        Format format,
        const struct stat &initialStatus,
        jlong maxMetadataBytes,
        jint maxTextFieldBytes,
        jint maxTextFields,
        jlong maxArtworkBytes,
        jint maxArtworkCount,
        jlong maxTotalArtworkBytes,
        jint maxArtworkMimeBytes,
        jint maxArtworkDescriptionBytes,
        jlong maxAttachmentBytes,
        jint maxAttachmentCount,
        jlong maxTotalAttachmentBytes,
        taglib_android::ContainerBudgetState containerBudget,
        taglib_android::CompressionBudgetState compressionBudget,
        taglib_android::ScanBudgetLimits scanLimits,
        size_t maxSingleReadBytes,
        jint matroskaReadStyle,
        jint audioPropertiesReadStyle
)
        : sourceDescriptor_(std::move(sourceDescriptor)),
          stream_(std::move(stream)),
          file_(std::move(file)),
          format_(format),
          initialStatus_(initialStatus),
          maxMetadataBytes_(static_cast<uint64_t>(maxMetadataBytes)),
          maxTextFieldBytes_(static_cast<uint64_t>(maxTextFieldBytes)),
          maxTextFields_(static_cast<uint64_t>(maxTextFields)),
          maxArtworkBytes_(static_cast<uint64_t>(maxArtworkBytes)),
          maxArtworkCount_(static_cast<uint64_t>(maxArtworkCount)),
          maxTotalArtworkBytes_(static_cast<uint64_t>(maxTotalArtworkBytes)),
          maxArtworkMimeBytes_(static_cast<uint64_t>(maxArtworkMimeBytes)),
          maxArtworkDescriptionBytes_(static_cast<uint64_t>(maxArtworkDescriptionBytes)),
          maxAttachmentBytes_(static_cast<uint64_t>(maxAttachmentBytes)),
          maxAttachmentCount_(static_cast<uint64_t>(maxAttachmentCount)),
          maxTotalAttachmentBytes_(static_cast<uint64_t>(maxTotalAttachmentBytes)),
          containerBudget_(std::move(containerBudget)),
          compressionBudget_(std::move(compressionBudget)),
          scanLimits_(scanLimits),
          maxSingleReadBytes_(maxSingleReadBytes),
          matroskaReadStyle_(matroskaReadStyle),
          audioPropertiesReadStyle_(audioPropertiesReadStyle),
          matroskaTagMutationSafe_(false),
          matroskaTagsModified_(false),
          matroskaChaptersModified_(false),
          matroskaAttachmentsModified_(false),
          saved_(false),
          saveCompleted_(false),
          hasMutations_(false),
          streamBytesReadBase_(0U),
          streamReadCallsBase_(0U),
          streamSeekCallsBase_(0U),
          artworkCount_(0U),
          artworkBytesTransferred_(0U),
          contentPublished_(false),
          contentPublicationStatus_{},
          writeFailed_(false),
          mp4TagStripPending_(false),
          closed_(false) {
    sourcePresentTagTypes_ = detectPresentTagTypes();
    if (format_ == Format::MATROSKA) {
        auto *matroskaFile = dynamic_cast<TagLib::Matroska::File *>(file_.get());
        auto *matroskaTag = matroskaFile != nullptr ? matroskaFile->tag(false) : nullptr;
        matroskaSourceHadTags_ = matroskaTag != nullptr;
        matroskaSourceHadChapters_ = matroskaFile != nullptr
                && matroskaFile->hasChapterElement();
        matroskaSourceHadAttachments_ = matroskaFile != nullptr
                && matroskaFile->hasAttachmentElement();
        // File::complexPropertyKeys() calls tag() and lazily creates an empty
        // Tag when the source has no Tags element. Inspect the existing Tag
        // directly so capability discovery never changes the parsed source.
        matroskaSourceHadOtherComplexElements_ = matroskaTag != nullptr
                && !matroskaTag->complexPropertyKeys().isEmpty();
        const bool hasOtherComplexElements = matroskaSourceHadAttachments_
                || matroskaSourceHadChapters_ || matroskaSourceHadOtherComplexElements_;
        // TagLib's FAST Matroska reader scans at most the first 512 KiB of the
        // Segment. A Tags/Attachments/Chapters element beyond that boundary
        // would be invisible to the eligibility probe, so large FAST sessions
        // must not enter the serializer. AVERAGE and ACCURATE scan the Segment.
        constexpr uint64_t kMatroskaFastScanLimitBytes = 512ULL * 1024ULL;
        matroskaFastScanMayBeIncomplete_ = matroskaFile != nullptr
                && matroskaReadStyle_ == 0
                && static_cast<uint64_t>(matroskaFile->length())
                        > kMatroskaFastScanLimitBytes;
        matroskaTagMutationSafe_ = matroskaFile != nullptr
                && !matroskaSourceHadTags_ && !hasOtherComplexElements
                && !matroskaFastScanMayBeIncomplete_;
    }
    if (format_ == Format::DSF) {
        auto *dsfFile = dynamic_cast<TagLib::DSF::File *>(file_.get());
        dsfHasPersistedId3v2Frames_ = dsfFile != nullptr && dsfFile->tag() != nullptr
                && !dsfFile->tag()->isEmpty();
    }
}


NativeSession::~NativeSession() {
    closeResources();
}


std::mutex &NativeSession::mutex() {
    return mutex_;
}


const struct stat &NativeSession::sourceIdentity() const {
    return initialStatus_;
}


Format NativeSession::format() const {
    return format_;
}


void NativeSession::ensureOpen(const char *operation) const {
    if (closed_ || sourceDescriptor_.get() < 0 || file_ == nullptr || stream_ == nullptr) {
        throw NativeFailure(
                kSessionClosed,
                operation,
                "The native audio session is closed.",
                0, {}, -1, -1, false, NativeFailureStage::Prevalidation
        );
    }
    if (writeFailed_) {
        throw NativeFailure(
                kWriteFailed,
                operation,
                "The Working Copy is no longer trusted after a previous write failure; close this session.",
                0, {}, -1, -1, false, NativeFailureStage::Prevalidation
        );
    }
}


void NativeSession::verifyStream(const char *operation) {
    verifyBudgetState(operation);
    if (stream_->hasError()) {
        throwStreamFailure(operation, *stream_);
    }

    verifySourceUnchanged(operation);
}


void NativeSession::verifySourceUnchanged(const char *operation) {
    struct stat currentStatus {};
    if (sourceDescriptor_.get() < 0
            || ::fstat(sourceDescriptor_.get(), &currentStatus) != 0) {
        throw NativeFailure(
                kReadFailed,
                operation,
                "Unable to verify the audio source.",
                errno
        );
    }

    if (currentStatus.st_dev != initialStatus_.st_dev
            || currentStatus.st_ino != initialStatus_.st_ino
            || currentStatus.st_size != initialStatus_.st_size
            || currentStatus.st_mtime != initialStatus_.st_mtime
            || currentStatus.st_ctime != initialStatus_.st_ctime
            || currentStatus.st_mtim.tv_nsec != initialStatus_.st_mtim.tv_nsec
            || currentStatus.st_ctim.tv_nsec != initialStatus_.st_ctim.tv_nsec) {
        throw NativeFailure(
                kSourceChanged,
                operation,
                "The audio source changed while it was being parsed."
        );
    }
}


void NativeSession::verifyBudgetState(const char *operation) const {
    if (containerBudget_.resourceLimitExceeded) {
        throw NativeFailure(kResourceLimit, operation, containerBudget_.detail, 0,
                containerBudget_.resourceName, containerBudget_.actualValue,
                containerBudget_.maximumValue);
    }
    if (compressionBudget_.failure == taglib_android::CompressionFailure::ResourceLimit) {
        throw NativeFailure(kResourceLimit, operation, compressionBudget_.detail, 0,
                compressionBudget_.resourceName, compressionBudget_.actualValue,
                compressionBudget_.maximumValue);
    }
    if (compressionBudget_.failure == taglib_android::CompressionFailure::InvalidData) {
        throw NativeFailure(kParserIncomplete, operation, compressionBudget_.detail);
    }
}


taglib_android::ContainerBudgetState &NativeSession::containerBudgetState() { return containerBudget_; }


taglib_android::CompressionBudgetState &NativeSession::compressionBudgetState() { return compressionBudget_; }


uint64_t NativeSession::containerElements() const { return containerBudget_.totalItems; }


uint64_t NativeSession::maxContainerDepthReached() const { return containerBudget_.maxDepthReached; }


uint64_t NativeSession::decompressionOperations() const { return compressionBudget_.operations; }


uint64_t NativeSession::compressedInputBytes() const { return compressionBudget_.compressedInputBytes; }


uint64_t NativeSession::expandedOutputBytes() const { return compressionBudget_.expandedOutputBytes; }


uint64_t NativeSession::artworkCount() const { return artworkCount_; }


uint64_t NativeSession::artworkBytesTransferred() const { return artworkBytesTransferred_; }


void NativeSession::recordArtworkTransfer(uint64_t bytes) {
    const uint64_t maximumMetric = static_cast<uint64_t>(std::numeric_limits<jlong>::max());
    if (artworkCount_ < maximumMetric) {
        ++artworkCount_;
    }
    if (bytes > maximumMetric - artworkBytesTransferred_) {
        artworkBytesTransferred_ = maximumMetric;
    } else {
        artworkBytesTransferred_ += bytes;
    }
}


uint64_t NativeSession::ioBytesRead() const {
    return saturatedMetricSum(streamBytesReadBase_, stream_->bytesRead());
}


uint64_t NativeSession::ioReadCalls() const {
    return saturatedMetricSum(streamReadCallsBase_, stream_->readCalls());
}


uint64_t NativeSession::ioSeekCalls() const {
    return saturatedMetricSum(streamSeekCallsBase_, stream_->seekCalls());
}


bool NativeSession::hasSessionWritePermission() const {
    return file_ != nullptr && stream_ != nullptr
            && !file_->readOnly() && !stream_->readOnly();
}


bool NativeSession::hasWritableTagSession() const {
    if (!hasSessionWritePermission()) {
        return false;
    }
    if (format_ == Format::MATROSKA) {
        return matroskaTagMutationSafe_;
    }
    return format_ != Format::SHORTEN && file_->tag() != nullptr;
}


void NativeSession::invalidateWriteState() {
    writeFailed_ = true;
    saved_ = false;
    hasMutations_ = true;
}


bool NativeSession::isWriteFailed() const {
    return writeFailed_;
}


jint NativeSession::lifecycleState() const {
    if (closed_) {
        return 5;
    }
    if (writeFailed_) {
        return 3;
    }
    if (!saveCompleted_) return hasMutations_ ? 1 : 0;
    return saved_ ? 2 : 1;
}


void NativeSession::ensureWritable(const char *operation, bool invalidateAtomSnapshot) const {
    ensureOpen(operation);
    if (format_ == Format::MATROSKA) {
        const std::string operationName(operation == nullptr ? "" : operation);
        const bool publishing = operationName == "publish"
                || operationName == "publishContentUri";
        if (file_->readOnly() || stream_->readOnly()) {
            throw NativeFailure(kReadOnly, operation,
                    publishing
                            ? "Publishing requires a Context-backed writable Working Copy."
                            : "Matroska metadata mutation requires a Context-backed writable Working Copy.");
        }
        if (!publishing && !matroskaTagMutationSafe_) {
            throw NativeFailure(kReadOnly, operation,
                    "Matroska metadata mutation is disabled because the source contains existing Tags, Chapters, attachments, or other complex elements that the supported TagLib 2.3.2 public models cannot preserve completely.");
        }
        return;
    }
    oggPageCacheValid_ = false;
    oggPageCache_.clear();
    oggStreamCache_.clear();
    if (file_->readOnly() || stream_->readOnly()) {
        throw NativeFailure(
                kReadOnly,
                operation,
                "Metadata mutation requires a Context-backed writable working copy."
        );
    }
    if (file_->tag() == nullptr) {
        throw NativeFailure(
                kReadOnly,
                operation,
                "The detected format does not expose a common metadata tag."
        );
    }
    if (format_ == Format::SHORTEN) {
        throw NativeFailure(
                kReadOnly,
                operation,
                "The Shorten format does not support metadata mutation in TagLib 2.3.2."
        );
    }
    if (invalidateAtomSnapshot && format_ == Format::MP4) {
        invalidateMp4AtomSnapshot();
    }
}




void NativeSession::ensureCommonTagRead(const char *) const {}


void NativeSession::validateTrackerNameMutation(
        const TagLib::PropertyMap &properties,
        const TagLib::StringList &removeKeys,
        const char *operation
) const {
    if (format_ != Format::MOD && format_ != Format::IT && format_ != Format::S3M) {
        return;
    }

    auto *tag = dynamic_cast<TagLib::Mod::Tag *>(file_->tag());
    if (tag == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The tracker parser did not expose its common Mod::Tag.");
    }

    for (const TagLib::String &key : removeKeys) {
        if (key.upper() == "TRACKERNAME") {
            throw NativeFailure(kInvalidArgument, operation,
                    "TRACKERNAME is derived from MOD/IT/S3M format data and cannot be removed.");
        }
    }
    for (auto it = properties.cbegin(); it != properties.cend(); ++it) {
        if (it->first.upper() != "TRACKERNAME") {
            continue;
        }
        if (it->second.size() != 1U || it->second.front() != tag->trackerName()) {
            throw NativeFailure(kInvalidArgument, operation,
                    "TRACKERNAME is derived from MOD/IT/S3M format data and is read-only.");
        }
    }
}


void NativeSession::preserveDerivedTrackerName(TagLib::PropertyMap &properties) const {
    if (format_ != Format::MOD && format_ != Format::IT && format_ != Format::S3M) {
        return;
    }
    auto *tag = dynamic_cast<TagLib::Mod::Tag *>(file_->tag());
    if (tag == nullptr) {
        return;
    }
    const TagLib::String trackerName = tag->trackerName();
    if (trackerName.isEmpty()) {
        properties.erase("TRACKERNAME");
        return;
    }
    TagLib::StringList values;
    values.append(trackerName);
    properties.replace("TRACKERNAME", values);
}


void NativeSession::invalidateMp4AtomSnapshot() const {
    mp4AtomSnapshotValid_ = false;
    mp4AtomChangesPending_ = true;
    mp4AtomSnapshot_.clear();
    if (mp4AtomSnapshotGeneration_ == std::numeric_limits<uint64_t>::max()) {
        mp4AtomSnapshotGeneration_ = 1U;
    } else {
        ++mp4AtomSnapshotGeneration_;
    }
}


uint64_t NativeSession::maxMetadataBytes() const { return maxMetadataBytes_; }


uint64_t NativeSession::maxTextFieldBytes() const { return maxTextFieldBytes_; }


uint64_t NativeSession::maxTextFields() const { return maxTextFields_; }


uint64_t NativeSession::maxArtworkBytes() const { return maxArtworkBytes_; }


uint64_t NativeSession::maxArtworkCount() const { return maxArtworkCount_; }


uint64_t NativeSession::maxTotalArtworkBytes() const { return maxTotalArtworkBytes_; }

uint64_t NativeSession::maxArtworkMimeBytes() const { return maxArtworkMimeBytes_; }

uint64_t NativeSession::maxArtworkDescriptionBytes() const { return maxArtworkDescriptionBytes_; }
uint64_t NativeSession::maxAttachmentBytes() const { return maxAttachmentBytes_; }
uint64_t NativeSession::maxAttachmentCount() const { return maxAttachmentCount_; }
uint64_t NativeSession::maxTotalAttachmentBytes() const { return maxTotalAttachmentBytes_; }


unsigned int NativeSession::maxContainerDepth() const { return containerBudget_.limits.maxContainerDepth; }


unsigned int NativeSession::maxContainerItemsPerLevel() const { return containerBudget_.limits.maxContainerItemsPerLevel; }


unsigned int NativeSession::maxTotalContainerItems() const { return containerBudget_.limits.maxTotalContainerItems; }


jint NativeSession::closeResources() {
    if (closed_) {
        return 0;
    }
    closed_ = true;

    // TagLib::File borrows IOStream; destroy the parser before either
    // descriptor. The source descriptor is retained only for identity checks.
    file_.reset();

    int firstCloseError = 0;
    if (stream_ != nullptr) {
        firstCloseError = stream_->closeDescriptor();
        stream_.reset();
    }

    if (sourceDescriptor_.get() >= 0) {
        const int descriptor = sourceDescriptor_.release();
        if (::close(descriptor) != 0 && firstCloseError == 0) {
            firstCloseError = errno;
        }
    }

    return static_cast<jint>(firstCloseError);
}


uint64_t NativeSession::saturatedMetricSum(uint64_t left, uint64_t right) {
    return right > std::numeric_limits<uint64_t>::max() - left
            ? std::numeric_limits<uint64_t>::max() : left + right;
}

} // namespace taglib_android::internal
