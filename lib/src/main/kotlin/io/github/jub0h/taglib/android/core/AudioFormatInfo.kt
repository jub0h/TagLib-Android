package io.github.jub0h.taglib.android.core

import java.util.Collections
import java.util.LinkedHashSet

private fun <T> immutableSet(values: Set<T>): Set<T> =
    Collections.unmodifiableSet(LinkedHashSet(values))

/**
 * Identifies the audio format recognized by the parser.
 *
 * These values describe format families recognized by the native parser.
 * Metadata and format-specific operations remain separately capability-gated.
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
    XM,
    DSDIFF,
    MATROSKA
}

/**
 * Identifies a metadata operation understood by the capability contract.
 *
 * Enum membership only defines a stable operation identifier. An identifier
 * is available to callers only when it appears in [AudioFormatInfo.capabilities].
 * Format and session support are reported separately, and the effective set
 * contains only their intersection. Operations without an end-to-end Kotlin/JNI
 * implementation are deliberately never advertised.
 */
enum class AudioCapability {
    // Keep the original identifiers and ordinals stable for compatibility.
    COMMON_TAG_READ,
    COMMON_TAG_WRITE,
    MULTI_VALUE_PROPERTIES,
    EMBEDDED_PICTURES_READ,
    EMBEDDED_PICTURES_WRITE,
    FORMAT_SPECIFIC_METADATA_READ,
    FORMAT_SPECIFIC_METADATA_WRITE,
    CHAPTERS_READ,
    CHAPTERS_WRITE,
    UNKNOWN_METADATA_PRESERVATION,

    // Granular operation identifiers. They are not advertised until the
    // corresponding public Kotlin and JNI operations are implemented.
    COMMON_TAG_CREATE,
    ADVANCED_PROPERTIES_READ,
    ADVANCED_PROPERTIES_WRITE,
    EMBEDDED_PICTURES_CREATE,
    EMBEDDED_PICTURES_REPLACE,
    EMBEDDED_PICTURES_REMOVE,
    FORMAT_SPECIFIC_METADATA_CREATE,
    FORMAT_SPECIFIC_METADATA_REMOVE,
    ID3_FRAMES_READ,
    ID3_FRAMES_CREATE,
    ID3_FRAMES_WRITE,
    ID3_FRAMES_REMOVE,
    APE_ITEMS_READ,
    APE_ITEMS_CREATE,
    APE_ITEMS_WRITE,
    APE_ITEMS_REMOVE,
    ASF_ATTRIBUTES_READ,
    ASF_ATTRIBUTES_CREATE,
    ASF_ATTRIBUTES_WRITE,
    ASF_ATTRIBUTES_REMOVE,
    MP4_ITEMS_READ,
    MP4_ITEMS_CREATE,
    MP4_ITEMS_WRITE,
    MP4_ITEMS_REMOVE,
    CHAPTERS_CREATE,
    CHAPTERS_REMOVE,
    ATTACHMENTS_READ,
    ATTACHMENTS_CREATE,
    ATTACHMENTS_WRITE,
    ATTACHMENTS_REMOVE,
    CONTAINER_CHUNKS_READ,
    CONTAINER_CHUNKS_CREATE,
    CONTAINER_CHUNKS_WRITE,
    CONTAINER_CHUNKS_REMOVE,
    RAW_METADATA_READ,
    RAW_METADATA_WRITE,
    RAW_METADATA_REMOVE,
    RAW_METADATA_PRESERVATION,
    MP4_ATOMS_READ,

    // Parser-specific tag operations and technical-property snapshots.
    APE_FILE_INFO_READ,
    APE_AUDIO_PROPERTIES_READ,
    ASF_AUDIO_PROPERTIES_READ,
    RIFF_INFO_FIELDS_READ,
    RIFF_INFO_FIELDS_CREATE,
    RIFF_INFO_FIELDS_WRITE,
    RIFF_INFO_FIELDS_REMOVE,
    WAV_BROADCAST_METADATA_READ,
    WAV_BROADCAST_METADATA_CREATE,
    WAV_BROADCAST_METADATA_WRITE,
    WAV_BROADCAST_METADATA_REMOVE,
    RIFF_CHUNKS_READ,
    AIFF_AUDIO_PROPERTIES_READ,
    DSF_AUDIO_PROPERTIES_READ,
    MPC_AUDIO_PROPERTIES_READ,
    TTA_AUDIO_PROPERTIES_READ,
    WAVPACK_AUDIO_PROPERTIES_READ,
    SHORTEN_AUDIO_PROPERTIES_READ,
    DSDIFF_AUDIO_PROPERTIES_READ,
    MOD_AUDIO_PROPERTIES_READ,
    IT_AUDIO_PROPERTIES_READ,
    S3M_AUDIO_PROPERTIES_READ,
    XM_AUDIO_PROPERTIES_READ,
    MATROSKA_AUDIO_PROPERTIES_READ,
    MATROSKA_SIMPLE_TAGS_READ,
    MATROSKA_SIMPLE_TAGS_WRITE,
    MATROSKA_ATTACHMENTS_READ,
    MATROSKA_ATTACHMENTS_WRITE,
    MATROSKA_ATTACHMENTS_CREATE,
    MATROSKA_ATTACHMENTS_REMOVE,
    MATROSKA_TRACKS_READ,
    MATROSKA_CUES_READ,
    MATROSKA_SEEK_HEAD_READ,
    MATROSKA_EBML_ELEMENTS_READ,
    MATROSKA_EBML_BINARY_READ,
    WAV_AUDIO_PROPERTIES_READ
}

/**
 * Identifies a metadata tag family understood by the public API.
 *
 * Whether a family is present in a particular source or addressable by a
 * detected parser is reported separately by [AudioFormatInfo].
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
    UNKNOWN,
    SHORTEN_TAG,
    DIIN
}

/**
 * Immutable description of the detected audio format and its available
 * metadata capabilities.
 *
 * [formatCapabilities] describes operations supported by the detected format
 * through the current public Android API, independently of the current session
 * state. [sessionCapabilities] describes operations available in the opened
 * session, independently of format-specific support. [capabilities] is the
 * effective intersection and is the set callers should use before invoking an
 * operation. None of these sets promises that a particular file contains the
 * corresponding optional metadata or that a write will accept every value.
 *
 * The supplied collections are defensively copied and exposed as unmodifiable
 * sets. This prevents changes to the caller's original collections from
 * modifying this snapshot.
 *
 * @property format Format family recognized by the parser.
 * @property mimeType MIME type reported by the parser, when available.
 * @property capabilities Operations available for both this format and session.
 * @property formatCapabilities Operations supported by this format through the
 * current public Android API.
 * @property sessionCapabilities Operations enabled by the current session state.
 * @property presentTagTypes Metadata tag families actually found in the source.
 */
class AudioFormatInfo private constructor(
    val format: AudioFormat,
    val mimeType: String?,
    capabilities: Set<AudioCapability>,
    presentTagTypes: Set<AudioTagType>,
    availableTagTypes: Set<AudioTagType>,
    strippableTagTypes: Set<AudioTagType>,
    formatCapabilities: Set<AudioCapability>,
    sessionCapabilities: Set<AudioCapability>
) {

    /**
     * Creates a snapshot using one capability set for both format and session.
     *
     * This constructor is retained for compatibility with the original public
     * API. New internal snapshots should use the separated capability sets.
     */
    constructor(
        format: AudioFormat,
        mimeType: String?,
        capabilities: Set<AudioCapability>,
        presentTagTypes: Set<AudioTagType>
    ) : this(
        format,
        mimeType,
        capabilities,
        presentTagTypes,
        emptySet(),
        emptySet(),
        capabilities,
        capabilities
    )

    /**
     * Available operations after intersecting format and session support.
     */
    val capabilities: Set<AudioCapability> = immutableSet(capabilities)

    /**
     * Operations supported by the detected format through the current API.
     */
    val formatCapabilities: Set<AudioCapability> = immutableSet(formatCapabilities)

    /**
     * Operations enabled by the current session state.
     */
    val sessionCapabilities: Set<AudioCapability> = immutableSet(sessionCapabilities)

    /**
     * Metadata tag families detected in the source.
     */
    val presentTagTypes: Set<AudioTagType> = immutableSet(presentTagTypes)

    /**
     * Tag families that the detected parser can address individually.
     */
    val availableTagTypes: Set<AudioTagType> = immutableSet(availableTagTypes)

    /**
     * Tag families for which the active TagLib file implementation exposes
     * a verified selective strip operation.
     */
    val strippableTagTypes: Set<AudioTagType> = immutableSet(strippableTagTypes)

    companion object {
        /**
         * Builds a native snapshot while keeping format and session support separate.
         */
        internal fun fromNative(
            format: AudioFormat,
            mimeType: String?,
            formatCapabilities: Set<AudioCapability>,
            sessionCapabilities: Set<AudioCapability>,
            presentTagTypes: Set<AudioTagType>,
            availableTagTypes: Set<AudioTagType>,
            strippableTagTypes: Set<AudioTagType>
        ): AudioFormatInfo = AudioFormatInfo(
            format = format,
            mimeType = mimeType,
            capabilities = formatCapabilities intersect sessionCapabilities,
            presentTagTypes = presentTagTypes,
            availableTagTypes = availableTagTypes,
            strippableTagTypes = strippableTagTypes,
            formatCapabilities = formatCapabilities,
            sessionCapabilities = sessionCapabilities
        )
    }
}
