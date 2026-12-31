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
public enum class AudioFormat {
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
 * Format support, session permission, and concrete writer support are reported
 * separately. The effective set includes only operations supported by every
 * required layer. Operations without an end-to-end Kotlin/JNI implementation
 * are deliberately never advertised.
 */
public enum class AudioCapability {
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
    WAV_AUDIO_PROPERTIES_READ,
    AUDIO_PROPERTIES_READ
}

/**
 * Identifies a metadata tag family understood by the public API.
 *
 * Whether a family is present in a particular source or addressable by a
 * detected parser is reported separately by [AudioFormatInfo].
 */
public enum class AudioTagType {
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
 * Identifies a format-specific metadata structure detected in the opened source.
 *
 * Tag families remain available through [AudioFormatInfo.presentTagTypes]. This
 * enum covers additional container structures whose presence affects safe writes.
 */
public enum class AudioFileStructure {
    MATROSKA_TAGS,
    MATROSKA_CHAPTERS,
    MATROSKA_ATTACHMENTS,
    MATROSKA_OTHER_COMPLEX_ELEMENTS,
    WAV_BEXT,
    WAV_IXML,
    FLAC_BEXT,
    FLAC_IXML
}

/**
 * Identifies a concrete reason why one or more otherwise supported operations
 * are unavailable for the opened source or session.
 */
public enum class AudioFormatLimitation {
    SESSION_READ_ONLY,
    COMMON_TAG_UNAVAILABLE,
    SHORTEN_READ_ONLY,
    MATROSKA_SOURCE_HAS_UNSUPPORTED_ELEMENTS,
    MATROSKA_FAST_SCAN_INCOMPLETE,
    OGG_FLAC_COMMENT_PACKET_REQUIRED,
    ARTWORK_WRITER_UNAVAILABLE
}

private fun AudioCapability.isMutationOperation(): Boolean =
    this == AudioCapability.UNKNOWN_METADATA_PRESERVATION ||
        name.endsWith("_WRITE") || name.endsWith("_CREATE") || name.endsWith("_REMOVE") ||
        name.endsWith("_REPLACE")

/**
 * Immutable description of the detected audio format and its available
 * metadata capabilities.
 *
 * [formatCapabilities] describes operations supported by the detected format
 * through the current public Android API, independently of the current session
 * state. [sessionCapabilities] describes operations permitted by the opened
 * session. [writerCapabilities] identifies operations with a concrete native
 * serialization path. [capabilities] is the effective set after applying all
 * relevant layers and is the set callers should check before invoking an
 * operation. [presentStructures] and [limitations] expose file-specific facts
 * that can further explain why an operation is unavailable. None of these sets
 * promises that a write will accept every value.
 *
 * The supplied collections are defensively copied and exposed as unmodifiable
 * sets. This prevents changes to the caller's original collections from
 * modifying this snapshot.
 *
 * @property format Format family recognized by the parser.
 * @property mimeType MIME type reported by the parser, when available.
 * @property capabilities Operations available after format, session, and writer checks.
 * @property formatCapabilities Operations supported by this format through the
 * current public Android API.
 * @property sessionCapabilities Operations enabled by the current session state.
 * @property writerCapabilities Mutations with a concrete serialization route.
 * @property hasWritableSession Whether the session has a writable file or Working Copy.
 * @property presentTagTypes Metadata tag families actually found in the source.
 * @property presentStructures Additional structures detected in the source.
 * @property limitations File- or session-specific reasons for unavailable operations.
 */
public class AudioFormatInfo private constructor(
    public val format: AudioFormat,
    public val mimeType: String?,
    capabilities: Set<AudioCapability>,
    presentTagTypes: Set<AudioTagType>,
    availableTagTypes: Set<AudioTagType>,
    strippableTagTypes: Set<AudioTagType>,
    formatCapabilities: Set<AudioCapability>,
    sessionCapabilities: Set<AudioCapability>,
    writerCapabilities: Set<AudioCapability>,
    hasWritableSession: Boolean,
    presentStructures: Set<AudioFileStructure>,
    limitations: Set<AudioFormatLimitation>
) {

    /**
     * Creates a snapshot using one capability set for both format and session.
     *
     * This constructor is retained for internal compatibility with the original
     * capability model. External callers consume parser-created snapshots.
     */
    internal constructor(
        format: AudioFormat,
        mimeType: String?,
        capabilities: Set<AudioCapability>,
        presentTagTypes: Set<AudioTagType>
    ) : this(
        format = format,
        mimeType = mimeType,
        capabilities = capabilities,
        presentTagTypes = presentTagTypes,
        availableTagTypes = emptySet(),
        strippableTagTypes = emptySet(),
        formatCapabilities = capabilities,
        sessionCapabilities = capabilities,
        writerCapabilities = capabilities.filterTo(LinkedHashSet()) { it.isMutationOperation() },
        hasWritableSession = capabilities.any { it.isMutationOperation() },
        presentStructures = emptySet(),
        limitations = emptySet()
    )

    /**
     * Available operations after intersecting format, session, and writer support.
     *
     * Read operations require parser and session support. Mutation operations
     * additionally require a concrete TagLib-Android writer route.
     */
    public val capabilities: Set<AudioCapability> = immutableSet(capabilities)

    /** Operations supported by the detected parser and format adapter. */
    public val formatCapabilities: Set<AudioCapability> = immutableSet(formatCapabilities)

    /** Operations enabled by the current session and its file-safety gates. */
    public val sessionCapabilities: Set<AudioCapability> = immutableSet(sessionCapabilities)

    /** Mutation operations with a concrete native serialization path. */
    public val writerCapabilities: Set<AudioCapability> = immutableSet(writerCapabilities)

    /**
     * Whether the opened session has a writable file/Working Copy.
     *
     * This reports session access only. It does not imply that the format
     * exposes a writer or that the current file structure is safe to mutate.
     * Check [capabilities] and [limitations] for operation-level availability.
     */
    public val hasWritableSession: Boolean = hasWritableSession

    /** Metadata tag families detected in the source when the session opened. */
    public val presentTagTypes: Set<AudioTagType> = immutableSet(presentTagTypes)

    /** Tag families that the detected parser can address individually. */
    public val availableTagTypes: Set<AudioTagType> = immutableSet(availableTagTypes)

    /** Tag families with a verified selective strip operation. */
    public val strippableTagTypes: Set<AudioTagType> = immutableSet(strippableTagTypes)

    /** Additional format-specific structures detected in the source. */
    public val presentStructures: Set<AudioFileStructure> = immutableSet(presentStructures)

    /** Concrete reasons why selected operations are unavailable for this source/session. */
    public val limitations: Set<AudioFormatLimitation> = immutableSet(limitations)

    public companion object {
        /**
         * Builds a native snapshot and fails closed when a mutation lacks a
         * dedicated writer path, even if parser and session layers allow it.
         */
        internal fun fromNative(
            format: AudioFormat,
            mimeType: String?,
            formatCapabilities: Set<AudioCapability>,
            sessionCapabilities: Set<AudioCapability>,
            writerCapabilities: Set<AudioCapability>,
            hasWritableSession: Boolean,
            presentTagTypes: Set<AudioTagType>,
            availableTagTypes: Set<AudioTagType>,
            strippableTagTypes: Set<AudioTagType>,
            presentStructures: Set<AudioFileStructure>,
            limitations: Set<AudioFormatLimitation>
        ): AudioFormatInfo {
            val effectiveCapabilities = (formatCapabilities intersect sessionCapabilities)
                .filterTo(LinkedHashSet()) { capability ->
                    !capability.isMutationOperation() || capability in writerCapabilities
                }
            return AudioFormatInfo(
                format = format,
                mimeType = mimeType,
                capabilities = effectiveCapabilities,
                presentTagTypes = presentTagTypes,
                availableTagTypes = availableTagTypes,
                strippableTagTypes = strippableTagTypes,
                formatCapabilities = formatCapabilities,
                sessionCapabilities = sessionCapabilities,
                writerCapabilities = writerCapabilities,
                hasWritableSession = hasWritableSession,
                presentStructures = presentStructures,
                limitations = limitations
            )
        }
    }
}
