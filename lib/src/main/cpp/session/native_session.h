#pragma once

#include <jni.h>

#include <array>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <sys/stat.h>
#include <vector>

#include "tag.h"
#include "tbytevector.h"
#include "tfile.h"
#include "tpropertymap.h"
#include "tstring.h"
#include "tvariant.h"

#include "common/checked_fd_io_stream.h"
#include "common/native_failure.h"
#include "common/scoped_fd.h"
#include "common/taglib_android_compression_budget.h"
#include "common/taglib_android_container_budget.h"
#include "session/session_types.h"
#include "transport/native_dtos.h"

namespace TagLib {
class AudioProperties;
namespace ID3v2 { class Tag; }
namespace MPEG { class File; }
}

namespace taglib_android::internal {

class NativeSession final {
public:
    NativeSession(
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
    );

    ~NativeSession();

    std::mutex &mutex();

    const struct stat &sourceIdentity() const;
    Format format() const;

    void ensureOpen(const char *operation) const;

    void verifyStream(const char *operation);

    void verifySourceUnchanged(const char *operation);

    void verifyBudgetState(const char *operation) const;

    taglib_android::ContainerBudgetState &containerBudgetState();
    taglib_android::CompressionBudgetState &compressionBudgetState();
    uint64_t containerElements() const;
    uint64_t maxContainerDepthReached() const;
    uint64_t decompressionOperations() const;
    uint64_t compressedInputBytes() const;
    uint64_t expandedOutputBytes() const;
    uint64_t artworkCount() const;
    uint64_t artworkBytesTransferred() const;
    void recordArtworkTransfer(uint64_t bytes);

    TagLib::AudioProperties *audioProperties(const char *operation);

    TagLib::MPEG::File *mpegFile(const char *operation);

    bool oggContainerInfo(
            std::vector<NativeOggPageRecord> *pages,
            std::vector<NativeOggStreamRecord> *streams
    );

    bool readOggPage(int index, NativeOggPageRecord *page, TagLib::ByteVector *bytes);

    bool xiphCommentInfo(NativeXiphCommentInfo *result);

    bool flacMetadataInfo(NativeFlacMetadataInfo *result);

    bool flacAudioProperties(NativeFlacAudioProperties *result);

    bool vorbisAudioProperties(NativeVorbisAudioProperties *result);

    bool opusAudioProperties(NativeOpusAudioProperties *result);

    bool speexAudioProperties(NativeSpeexAudioProperties *result);

    bool mp4AudioProperties(NativeMp4AudioPropertiesRecord *result);

    bool apeFileInfo(NativeApeFileInfoRecord *result);

    bool apeAudioProperties(NativeApeAudioPropertiesRecord *result);

    bool asfAudioProperties(NativeAsfAudioPropertiesRecord *result);

    bool aiffAudioProperties(NativeAiffAudioPropertiesRecord *result);

    bool wavAudioProperties(NativeWavAudioPropertiesRecord *result);

    bool dsdiffAudioProperties(NativeDsdiffAudioPropertiesRecord *result);

    bool dsdiffChunkSnapshot(std::vector<NativeDsdiffChunkInfo> *result);

    TagLib::ByteVector readDsdiffChunkData(int index);

    bool dsfAudioProperties(NativeDsfAudioPropertiesRecord *result);

    bool mpcAudioProperties(NativeMpcAudioPropertiesRecord *result);

    bool ttaAudioProperties(NativeTtaAudioPropertiesRecord *result);

    bool wavPackAudioProperties(NativeWavPackAudioPropertiesRecord *result);

    bool shortenAudioProperties(NativeShortenAudioPropertiesRecord *result);

    bool matroskaAudioProperties(NativeMatroskaAudioPropertiesRecord *result);

    std::vector<NativeMatroskaTrackRecord> matroskaTracks();

    std::vector<NativeMatroskaCuePointRecord> matroskaCuePoints();

    std::vector<NativeMatroskaSeekHeadEntryRecord> matroskaSeekHeadEntries();

    bool matroskaEbmlSnapshot(
            std::vector<NativeMatroskaEbmlElementRecord> *elements,
            bool *complete
    );

    TagLib::ByteVector readMatroskaEbmlBinaryElement(
            unsigned int index, uint64_t maxElementBytes, uint64_t maxTotalBytes
    );

    std::vector<NativeMatroskaSimpleTagRecord> matroskaSimpleTags();

    bool addMatroskaSimpleTag(const NativeMatroskaSimpleTagRecord &tag);

    bool replaceMatroskaSimpleTag(
            unsigned int index,
            const NativeMatroskaSimpleTagRecord &tag
    );

    bool removeMatroskaSimpleTag(unsigned int index);

    bool removeAllMatroskaSimpleTags();

    std::vector<NativeMatroskaChapterEditionRecord> matroskaChapterEditions();

    bool setMatroskaChapterEditions(
            const std::vector<NativeMatroskaChapterEditionRecord> &editions
    );

    std::vector<NativeMatroskaAttachmentRecord> matroskaAttachments();

    TagLib::ByteVector readMatroskaAttachment(unsigned int index);

    bool addMatroskaAttachment(const NativeMatroskaAttachmentInputRecord &attachment);

    bool replaceMatroskaAttachment(
            unsigned int index, const NativeMatroskaAttachmentInputRecord &attachment
    );

    bool removeMatroskaAttachment(unsigned int index);

    bool removeAllMatroskaAttachments();

    bool modAudioProperties(NativeModAudioPropertiesRecord *result);

    bool itAudioProperties(NativeItAudioPropertiesRecord *result);

    bool s3mAudioProperties(NativeS3mAudioPropertiesRecord *result);

    bool xmAudioProperties(NativeXmAudioPropertiesRecord *result);

    std::vector<NativeWavInfoFieldRecord> wavInfoFields();

    bool wavInfoField(const std::string &id, NativeWavInfoFieldRecord *result);

    void setWavInfoField(const std::string &id, const std::string &value);

    void removeWavInfoField(const std::string &id);

    bool wavBroadcastInfo(NativeWavBroadcastInfo *result);

    bool wavBextData(TagLib::ByteVector *result);

    void setWavBextData(const TagLib::ByteVector &value);

    bool wavIXMLData(std::string *result);

    void setWavIXMLData(const std::string &value);

    bool riffChunkSnapshot(std::vector<NativeRiffChunkInfo> *result);

    TagLib::ByteVector readRiffChunkData(int index);

    bool hasMp4Tag();

    void validateMp4TagStrip();

    bool verifyMp4TagStripped();

    void markMp4TagModified();

    bool oggFlacAudioProperties(NativeFlacAudioProperties *result);

    bool flacIXMLData(std::string *result);

    bool flacBEXTData(TagLib::ByteVector *result);

    void setFlacIXMLData(const std::string &value);

    void setFlacBEXTData(const TagLib::ByteVector &value);

    FormatDescription formatDescription() const;

    NativeFormatInfoSnapshot formatInfoSnapshot() const;

    uint64_t ioBytesRead() const;

    uint64_t ioReadCalls() const;

    uint64_t ioSeekCalls() const;

    std::vector<std::string> formatCapabilities() const;

    std::vector<std::string> writerCapabilities() const;

    std::vector<std::string> sessionCapabilities() const;

    std::vector<std::string> presentFileStructures() const;

    std::vector<std::string> capabilityLimitations() const;

    bool supportsArtworkMutation() const;

    bool hasSessionWritePermission() const;

    bool hasWritableTagSession() const;

    void invalidateWriteState();

    bool isWriteFailed() const;

    // 0 OPEN, 1 DIRTY, 2 SAVED, 3 WRITE_FAILED_REQUIRES_REOPEN, 5 CLOSED.
    jint lifecycleState() const;

    void ensureWritable(const char *operation, bool invalidateAtomSnapshot = true) const;

    uint64_t maxMetadataBytes() const;
    uint64_t maxTextFieldBytes() const;
    uint64_t maxTextFields() const;
    uint64_t maxArtworkBytes() const;
    uint64_t maxArtworkCount() const;
    uint64_t maxTotalArtworkBytes() const;
    uint64_t maxArtworkMimeBytes() const;
    uint64_t maxArtworkDescriptionBytes() const;
    uint64_t maxAttachmentBytes() const;
    uint64_t maxAttachmentCount() const;
    uint64_t maxTotalAttachmentBytes() const;
    unsigned int maxContainerDepth() const;
    unsigned int maxContainerItemsPerLevel() const;
    unsigned int maxTotalContainerItems() const;

    TagLib::StringList complexPropertyKeys(const char *operation);

    TagLib::List<TagLib::VariantMap> complexProperties(
            const TagLib::String &key,
            const char *operation,
            bool validateArtwork = true
    );

    bool setComplexProperties(
            const TagLib::String &key,
            const TagLib::List<TagLib::VariantMap> &values
    );

    TagLib::PropertyMap setProperties(const TagLib::PropertyMap &properties);

    TagLib::PropertyMap updateProperties(const TagLib::PropertyMap &properties);

    TagLib::PropertyMap mergeProperties(const TagLib::PropertyMap &properties);

    TagLib::PropertyMap removeProperties(const TagLib::StringList &keys);

    void validateArtworkRecords(
            const TagLib::List<TagLib::VariantMap> &pictures,
            const char *operation,
            bool validateForWrite = false
    ) const;

    void ensureSupportedComplexKey(const TagLib::String &key, const char *operation) const;

    void validatePropertyMap(
            const TagLib::PropertyMap &properties,
            const char *operation
    ) const;

    void ensureUnambiguousPropertyView(const char *operation) const;

    void validateTrackerNameMutation(
            const TagLib::PropertyMap &properties,
            const TagLib::StringList &removeKeys,
            const char *operation
    ) const;

    void preserveDerivedTrackerName(TagLib::PropertyMap &properties) const;

    TagLib::PropertyMap applyProperties(
            const char *operation,
            const TagLib::PropertyMap &properties
    );

    void removeUnsupportedProperties(const TagLib::StringList &keys);

    bool saveAndVerify(
            jint requestedId3v2Version = 0,
            jint requestedMatroskaWriteStyle = 0
    );
    jint publishLocal(int directoryDescriptor, const std::string &destinationName,
                      const std::string &temporaryName,
                      const std::shared_ptr<std::mutex> &resourceMutex);
    jint publishContentUri(int destinationDescriptor);


    std::vector<std::string> presentTagTypes() const;

    std::vector<std::string> availableTagTypes() const;

    std::vector<std::string> strippableTagTypes() const;

    bool hasTag(const std::string &typeName) const;

    TagLib::Tag *tagForType(
            const std::string &typeName,
            bool create,
            const char *operation
    );

    TagLib::Tag *tagForTypeIfPresent(
            const std::string &typeName,
            const char *operation
    );

    std::vector<NativeApeItemRecord> apeItems();

    bool apeItem(const std::string &key, NativeApeItemRecord *result);

    void setApeItem(const NativeApeItemRecord &item);

    void removeApeItem(const std::string &key);

    std::vector<NativeAsfAttributeRecord> asfAttributes();

    std::vector<NativeAsfAttributeRecord> asfAttributes(const std::string &name);

    bool hasAsfAttribute(const std::string &name);

    void setAsfAttribute(const std::string &name, const NativeAsfAttributeRecord &attribute);

    void setAsfAttributes(
            const std::string &name,
            const std::vector<NativeAsfAttributeRecord> &attributes
    );

    void addAsfAttribute(const NativeAsfAttributeRecord &attribute);

    void removeAsfAttribute(const std::string &name);

    bool apeTagInfo(NativeApeTagInfoRecord *result);

    std::vector<NativeMp4ItemRecord> mp4Items();

    bool mp4Item(const std::string &key, NativeMp4ItemRecord *result);

    std::string mp4ItemHandler(const std::string &key);

    void setMp4Item(const NativeMp4ItemRecord &item);

    void removeMp4Item(const std::string &key);

    NativeMp4ChapterListRecord mp4Chapters(jint system);

    void setMp4Chapters(
            jint system,
            const std::vector<std::string> &titles,
            const std::vector<int64_t> &startTimesMillis
    );

    void removeMp4Chapters(jint system);

    std::vector<NativeMp4AtomRecord> mp4Atoms();

    std::vector<uint8_t> mp4AtomPayload(uint64_t snapshotGeneration, jint snapshotIndex);

    std::vector<NativeId3v2FrameRecord> id3v2Frames();

    void addId3v2Frame(const TagLib::ByteVector &data);

    void replaceId3v2Frame(jint index, const TagLib::ByteVector &data);

    void removeId3v2Frame(jint index);

    void removeId3v2Frames(const std::string &frameId);

    std::vector<jint> id3v1TagInfo();

    TagLib::ID3v2::Tag *id3v2TagIfPresent() const;

    bool id3v2TagInfo(NativeId3v2Info *result);

    void setId3v1GenreNumber(jint genreNumber);

    NativeTagFamilyRecord tagFamilySnapshot(
            const std::string &typeName,
            const char *operation
    );

    std::vector<NativeTagFamilyRecord> tagFamilySnapshots();

    TagLib::PropertyMap mutateTagProperties(
            const std::string &typeName,
            const char *operation,
            int mode,
            const TagLib::PropertyMap &input,
            const TagLib::StringList &removeKeys = TagLib::StringList()
    );

    void removeTagUnsupportedProperties(
            const std::string &typeName,
            const TagLib::StringList &keys
    );

    TagLib::StringList tagComplexPropertyKeys(const std::string &typeName);

    TagLib::List<TagLib::VariantMap> tagComplexProperties(
            const std::string &typeName, const TagLib::String &key
    );

    bool setTagComplexProperties(
            const std::string &typeName,
            const TagLib::String &key,
            const TagLib::List<TagLib::VariantMap> &values
    );

    void createTag(const std::string &typeName);

    void stripTag(const std::string &typeName);

    std::vector<std::string> detectPresentTagTypes();

    NativeSnapshot tagSnapshot();

    NativeSnapshot tagSnapshot(const std::vector<std::string> &propertyKeys);

    NativeBatchReadSnapshot batchReadSnapshot(
            const std::vector<std::string> &propertyKeys,
            bool includeAudioProperties,
            bool includeArtworkInfo,
            bool includeFormatInfo
    );

    std::vector<NativeArtworkRecord> artworkSnapshot(
            const char *operation,
            int dataIndex = -1
    );

    jint closeResources();

private:
    static void validateId3v1PropertyMap(
            const TagLib::PropertyMap &properties,
            const char *operation
    );

    static uint64_t saturatedMetricSum(uint64_t left, uint64_t right);

    void invalidateMp4AtomSnapshot() const;

    void ensureCommonTagRead(const char *operation) const;

    std::mutex mutex_;
    // The parser borrows the stream; the source descriptor remains separate
    // and read-only for source identity checks.
    ScopedFd sourceDescriptor_;
    // Declaration order is intentional: the parser is destroyed before stream.
    std::unique_ptr<taglib_android::CheckedFdIOStream> stream_;
    std::unique_ptr<TagLib::File> file_;
    Format format_;
    struct stat initialStatus_;
    uint64_t maxMetadataBytes_;
    uint64_t maxTextFieldBytes_;
    uint64_t maxTextFields_;
    uint64_t maxArtworkBytes_;
    uint64_t maxArtworkCount_;
    uint64_t maxTotalArtworkBytes_;
    uint64_t maxArtworkMimeBytes_;
    uint64_t maxArtworkDescriptionBytes_;
    uint64_t maxAttachmentBytes_;
    uint64_t maxAttachmentCount_;
    uint64_t maxTotalAttachmentBytes_;
    uint64_t matroskaEbmlBinaryBytesRead_ = 0U;
    taglib_android::ContainerBudgetState containerBudget_;
    taglib_android::CompressionBudgetState compressionBudget_;
    taglib_android::ScanBudgetLimits scanLimits_;
    size_t maxSingleReadBytes_;
    jint matroskaReadStyle_;
    jint audioPropertiesReadStyle_;
    bool matroskaTagMutationSafe_;
    bool matroskaSourceHadTags_ = false;
    bool matroskaSourceHadChapters_ = false;
    bool matroskaSourceHadAttachments_ = false;
    bool matroskaSourceHadOtherComplexElements_ = false;
    bool matroskaFastScanMayBeIncomplete_ = false;
    bool matroskaTagsModified_;
    bool matroskaChaptersModified_;
    bool matroskaAttachmentsModified_;
    bool saved_;
    bool saveCompleted_;
    bool hasMutations_;
    uint64_t streamBytesReadBase_;
    uint64_t streamReadCallsBase_;
    uint64_t streamSeekCallsBase_;
    uint64_t artworkCount_;
    uint64_t artworkBytesTransferred_;
    bool contentPublished_;
    struct stat contentPublicationStatus_;
    bool writeFailed_;
    bool mp4TagStripPending_ = false;
    bool dsfId3v2TagCreated_ = false;
    bool dsdiffId3v2TagCreated_ = false;
    bool dsdiffDiinTagCreated_ = false;
    bool dsfHasPersistedId3v2Frames_ = false;
    std::optional<bool> wavBextPresentOverride_;
    std::optional<bool> wavIXMLPresentOverride_;
    std::array<bool, 2> hasStagedMp4Chapters_{{false, false}};
    std::array<NativeMp4ChapterListRecord, 2> stagedMp4Chapters_{};
    mutable uint64_t mp4AtomSnapshotGeneration_ = 1U;
    mutable bool mp4AtomSnapshotValid_ = false;
    mutable bool mp4AtomChangesPending_ = false;
    mutable std::vector<NativeMp4AtomRecord> mp4AtomSnapshot_;
    bool closed_;
    mutable bool oggPageCacheValid_ = false;
    mutable std::vector<NativeOggPageRecord> oggPageCache_;
    mutable std::vector<NativeOggStreamRecord> oggStreamCache_;
    std::vector<std::string> sourcePresentTagTypes_;
};

} // namespace taglib_android::internal
