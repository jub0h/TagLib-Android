package io.github.jub0h.taglib.android

import java.util.Collections
import java.util.LinkedHashSet

/**
 * Identifies the audio format recognized by the parser.
 *
 * These values describe format families supported or planned by the library.
 * The actual availability of a format depends on the native parser integration.
 */
enum class AudioFormat {
    MPEG,
    FLAC,
    OGG_VORBIS,
    OGG_OPUS,
    OGG_FLAC,
    MP4,
    APE,
    ASF,
    WAV,
    AIFF,
    DSF,
    MPC,
    OGG_SPEEX,
    SHORTEN,
    TRUEAUDIO,
    WAVPACK,
    MOD,
    IT,
    S3M,
    XM
}

/**
 * Describes an operation or metadata feature available for an opened source.
 *
 * A capability indicates that the library exposes the corresponding operation
 * for the detected format and session. It does not guarantee that every
 * operation will succeed for every individual file.
 */
enum class AudioCapability {
    COMMON_TAG_READ,
    COMMON_TAG_WRITE,
    MULTI_VALUE_PROPERTIES,
    EMBEDDED_PICTURES_READ,
    EMBEDDED_PICTURES_WRITE,
    FORMAT_SPECIFIC_METADATA_READ,
    FORMAT_SPECIFIC_METADATA_WRITE,
    CHAPTERS_READ,
    CHAPTERS_WRITE,
    UNKNOWN_METADATA_PRESERVATION
}

/**
 * Identifies a metadata tag family found in an audio file.
 *
 * These values describe tags actually detected in the source, not every tag
 * type that the corresponding audio format could potentially support.
 */
enum class AudioTagType {
    ID3V1,
    ID3V2,
    APE_V2,
    XIPH_COMMENT,
    MP4_ITEM_LIST,
    ASF_TAG,
    RIFF_INFO,
    AIFF_TAG,
    TRACKER_METADATA,
    UNKNOWN
}

/**
 * Immutable description of the detected audio format and its available
 * metadata capabilities.
 *
 * The supplied collections are defensively copied and exposed as unmodifiable
 * sets. This prevents changes to the caller's original collections from
 * modifying this snapshot.
 *
 * @property format Format family recognized by the parser.
 * @property mimeType MIME type reported by the parser, when available.
 * @property capabilities Capabilities available for this format and session.
 * @property presentTagTypes Metadata tag families actually found in the source.
 */
class AudioFormatInfo(
    val format: AudioFormat,
    val mimeType: String?,
    capabilities: Set<AudioCapability>,
    presentTagTypes: Set<AudioTagType>
) {

    /**
     * Available metadata capabilities.
     */
    val capabilities: Set<AudioCapability> =
        Collections.unmodifiableSet(LinkedHashSet(capabilities))

    /**
     * Metadata tag families detected in the source.
     */
    val presentTagTypes: Set<AudioTagType> =
        Collections.unmodifiableSet(LinkedHashSet(presentTagTypes))
}
