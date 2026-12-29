package io.github.jub0h.taglib.android.simpleformats

import io.github.jub0h.taglib.android.TagSession

/**
 * Detached DSDIFF-specific audio properties exposed by TagLib 2.3.2.
 *
 * [bitsPerSample] is normally one for DSD audio. [sampleCount] is the per-channel
 * sample count reported by TagLib and is null when its signed accessor cannot
 * represent the parsed value. Sample rate, channel count, bitrate, and duration
 * remain available through [TagSession.audioProperties].
 */
@ConsistentCopyVisibility
public data class DsdiffAudioProperties internal constructor(
    val bitsPerSample: Int?,
    val sampleCount: Long?
) {
    init {
        require(bitsPerSample == null || bitsPerSample > 0) {
            "bitsPerSample must be positive when present."
        }
        require(sampleCount == null || sampleCount >= 0L) {
            "sampleCount must be non-negative when present."
        }
    }
}
