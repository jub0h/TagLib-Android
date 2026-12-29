package io.github.jub0h.taglib.android.core

/**
 * Immutable snapshot of the technical audio properties reported by the parser.
 *
 * A null value indicates that the format does not expose the corresponding
 * common getter, the parser returned a negative/unavailable result, or no
 * audio-properties object is available. Zero is kept
 * when reported by an implemented getter; TagLib may also use zero when a
 * measurement was not populated, so zero is not an accuracy guarantee.
 * These properties describe the audio information read from the source and are
 * not automatically recalculated after metadata modifications.
 *
 * @property durationMillis Audio duration in milliseconds, when the parser
 * implements this measurement.
 * @property bitrateKbps Average or nominal bitrate in kilobits per second,
 * depending on the format and information available.
 * @property sampleRateHz Audio sample rate in hertz.
 * @property channels Number of audio channels.
 */
@ConsistentCopyVisibility
public data class AudioProperties internal constructor(
    val durationMillis: Long?,
    val bitrateKbps: Int?,
    val sampleRateHz: Int?,
    val channels: Int?
) {

    /**
     * Audio duration in whole seconds, rounded down, matching TagLib's
     * `lengthInSeconds()` implementation for the supported parsers.
     *
     * This value is derived from [durationMillis] and is null when no
     * non-negative duration measurement is available.
     */
    public val lengthInSeconds: Long?
        get() = durationMillis?.div(1_000L)

    /** Audio duration in milliseconds, using TagLib's `lengthInMilliseconds()` value. */
    public val lengthInMilliseconds: Long?
        get() = durationMillis

    /** Compatibility alias for [lengthInSeconds]. */
    public val durationSeconds: Long?
        get() = lengthInSeconds
}

/**
 * Controls the amount of work requested from TagLib while reading common
 * audio properties.
 *
 * TagLib 2.3.2 accepts this style on many parser constructors but does not
 * use it in several stream-based implementations. The selected value is a
 * request, not a precision guarantee. Matroska keeps its separate
 * [io.github.jub0h.taglib.android.matroska.MatroskaReadStyle] because that
 * option also controls container scanning and mutation safety.
 */
public enum class AudioPropertiesReadStyle {
    /** Read as little of the source as possible. */
    FAST,

    /** Use TagLib's average/default property-reading strategy. */
    AVERAGE,

    /** Ask TagLib to read as much as needed for accurate property values. */
    ACCURATE
}
