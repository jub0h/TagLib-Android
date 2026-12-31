# Preserve JNI entry points and native method names.
-keep class io.github.jub0h.taglib.android.internal.NativeBridge {
    *;
}

# Preserve the exception constructor and fields accessed by JNI.
-keep class io.github.jub0h.taglib.android.internal.NativeTagLibException {
    *;
}

# Preserve JNI transport DTO constructors and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeAudioProperties {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeFormatInfo {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeId3v2Info {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeTagSnapshot {
    *;
}

# Preserve the grouped PropertyMap-centered batch-read JNI transport DTO.
-keep class io.github.jub0h.taglib.android.internal.NativeBatchReadResult {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeWriteResult {
    *;
}
-keep class io.github.jub0h.taglib.android.internal.NativeIoMetrics {
    *;
}

# Preserve JNI artwork transport DTO constructors and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeArtworkInfo {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeArtwork {
    *;
}

# Preserve the grouped resource-budget DTO read by JNI.
-keep class io.github.jub0h.taglib.android.internal.NativeResourceBudgets {
    *;
}

# Preserve the JNI ID3v2 frame transport DTO.
-keep class io.github.jub0h.taglib.android.internal.NativeId3v2Frame {
    *;
}

# Preserve the MP4 item and cover-art DTO constructors and fields accessed by JNI.
-keep class io.github.jub0h.taglib.android.internal.NativeMp4Item {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeMp4CoverArt {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeMp4ChapterList {
    *;
}

# Preserve the JNI MP4 atom snapshot DTO constructor and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeMp4Atom {
    *;
}

# Preserve the JNI MP4-specific audio-properties DTO constructor and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeMp4AudioProperties {
    *;
}

# Preserve the JNI APE item and footer DTO constructors and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeApeItem {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeApeTagInfo {
    *;
}

# Preserve the Monkey's Audio file-info and technical-properties DTOs accessed by JNI.
-keep class io.github.jub0h.taglib.android.internal.NativeApeFileInfo {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeApeAudioProperties {
    *;
}

# Preserve the JNI ASF attribute DTO constructor and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeAsfAttribute {
    *;
}

# Preserve the JNI ASF technical-properties DTO constructor and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeAsfAudioProperties {
    *;
}

# Preserve the JNI AIFF technical-properties DTO constructor and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeAiffAudioProperties {
    *;
}

# Preserve the JNI WAVE technical-properties DTO constructor and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeWavAudioProperties {
    *;
}

# Preserve the JNI DSF technical-properties DTO constructor and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeDsfAudioProperties {
    *;
}

# Preserve the JNI Musepack technical-properties DTO constructor and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeMpcAudioProperties {
    *;
}

# Preserve the JNI TrueAudio technical-properties DTO constructor and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeTtaAudioProperties {
    *;
}

# Preserve the JNI WavPack technical-properties DTO constructor and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeWavPackAudioProperties {
    *;
}

# Preserve the JNI Shorten technical-properties DTO constructor and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeShortenAudioProperties {
    *;
}

# Preserve the JNI Matroska technical-properties DTO constructor and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeMatroskaAudioProperties {
    *;
}

# Preserve the JNI tracker technical-properties DTO constructors and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeModAudioProperties {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeItAudioProperties {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeS3mAudioProperties {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeXmAudioProperties {
    *;
}

# Preserve the JNI DSDIFF technical-properties and chunk-inspection DTOs.
-keep class io.github.jub0h.taglib.android.internal.NativeDsdiffAudioProperties {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeDsdiffChunkInfo {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeDsdiffChunkSnapshot {
    *;
}

# Preserve the JNI RIFF INFO field DTO constructor and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeWavInfoField {
    *;
}

# Preserve the JNI WAV broadcast-metadata DTO constructor and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeWavBroadcastInfo {
    *;
}

# Preserve the JNI RIFF chunk snapshot DTO constructors and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeRiffChunkInfo {
    *;
}

-keep class io.github.jub0h.taglib.android.internal.NativeRiffChunkSnapshot {
    *;
}

# Matroska SimpleTag JNI DTO
-keep class io.github.jub0h.taglib.android.internal.NativeMatroskaSimpleTag { *; }

# Preserve the JNI Matroska Chapters transport DTO constructors and fields.
-keep class io.github.jub0h.taglib.android.internal.NativeMatroskaChapterDisplay { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeMatroskaChapter { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeMatroskaChapterEdition { *; }

# Preserve the JNI Matroska track, cue, SeekHead, and EBML inspection DTOs.
-keep class io.github.jub0h.taglib.android.internal.NativeMatroskaTrack { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeMatroskaCuePoint { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeMatroskaCueTrackPosition { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeMatroskaSeekHeadEntry { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeMatroskaEbmlElement { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeMatroskaEbmlSnapshot { *; }

-keep class io.github.jub0h.taglib.android.internal.NativeMatroskaAttachment { *; }

# Preserve JNI DTOs resolved by native code using FindClass and constructor signatures.
-keep class io.github.jub0h.taglib.android.internal.NativeComplexProperty { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeComplexValue { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeFlacAudioProperties { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeFlacMetadataBlock { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeFlacMetadataInfo { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeMpegAudioProperties { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeOggContainerInfo { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeOggLogicalStreamInfo { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeOggPageData { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeOggPageInfo { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeOpusAudioProperties { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeSpeexAudioProperties { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeTagFamilySnapshot { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeVorbisAudioProperties { *; }
-keep class io.github.jub0h.taglib.android.internal.NativeXiphCommentInfo { *; }
