package io.github.jub0h.taglib.android.tracker

import io.github.jub0h.taglib.android.TagSession

/**
 * Detached Extended Module-specific properties exposed by TagLib 2.3.2.
 *
 * Version, restart position, pattern/instrument counts, flags, tempo, and
 * speed are raw values reported by `XM::Properties`. [sampleCount] is
 * transported as a non-negative `Long` to preserve the complete unsigned
 * 32-bit TagLib value. The channel count is available from
 * [TagSession.audioProperties].
 */
@ConsistentCopyVisibility
public data class XmAudioProperties internal constructor(
    val lengthInPatterns: Int,
    val version: Int,
    val restartPosition: Int,
    val patternCount: Int,
    val instrumentCount: Int,
    val sampleCount: Long,
    val flags: Int,
    val tempo: Int,
    val bpmSpeed: Int
) {
    init {
        require(lengthInPatterns in 0..0xFFFF)
        require(version in 0..0xFFFF)
        require(restartPosition in 0..0xFFFF)
        require(patternCount in 0..0xFFFF)
        require(instrumentCount in 0..0xFFFF)
        require(sampleCount in 0L..0xFFFF_FFFFL)
        require(flags in 0..0xFFFF)
        require(tempo in 0..0xFFFF)
        require(bpmSpeed in 0..0xFFFF)
    }

    public companion object {
        public const val FLAG_LINEAR_FREQUENCY_TABLE: Int = 0x0001
    }
}
