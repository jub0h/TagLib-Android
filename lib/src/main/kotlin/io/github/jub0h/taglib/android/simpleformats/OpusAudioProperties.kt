package io.github.jub0h.taglib.android.simpleformats

/**
 * Immutable Opus identification-header properties exposed by TagLib 2.3.2.
 *
 * [outputGain] retains the signed Q7.8 value from OpusHead. [outputGainDb]
 * converts that value to decibels without discarding the original integer.
 */
@ConsistentCopyVisibility
public data class OpusAudioProperties internal constructor(
    val opusVersion: Int,
    val inputSampleRate: Int,
    val outputGain: Int
) {
    /** The OpusHead output gain expressed in decibels. */
    public val outputGainDb: Double
        get() = outputGain / 256.0
}
