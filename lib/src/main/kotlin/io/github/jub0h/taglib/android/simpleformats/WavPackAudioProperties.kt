package io.github.jub0h.taglib.android.simpleformats

import io.github.jub0h.taglib.android.TagSession

/**
 * Detached WavPack technical properties exposed by TagLib 2.3.2.
 *
 * [version] is the raw integer value returned by
 * `WavPack::Properties::version()`, not a decimal or semantic version string.
 * The snapshot is available only when that value is within TagLib's supported
 * WavPack stream-version range and the initial block was accepted.
 * [bitsPerSample] is null when TagLib does not report a positive bit depth.
 * [sampleFrames] preserves TagLib's unsigned 32-bit sample-frame count as a
 * non-negative [Long]. TagLib may return zero when a final sample index could
 * not be recovered; the public API does not expose a separate validity flag.
 *
 * [isLossless] and [isDsd] are meaningful only when this snapshot is present.
 * A false [isLossless] value does not distinguish hybrid encoding from other
 * lossy modes. TagLib does not expose a separate hybrid-mode or DSD-rate-
 * shifter field through this properties API.
 * Common duration, bitrate, sample rate, and channel count remain available
 * through [TagSession.audioProperties].
 */
@ConsistentCopyVisibility
public data class WavPackAudioProperties internal constructor(
    val version: Int,
    val bitsPerSample: Int?,
    val isLossless: Boolean,
    val isDsd: Boolean,
    val sampleFrames: Long
) {
    init {
        require(version in 0x402..0x410) {
            "version must be within TagLib's supported WavPack stream-version range."
        }
        require(bitsPerSample == null || bitsPerSample > 0) {
            "bitsPerSample must be positive when present."
        }
        require(sampleFrames >= 0L) {
            "sampleFrames must not be negative."
        }
    }
}
