package io.github.jub0h.taglib.android

/**
 * Selects a named resource policy for opening an audio source.
 *
 * The numeric defaults are provisional until they have been measured against
 * the project's real and adversarial audio corpus.
 */
enum class ResourceProfile {
    SAFE_DEFAULTS,
    RELAXED
}

/**
 * Immutable resource budgets applied to one opened session.
 *
 * A null [maxFileSizeBytes] disables only the source-size ceiling. Structural
 * validation and the per-read allocation ceiling remain mandatory.
 *
 * Metadata budgets currently constrain the detached textual snapshot returned
 * by TagLib-Android. They do not provide a hard limit for allocations already
 * performed internally by TagLib while parsing.
 */
data class ResourceLimits(
    val maxFileSizeBytes: Long?,
    val maxSingleReadBytes: Int,
    val maxMetadataBytes: Long,
    val maxTextFieldBytes: Int,
    val maxTextFields: Int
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
    }

    companion object {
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
 * The resulting limits are copied into the native session and cannot be
 * changed while that session is parsing.
 */
class OpenOptions @JvmOverloads constructor(
    val profile: ResourceProfile = ResourceProfile.SAFE_DEFAULTS,
    resourceLimits: ResourceLimits? = null
) {
    val resourceLimits: ResourceLimits =
        resourceLimits ?: ResourceLimitProfiles.forProfile(profile)

    companion object {
        @JvmField
        val DEFAULT = OpenOptions()
    }
}

/**
 * Centralized provisional values. Keep all profile defaults in this object
 * until corpus measurements justify freezing the public 1.0 defaults.
 */
private object ResourceLimitProfiles {

    fun forProfile(profile: ResourceProfile): ResourceLimits {
        return when (profile) {
            ResourceProfile.SAFE_DEFAULTS -> ResourceLimits(
                maxFileSizeBytes = 8L * 1024L * 1024L * 1024L,
                maxSingleReadBytes = 16 * 1024 * 1024,
                maxMetadataBytes = 64L * 1024L * 1024L,
                maxTextFieldBytes = 1 * 1024 * 1024,
                maxTextFields = 10_000
            )

            ResourceProfile.RELAXED -> ResourceLimits(
                maxFileSizeBytes = 32L * 1024L * 1024L * 1024L,
                maxSingleReadBytes = 64 * 1024 * 1024,
                maxMetadataBytes = 256L * 1024L * 1024L,
                maxTextFieldBytes = 4 * 1024 * 1024,
                maxTextFields = 50_000
            )
        }
    }
}
