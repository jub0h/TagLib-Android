package io.github.jub0h.taglib.android.simpleformats

/**
 * Detached Musepack technical properties exposed by TagLib 2.3.2.
 *
 * [mpcVersion] is null when TagLib could not determine a stream version.
 * [totalFrames] is preserved as an unsigned count widened to [Long]; TagLib
 * reports zero for SV8 because its public properties API does not expose a
 * total-frame count for that stream version. [sampleFrames] is null only when
 * TagLib's unsigned sample-frame value cannot be represented by a signed
 * Kotlin [Long].
 *
 * ReplayGain values are returned in Q8.8 units (1/256 dB), as normalized by
 * TagLib. Zero values are preserved; TagLib does not expose independent
 * presence flags for the four ReplayGain measurements.
 */
@ConsistentCopyVisibility
public data class MpcAudioProperties internal constructor(
    val mpcVersion: Int?,
    val totalFrames: Long,
    val sampleFrames: Long?,
    val trackGainQ8_8: Int,
    val trackPeakQ8_8: Int,
    val albumGainQ8_8: Int,
    val albumPeakQ8_8: Int
) {
    init {
        require(mpcVersion == null || mpcVersion >= 0) {
            "mpcVersion must not be negative when present."
        }
        require(totalFrames >= 0L) { "totalFrames must not be negative." }
        require(sampleFrames == null || sampleFrames >= 0L) {
            "sampleFrames must not be negative when present."
        }
    }
}
