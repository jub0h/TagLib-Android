package io.github.jub0h.taglib.android.simpleformats

import io.github.jub0h.taglib.android.TagSession

/**
 * Detached TrueAudio technical properties exposed by TagLib 2.3.2.
 *
 * [ttaVersion] reports the version digit read from the TTA stream header.
 * TagLib 2.3.2 only parses the remaining format-specific fields for TTA
 * version 1. The format-specific fields are null when TagLib has not parsed a
 * complete version-1 header; [bitsPerSample] is also null when no positive bit
 * depth is available. A zero sample-frame count is preserved for a parsed
 * version-1 header.
 *
 * Common duration, bitrate, sample rate, and channel count remain available
 * through [TagSession.audioProperties].
 */
@ConsistentCopyVisibility
public data class TtaAudioProperties internal constructor(
    val ttaVersion: Int?,
    val bitsPerSample: Int?,
    val sampleFrames: Long?
) {
    init {
        require(ttaVersion == null || ttaVersion > 0) {
            "ttaVersion must be positive when present."
        }
        require(bitsPerSample == null || bitsPerSample > 0) {
            "bitsPerSample must be positive when present."
        }
        require(sampleFrames == null || sampleFrames >= 0L) {
            "sampleFrames must not be negative when present."
        }
    }
}
