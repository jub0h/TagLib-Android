package io.github.jub0h.taglib.android.core

/**
 * Immutable snapshot of the technical audio properties reported by the parser.
 *
 * A null value indicates that the parser could not provide a valid measurement.
 * These properties describe the audio information read from the source and are
 * not automatically recalculated after metadata modifications.
 *
 * @property durationMillis Audio duration in milliseconds.
 * @property bitrateKbps Average or nominal bitrate in kilobits per second,
 * depending on the format and information available.
 * @property sampleRateHz Audio sample rate in hertz.
 * @property channels Number of audio channels.
 */
data class AudioProperties(
    val durationMillis: Long?,
    val bitrateKbps: Int?,
    val sampleRateHz: Int?,
    val channels: Int?
) {

    /**
     * Audio duration in whole seconds, rounded down.
     *
     * This value is derived from [durationMillis] and is null when the
     * duration is unavailable.
     */
    val durationSeconds: Long?
        get() = durationMillis?.div(1_000L)
}