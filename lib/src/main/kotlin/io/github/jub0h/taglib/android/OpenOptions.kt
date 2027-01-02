package io.github.jub0h.taglib.android

import io.github.jub0h.taglib.android.core.AudioPropertiesReadStyle
import io.github.jub0h.taglib.android.core.CompressionLimits
import io.github.jub0h.taglib.android.core.ContainerLimits
import io.github.jub0h.taglib.android.core.ScanLimits
import io.github.jub0h.taglib.android.matroska.MatroskaReadStyle

/**
 * Selects a named production resource policy for opening an audio source.
 *
 * Each profile supplies established production defaults. Applications can
 * override individual limits through [OpenOptions.resourceLimits], subject to
 * the validated absolute ceilings enforced by [ResourceLimits].
 */
public enum class ResourceProfile {
    SAFE_DEFAULTS,
    RELAXED
}

/**
 * Immutable resource budgets applied to one opened session.
 *
 * A null [maxFileSizeBytes] disables only the source-size ceiling. Structural
 * validation and the per-read allocation ceiling remain mandatory.
 *
 * Text, artwork, and attachment budgets constrain detached snapshots and mutation inputs
 * returned or transported through the public API. Artwork MIME/description and
 * attachment count, per-item bytes, and aggregate payload bytes have separate ceilings. Container, compression, and scan
 * groups additionally bound instrumented parser structures, compressed-frame
 * expansion, and cumulative source traversal. These controls do not provide a hard limit for every
 * allocation performed internally by TagLib while parsing.
 *
 * @property maxArtworkMimeBytes Maximum UTF-8 byte length of an artwork MIME field.
 * @property maxArtworkDescriptionBytes Maximum UTF-8 byte length of an artwork description.
 * @property maxAttachmentBytes Maximum payload size of one Matroska attachment.
 * @property maxAttachmentCount Maximum number of Matroska attachments in one session snapshot.
 * @property maxTotalAttachmentBytes Maximum aggregate size of Matroska attachment payloads.
 * @property maxEbmlBinaryElementBytes Maximum size of one explicitly requested EBML binary element.
 * @property maxTotalEbmlBinaryBytes Maximum cumulative EBML binary bytes read by one session.
 */
public data class ResourceLimits @JvmOverloads constructor(
    val maxFileSizeBytes: Long?,
    val maxSingleReadBytes: Int,
    val maxMetadataBytes: Long,
    val maxTextFieldBytes: Int,
    val maxTextFields: Int,
    val maxArtworkBytes: Long = DEFAULT_MAX_ARTWORK_BYTES,
    val maxArtworkCount: Int = DEFAULT_MAX_ARTWORK_COUNT,
    val maxTotalArtworkBytes: Long = DEFAULT_MAX_TOTAL_ARTWORK_BYTES,
    val containerLimits: ContainerLimits = ContainerLimits(),
    val compressionLimits: CompressionLimits = CompressionLimits(),
    val scanLimits: ScanLimits = ScanLimits(),
    val maxArtworkMimeBytes: Int = DEFAULT_MAX_ARTWORK_MIME_BYTES,
    val maxArtworkDescriptionBytes: Int = DEFAULT_MAX_ARTWORK_DESCRIPTION_BYTES,
    val maxAttachmentBytes: Long = DEFAULT_MAX_ATTACHMENT_BYTES,
    val maxAttachmentCount: Int = DEFAULT_MAX_ATTACHMENT_COUNT,
    val maxTotalAttachmentBytes: Long = DEFAULT_MAX_TOTAL_ATTACHMENT_BYTES,
    val maxEbmlBinaryElementBytes: Long = minOf(
        DEFAULT_MAX_EBML_BINARY_ELEMENT_BYTES, maxSingleReadBytes.toLong()
    ),
    val maxTotalEbmlBinaryBytes: Long = DEFAULT_MAX_TOTAL_EBML_BINARY_BYTES
) {
    init {
        require(
            maxFileSizeBytes == null
                    || maxFileSizeBytes in 1L..MAX_FILE_SIZE_BYTES
        ) {
            "maxFileSizeBytes must be null or within the supported absolute range."
        }
        require(maxSingleReadBytes in 1..MAX_SINGLE_READ_BYTES) {
            "maxSingleReadBytes must be between 1 and $MAX_SINGLE_READ_BYTES."
        }
        require(maxMetadataBytes in 1L..MAX_METADATA_BYTES) {
            "maxMetadataBytes must be within the supported absolute range."
        }
        require(maxTextFieldBytes in 1..MAX_TEXT_FIELD_BYTES) {
            "maxTextFieldBytes must be within the supported absolute range."
        }
        require(maxTextFields in 1..MAX_TEXT_FIELDS) {
            "maxTextFields must be within the supported absolute range."
        }
        require(maxArtworkBytes in 1L..MAX_ARTWORK_BYTES) {
            "maxArtworkBytes must be within the supported absolute range."
        }
        require(maxArtworkCount in 1..MAX_ARTWORK_COUNT) {
            "maxArtworkCount must be within the supported absolute range."
        }
        require(maxTotalArtworkBytes in 1L..MAX_TOTAL_ARTWORK_BYTES) {
            "maxTotalArtworkBytes must be within the supported absolute range."
        }
        require(maxArtworkMimeBytes in 1..MAX_ARTWORK_MIME_BYTES) {
            "maxArtworkMimeBytes must be within the supported absolute range."
        }
        require(maxArtworkDescriptionBytes in 1..MAX_ARTWORK_DESCRIPTION_BYTES) {
            "maxArtworkDescriptionBytes must be within the supported absolute range."
        }
        require(maxAttachmentBytes in 1L..MAX_ATTACHMENT_BYTES) {
            "maxAttachmentBytes must be within the supported absolute range."
        }
        require(maxAttachmentCount in 1..MAX_ATTACHMENT_COUNT) {
            "maxAttachmentCount must be within the supported absolute range."
        }
        require(maxTotalAttachmentBytes in 1L..MAX_TOTAL_ATTACHMENT_BYTES) {
            "maxTotalAttachmentBytes must be within the supported absolute range."
        }
        require(maxAttachmentBytes <= maxTotalAttachmentBytes) {
            "maxAttachmentBytes must not exceed maxTotalAttachmentBytes."
        }
        require(maxEbmlBinaryElementBytes in 1L..MAX_EBML_BINARY_ELEMENT_BYTES) {
            "maxEbmlBinaryElementBytes must be within the supported absolute range."
        }
        require(maxTotalEbmlBinaryBytes in 1L..MAX_TOTAL_EBML_BINARY_BYTES) {
            "maxTotalEbmlBinaryBytes must be within the supported absolute range."
        }
        require(maxEbmlBinaryElementBytes <= maxTotalEbmlBinaryBytes) {
            "maxEbmlBinaryElementBytes must not exceed maxTotalEbmlBinaryBytes."
        }
        require(maxEbmlBinaryElementBytes <= maxSingleReadBytes.toLong()) {
            "maxEbmlBinaryElementBytes must not exceed maxSingleReadBytes."
        }
        require(
            containerLimits.maxContainerItemsPerLevel <= containerLimits.maxTotalContainerItems
        ) {
            "maxContainerItemsPerLevel must not exceed maxTotalContainerItems."
        }
        require(
            compressionLimits.maxCompressedInputBytesPerFrame
                <= compressionLimits.maxTotalCompressedInputBytes
        ) {
            "Per-frame compressed input must not exceed the cumulative compressed-input budget."
        }
        require(
            compressionLimits.maxExpandedBytesPerFrame
                <= compressionLimits.maxTotalExpandedBytes
        ) {
            "Per-frame expanded output must not exceed the cumulative expanded-output budget."
        }
    }

    public companion object {
        private const val DEFAULT_MAX_ARTWORK_BYTES = 8L * 1024L * 1024L
        private const val DEFAULT_MAX_ARTWORK_COUNT = 16
        private const val DEFAULT_MAX_TOTAL_ARTWORK_BYTES = 24L * 1024L * 1024L
        private const val DEFAULT_MAX_ARTWORK_MIME_BYTES = 127
        private const val DEFAULT_MAX_ARTWORK_DESCRIPTION_BYTES = 64 * 1024
        private const val DEFAULT_MAX_ATTACHMENT_BYTES = 8L * 1024L * 1024L
        private const val DEFAULT_MAX_ATTACHMENT_COUNT = 16
        private const val DEFAULT_MAX_TOTAL_ATTACHMENT_BYTES = 24L * 1024L * 1024L
        private const val DEFAULT_MAX_EBML_BINARY_ELEMENT_BYTES = 4L * 1024L * 1024L
        private const val DEFAULT_MAX_TOTAL_EBML_BINARY_BYTES = 16L * 1024L * 1024L
        private const val MAX_ARTWORK_BYTES = 32L * 1024L * 1024L
        private const val MAX_ARTWORK_COUNT = 256
        private const val MAX_TOTAL_ARTWORK_BYTES = 64L * 1024L * 1024L
        private const val MAX_ARTWORK_MIME_BYTES = 1024
        private const val MAX_ARTWORK_DESCRIPTION_BYTES = 1024 * 1024
        private const val MAX_ATTACHMENT_BYTES = 32L * 1024L * 1024L
        private const val MAX_ATTACHMENT_COUNT = 256
        private const val MAX_TOTAL_ATTACHMENT_BYTES = 64L * 1024L * 1024L
        private const val MAX_EBML_BINARY_ELEMENT_BYTES = 32L * 1024L * 1024L
        private const val MAX_TOTAL_EBML_BINARY_BYTES = 64L * 1024L * 1024L
        private const val MAX_FILE_SIZE_BYTES = 64L * 1024L * 1024L * 1024L
        private const val MAX_SINGLE_READ_BYTES = 256 * 1024 * 1024
        private const val MAX_METADATA_BYTES = 512L * 1024L * 1024L
        private const val MAX_TEXT_FIELD_BYTES = 16 * 1024 * 1024
        private const val MAX_TEXT_FIELDS = 250_000
    }
}

/**
 * Immutable options captured when a native session is opened.
 *
 * Passing explicit [resourceLimits] overrides the selected profile's defaults.
 * Matroska defaults to a bounded fast scan; callers can explicitly select a
 * more exhaustive Matroska scan when they accept the additional I/O cost.
 * [audioPropertiesReadStyle] is passed to format parsers that accept TagLib's
 * common AudioProperties::ReadStyle; some TagLib 2.3.2 stream parsers ignore
 * that parameter. Matroska continues to use [matroskaReadStyle] because its
 * setting also controls container scanning and mutation safety.
 *
 * The resulting options are captured by the native session and cannot be
 * changed while that session is parsing.
 */
public class OpenOptions @JvmOverloads constructor(
    public val profile: ResourceProfile = ResourceProfile.SAFE_DEFAULTS,
    resourceLimits: ResourceLimits? = null,
    public val matroskaReadStyle: MatroskaReadStyle = MatroskaReadStyle.FAST,
    public val audioPropertiesReadStyle: AudioPropertiesReadStyle = AudioPropertiesReadStyle.AVERAGE
) {
    public val resourceLimits: ResourceLimits =
        resourceLimits ?: ResourceLimitProfiles.forProfile(profile)

    public companion object {
        @JvmField
        public val DEFAULT: OpenOptions = OpenOptions()
    }
}

/**
 * Centralizes profile-specific overrides. The safe defaults for each grouped
 * budget are declared by their immutable value-object constructors.
 */
private object ResourceLimitProfiles {

    public fun forProfile(profile: ResourceProfile): ResourceLimits {
        return when (profile) {
            ResourceProfile.SAFE_DEFAULTS -> ResourceLimits(
                maxFileSizeBytes = 8L * 1024L * 1024L * 1024L,
                maxSingleReadBytes = 16 * 1024 * 1024,
                maxMetadataBytes = 64L * 1024L * 1024L,
                maxTextFieldBytes = 1 * 1024 * 1024,
                maxTextFields = 10_000,
                maxArtworkBytes = 8L * 1024L * 1024L,
                maxArtworkCount = 16,
                maxTotalArtworkBytes = 24L * 1024L * 1024L,
                containerLimits = ContainerLimits(),
                compressionLimits = CompressionLimits(),
                scanLimits = ScanLimits()
            )

            ResourceProfile.RELAXED -> ResourceLimits(
                maxFileSizeBytes = 32L * 1024L * 1024L * 1024L,
                maxSingleReadBytes = 64 * 1024 * 1024,
                maxMetadataBytes = 256L * 1024L * 1024L,
                maxTextFieldBytes = 4 * 1024 * 1024,
                maxTextFields = 50_000,
                maxArtworkBytes = 32L * 1024L * 1024L,
                maxArtworkCount = 64,
                maxTotalArtworkBytes = 64L * 1024L * 1024L,
                maxAttachmentBytes = 32L * 1024L * 1024L,
                maxAttachmentCount = 64,
                maxTotalAttachmentBytes = 64L * 1024L * 1024L,
                maxEbmlBinaryElementBytes = 32L * 1024L * 1024L,
                maxTotalEbmlBinaryBytes = 64L * 1024L * 1024L,
                containerLimits = ContainerLimits(128, 16_384, 65_536),
                compressionLimits = CompressionLimits(
                    256L * 1024L * 1024L,
                    256L * 1024L * 1024L,
                    256,
                    256L * 1024L * 1024L,
                    256L * 1024L * 1024L,
                    200_000
                ),
                scanLimits = ScanLimits(
                    4L * 1024L * 1024L * 1024L,
                    4_000_000L,
                    4_000_000L
                )
            )
        }
    }
}
