package io.github.jub0h.taglib.android.simpleformats

import io.github.jub0h.taglib.android.TagSession

/**
 * Detached technical properties exposed by TagLib 2.3.2 for Shorten streams.
 *
 * [shortenVersion] is the parsed Shorten bitstream version (1 through 3).
 * [fileType] is the raw integer returned by `Shorten::Properties::fileType()`;
 * TagLib documents values 0 through 10 for the known PCM and companded sample
 * representations, but the binding preserves the accessor value rather than
 * rejecting unknown codes. [bitsPerSample] is the value reported from the
 * embedded WAVE `fmt ` or AIFF `COMM` header and may be zero when that header
 * reports zero. [sampleFrames] is the unsigned value returned by TagLib,
 * widened to a non-negative [Long]; it is null only when that value cannot be
 * represented by the signed JNI/Kotlin transport type.
 *
 * Common duration, bitrate, sample rate, and channel count remain available
 * through [TagSession.audioProperties]. The Shorten tag object itself is an
 * upstream stub: its common metadata properties are always empty and it does
 * not represent a persisted metadata block.
 */
@ConsistentCopyVisibility
public data class ShortenAudioProperties internal constructor(
    val shortenVersion: Int,
    val fileType: Int,
    val bitsPerSample: Int,
    val sampleFrames: Long?
) {
    init {
        require(shortenVersion in 1..3) {
            "shortenVersion must be between 1 and 3."
        }
        require(bitsPerSample >= 0) {
            "bitsPerSample must not be negative."
        }
        require(sampleFrames == null || sampleFrames >= 0L) {
            "sampleFrames must not be negative when present."
        }
    }
}
