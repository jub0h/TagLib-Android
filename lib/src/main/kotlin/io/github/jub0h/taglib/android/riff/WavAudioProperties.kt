package io.github.jub0h.taglib.android.riff

import io.github.jub0h.taglib.android.TagSession

/**
 * Detached WAVE-specific technical properties reported by TagLib 2.3.2.
 *
 * [formatId] preserves the raw signed integer returned by
 * `RIFF::WAV::Properties::format()`. Zero means unknown; common values are
 * 1 (PCM), 2 (ADPCM), and 3 (IEEE 754 floating point). The value is not mapped
 * to a closed enum because WAVE format identifiers are extensible.
 *
 * [bitsPerSample] is null when TagLib reports no positive bit depth.
 * [sampleFrames] is TagLib's unsigned 32-bit sample-frame count widened to a
 * non-negative [Long]. A zero count is preserved as reported and does not
 * guarantee that the parser could determine the stream's frame count.
 *
 * Common duration, bitrate, sample rate, and channel count remain available
 * through [TagSession.audioProperties].
 */
@ConsistentCopyVisibility
public data class WavAudioProperties internal constructor(
    val formatId: Int,
    val bitsPerSample: Int?,
    val sampleFrames: Long
) {
    init {
        require(bitsPerSample == null || bitsPerSample > 0) {
            "bitsPerSample must be positive when present."
        }
        require(sampleFrames >= 0L) {
            "sampleFrames must not be negative."
        }
    }
}
