#pragma once

#include <jni.h>

#include <cstdint>
#include <string>
#include <vector>

#include "tbytevector.h"

namespace taglib_android::internal {

struct NativeSnapshot {
    std::vector<std::string> keys;
    std::vector<std::vector<std::string>> values;
    std::vector<std::string> unsupported;
};

struct NativeFormatInfoSnapshot {
    std::string formatName;
    std::string mimeType;
    std::vector<std::string> formatCapabilities;
    std::vector<std::string> sessionCapabilities;
    std::vector<std::string> writerCapabilities;
    std::vector<std::string> tagTypes;
    std::vector<std::string> availableTagTypes;
    std::vector<std::string> strippableTagTypes;
    std::vector<std::string> presentStructures;
    std::vector<std::string> limitations;
    bool sessionWritable = false;
};

struct NativeAudioPropertiesSnapshot {
    int64_t durationMillis = -1;
    int bitrateKbps = -1;
    int sampleRateHz = -1;
    int channels = -1;
};

struct NativeTagFamilyRecord {
    std::string typeName;
    NativeSnapshot metadata;
    std::vector<std::string> complexPropertyKeys;
    bool presentInSource = false;
};

struct NativeXiphCommentInfo {
    std::string vendorId;
    uint64_t fieldCount = 0U;
};

struct NativeFlacMetadataInfo {
    bool hasID3v1Tag = false;
    bool hasID3v2Tag = false;
    bool hasXiphComment = false;
    bool hasIXMLData = false;
    bool hasBEXTData = false;
};

struct NativeFlacAudioProperties {
    int bitsPerSample = 0;
    uint64_t sampleFrames = 0U;
    TagLib::ByteVector signature;
};

struct NativeVorbisAudioProperties {
    int vorbisVersion = 0;
    int bitrateMaximum = 0;
    int bitrateNominal = 0;
    int bitrateMinimum = 0;
};

struct NativeOpusAudioProperties {
    int opusVersion = 0;
    int inputSampleRate = 0;
    int outputGain = 0;
};

struct NativeSpeexAudioProperties {
    int speexVersion = 0;
    int bitrateNominal = 0;
};

struct NativeOggPageRecord {
    uint64_t fileOffset = 0U;
    uint32_t pageSizeBytes = 0U;
    uint32_t headerSizeBytes = 0U;
    uint32_t dataSizeBytes = 0U;
    uint32_t streamSerialNumber = 0U;
    uint32_t pageSequenceNumber = 0U;
    int64_t absoluteGranularPosition = -1;
    bool firstPacketContinued = false;
    bool lastPacketCompleted = false;
    bool firstPageOfStream = false;
    bool lastPageOfStream = false;
    std::vector<int> packetFragmentSizes;
};

struct NativeOggStreamRecord {
    uint32_t serialNumber = 0U;
    uint32_t pageCount = 0U;
    uint32_t firstPageSequenceNumber = 0U;
    uint32_t lastPageSequenceNumber = 0U;
    int64_t firstGranulePosition = -1;
    int64_t lastGranulePosition = -1;
    bool hasBeginningOfStream = false;
    bool hasEndOfStream = false;
};

struct NativeWriteSnapshot {
    std::vector<std::string> keys;
    std::vector<std::vector<std::string>> values;
};

struct NativeId3v2FrameRecord {
    jint index = 0;
    std::string frameId;
    jint dataSizeBytes = 0;
    jint headerSizeBytes = 0;
    bool readOnly = false;
    bool tagAlterPreservation = false;
    bool fileAlterPreservation = false;
    bool groupingIdentity = false;
    bool compression = false;
    bool encryption = false;
    bool unsynchronisation = false;
    bool dataLengthIndicator = false;
    TagLib::ByteVector frameData;
};

struct NativeId3v2Info {
    jint majorVersion = 0;
    jint revisionNumber = 0;
    bool unsynchronisation = false;
    bool hasExtendedHeader = false;
    jint extendedHeaderSizeBytes = -1;
    bool experimentalIndicator = false;
    bool footerPresent = false;
    jlong tagSizeBytes = 0;
    jlong completeTagSizeBytes = 0;
    jlong paddingBytes = -1;
    std::vector<std::string> frameIdsInOrder;
};

struct NativeMp4AudioPropertiesRecord {
    jlong durationMillis = 0;
    jint bitrateKbps = 0;
    jint sampleRateHz = 0;
    jint channels = 0;
    jint bitsPerSample = 0;
    bool isEncrypted = false;
    jint codec = 0;
    std::string codecId;
};

struct NativeApeFileInfoRecord {
    bool hasApeTag = false;
    bool hasID3v1Tag = false;
};

struct NativeApeAudioPropertiesRecord {
    jint version = 0;
    jint bitsPerSample = 0;
    jlong sampleFrames = 0;
    jlong durationMillis = 0;
    jint bitrateKbps = 0;
    jint sampleRateHz = 0;
    jint channels = 0;
};

struct NativeAsfAudioPropertiesRecord {
    jint bitsPerSample = -1;
    jint codec = 0;
    std::string codecName;
    std::string codecDescription;
    bool isEncrypted = false;
};

struct NativeAiffAudioPropertiesRecord {
    jint bitsPerSample = -1;
    jlong sampleFrames = 0;
    bool isAiffC = false;
    std::vector<uint8_t> compressionType;
    std::string compressionName;
};

struct NativeWavAudioPropertiesRecord {
    jint formatId = 0;
    jint bitsPerSample = -1;
    jlong sampleFrames = 0;
};

struct NativeDsdiffAudioPropertiesRecord {
    jint bitsPerSample = -1;
    jlong sampleCount = -1;
};

struct NativeDsdiffChunkInfo {
    jint index = -1;
    jint parentIndex = -1;
    std::string id;
    jlong dataSize = 0;
    jlong offset = 0;
    jint paddingSize = 0;
    bool known = false;
    bool container = false;
};

struct NativeDsfAudioPropertiesRecord {
    jint formatVersion = -1;
    jint formatId = -1;
    jint channelType = -1;
    jint bitsPerSample = -1;
    jlong sampleCount = -1;
    jint blockSizePerChannel = -1;
};

struct NativeMpcAudioPropertiesRecord {
    jint mpcVersion = 0;
    jlong totalFrames = 0;
    jlong sampleFrames = -1;
    jint trackGainQ8_8 = 0;
    jint trackPeakQ8_8 = 0;
    jint albumGainQ8_8 = 0;
    jint albumPeakQ8_8 = 0;
};

struct NativeTtaAudioPropertiesRecord {
    jint ttaVersion = -1;
    jint bitsPerSample = -1;
    jlong sampleFrames = -1;
};

struct NativeWavPackAudioPropertiesRecord {
    jint version = -1;
    jint bitsPerSample = -1;
    bool isLossless = false;
    bool isDsd = false;
    jlong sampleFrames = -1;
};

struct NativeShortenAudioPropertiesRecord {
    jint shortenVersion = 0;
    jint fileType = 0;
    jint bitsPerSample = 0;
    jlong sampleFrames = -1;
};

struct NativeMatroskaSimpleTagRecord {
    std::string name;
    std::string value;
    std::vector<uint8_t> binaryValue;
    bool isBinary = false;
    jint targetTypeValue = 0;
    std::string language;
    bool defaultLanguage = true;
    uint64_t trackUid = 0U;
    uint64_t editionUid = 0U;
    uint64_t chapterUid = 0U;
    uint64_t attachmentUid = 0U;
};

struct NativeMatroskaChapterDisplayRecord {
    std::string text;
    std::string language;
};

struct NativeMatroskaChapterRecord {
    uint64_t timeStartNanoseconds = 0U;
    uint64_t timeEndNanoseconds = 0U;
    uint64_t uid = 0U;
    bool hidden = false;
    std::vector<NativeMatroskaChapterDisplayRecord> displays;
};

struct NativeMatroskaChapterEditionRecord {
    uint64_t uid = 0U;
    bool isDefault = false;
    bool isOrdered = false;
    std::vector<NativeMatroskaChapterRecord> chapters;
};

struct NativeMatroskaAudioPropertiesRecord {
    std::string docType;
    jint docTypeVersion = 0;
    std::string codecName;
    std::string segmentTitle;
    jint bitsPerSample = 0;
};

struct NativeMatroskaAttachmentRecord {
    jint index = -1;
    std::string fileName;
    std::string mediaType;
    std::string description;
    uint64_t uid = 0U;
    uint64_t sizeBytes = 0U;
};

struct NativeMatroskaAttachmentInputRecord {
    std::string fileName;
    std::string mediaType;
    std::string description;
    uint64_t uid = 0U;
    std::vector<uint8_t> data;
};

struct NativeMatroskaTrackRecord {
    uint64_t trackNumber = 0U;
    bool hasTrackNumber = false;
    uint64_t trackUid = 0U;
    bool hasTrackUid = false;
    uint64_t trackType = 0U;
    bool hasTrackType = false;
    std::string codecId;
    std::string name;
    std::string language;
    bool enabled = true;
    bool defaultTrack = true;
    bool forced = false;
    uint64_t defaultDurationNanoseconds = 0U;
    bool hasDefaultDurationNanoseconds = false;
    uint64_t codecDelayNanoseconds = 0U;
    bool hasCodecDelayNanoseconds = false;
    uint64_t seekPreRollNanoseconds = 0U;
    bool hasSeekPreRollNanoseconds = false;
    double audioSamplingFrequencyHz = 0.0;
    bool hasAudioSamplingFrequencyHz = false;
    double audioOutputSamplingFrequencyHz = 0.0;
    bool hasAudioOutputSamplingFrequencyHz = false;
    uint64_t audioChannels = 0U;
    bool hasAudioChannels = false;
    uint64_t audioBitDepth = 0U;
    bool hasAudioBitDepth = false;
    uint64_t videoPixelWidth = 0U;
    bool hasVideoPixelWidth = false;
    uint64_t videoPixelHeight = 0U;
    bool hasVideoPixelHeight = false;
    uint64_t videoDisplayWidth = 0U;
    bool hasVideoDisplayWidth = false;
    uint64_t videoDisplayHeight = 0U;
    bool hasVideoDisplayHeight = false;
    uint64_t videoDisplayUnit = 0U;
    bool hasVideoDisplayUnit = false;
};

struct NativeMatroskaCuePositionRecord {
    uint64_t trackNumber = 0U;
    uint64_t clusterPosition = 0U;
    bool hasRelativePosition = false;
    uint64_t relativePosition = 0U;
    bool hasBlockNumber = false;
    uint64_t blockNumber = 0U;
    bool hasDurationSegmentTicks = false;
    uint64_t durationSegmentTicks = 0U;
    bool hasCodecStatePosition = false;
    uint64_t codecStatePosition = 0U;
    std::vector<uint64_t> referenceTimes;
};

struct NativeMatroskaCuePointRecord {
    uint64_t timeTicks = 0U;
    std::vector<NativeMatroskaCuePositionRecord> positions;
};

struct NativeMatroskaSeekHeadEntryRecord {
    uint32_t elementId = 0U;
    uint64_t relativePosition = 0U;
    bool hasAbsolutePosition = false;
    uint64_t absolutePosition = 0U;
};

struct NativeMatroskaEbmlElementRecord {
    uint32_t elementId = 0U;
    uint64_t offset = 0U;
    uint64_t headerSize = 0U;
    uint64_t dataSize = 0U;
    uint64_t totalSize = 0U;
    uint32_t depth = 0U;
    uint32_t parentElementId = 0U;
    uint32_t payloadKind = 7U;
    uint32_t idLengthBytes = 0U;
    uint32_t sizeLengthBytes = 0U;
    bool valueDecoded = false;
    bool payloadBytesExposed = false;
    bool hasUnknownSize = false;
    bool binaryPayloadReadable = false;
    uint64_t unsignedValue = 0U;
    bool hasUnsignedValue = false;
    double floatingValue = 0.0;
    bool hasFloatingValue = false;
    std::string stringValue;
    bool hasStringValue = false;
};

struct NativeModAudioPropertiesRecord {
    jlong instrumentCount = 0;
    jint lengthInPatterns = 0;
};

struct NativeItAudioPropertiesRecord {
    jint lengthInPatterns = 0;
    bool stereo = false;
    jint instrumentCount = 0;
    jint sampleCount = 0;
    jint patternCount = 0;
    jint version = 0;
    jint compatibleVersion = 0;
    jint flags = 0;
    jint special = 0;
    jint globalVolume = 0;
    jint mixVolume = 0;
    jint tempo = 0;
    jint bpmSpeed = 0;
    jint panningSeparation = 0;
    jint pitchWheelDepth = 0;
};

struct NativeS3mAudioPropertiesRecord {
    jint lengthInPatterns = 0;
    bool stereo = false;
    jint sampleCount = 0;
    jint patternCount = 0;
    jint flags = 0;
    jint trackerVersion = 0;
    jint fileFormatVersion = 0;
    jint globalVolume = 0;
    jint masterVolume = 0;
    jint tempo = 0;
    jint bpmSpeed = 0;
};

struct NativeXmAudioPropertiesRecord {
    jint lengthInPatterns = 0;
    jint version = 0;
    jint restartPosition = 0;
    jint patternCount = 0;
    jint instrumentCount = 0;
    jlong sampleCount = 0;
    jint flags = 0;
    jint tempo = 0;
    jint bpmSpeed = 0;
};

struct NativeMp4CoverArtRecord {
    int format = 0;
    std::vector<uint8_t> data;
};

struct NativeMp4ChapterRecord {
    std::string title;
    int64_t startTimeMillis = 0;
    int64_t durationMillis = -1;
};

struct NativeMp4ChapterListRecord {
    jint system = 0;
    jint state = 0;
    std::vector<NativeMp4ChapterRecord> chapters;
};

struct NativeMp4AtomRecord {
    uint64_t snapshotGeneration = 0U;
    jint snapshotIndex = -1;
    std::vector<jint> path;
    std::string type;
    uint64_t offsetBytes = 0U;
    uint64_t sizeBytes = 0U;
    jint headerSizeBytes = 0;
    uint64_t payloadSizeBytes = 0U;
    jint depth = 0;
    bool isContainer = false;
    bool usesExtendedSize = false;
    std::string userTypeHex;
};

struct NativeApeItemRecord {
    std::string key;
    int typeCode = 0;
    std::vector<std::string> textValues;
    std::vector<uint8_t> binaryData;
    bool readOnly = false;
};

struct NativeWavInfoFieldRecord {
    std::string id;
    std::string value;
};

struct NativeWavBroadcastInfo {
    bool hasBextData = false;
    bool hasIXMLData = false;
};

struct NativeRiffChunkInfo {
    uint32_t index = 0U;
    std::string id;
    uint64_t dataSize = 0U;
    uint64_t offset = 0U;
    uint32_t paddingSize = 0U;
    bool known = false;
};

struct NativeAsfAttributeRecord {
    std::string name;
    // 0=text, 1=binary, 2=boolean, 3=dword, 4=qword, 5=word, 6=guid, 7=picture.
    int valueKind = 0;
    int language = 0;
    int stream = 0;
    std::string textValue;
    std::vector<uint8_t> data;
    uint64_t numericValue = 0U;
    bool booleanValue = false;
    std::string pictureType;
    std::string mimeType;
    std::string description;
};

struct NativeApeTagInfoRecord {
    bool presentInSource = false;
    jint footerVersion = -1;
    jint headerPresent = -1;
    jint footerPresent = -1;
    jint declaredItemCount = -1;
    jint parsedItemCount = 0;
    jlong tagSizeBytes = -1;
    jlong completeTagSizeBytes = -1;
};

struct NativeMp4ItemRecord {
    std::string key;
    int typeCode = 0;
    int atomDataType = 255;
    std::string handler;
    bool booleanValue = false;
    std::vector<int64_t> numericValues;
    std::vector<std::string> stringValues;
    std::vector<std::vector<uint8_t>> binaryValues;
    std::vector<NativeMp4CoverArtRecord> coverArts;
};

struct NativeArtworkRecord {
    TagLib::ByteVector data;
    uint64_t sizeBytes = 0U;
    std::string mimeType;
    std::string description;
    std::string pictureType;
    int width = 0;
    int height = 0;
    int colorDepth = 0;
    int numberOfColors = 0;
};

struct NativeBatchReadSnapshot {
    NativeSnapshot properties;
    bool hasAudioProperties = false;
    NativeAudioPropertiesSnapshot audioProperties;
    bool hasArtworkInfo = false;
    std::vector<NativeArtworkRecord> artworkInfo;
    bool hasFormatInfo = false;
    NativeFormatInfoSnapshot formatInfo;
};

} // namespace taglib_android::internal
