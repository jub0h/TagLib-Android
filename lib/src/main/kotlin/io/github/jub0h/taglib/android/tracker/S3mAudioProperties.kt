package io.github.jub0h.taglib.android.tracker

import io.github.jub0h.taglib.android.TagSession

/**
 * Detached Scream Tracker 3-specific properties exposed by TagLib 2.3.2.
 *
 * [flags], [trackerVersion], and [fileFormatVersion] are raw unsigned 16-bit
 * header values. Volume, tempo, and speed fields are raw unsigned 8-bit
 * values; [stereo] is decoded from the S3M master-volume byte. The channel
 * count is available from [TagSession.audioProperties].
 */
data class S3mAudioProperties(
    val lengthInPatterns: Int,
    val stereo: Boolean,
    val sampleCount: Int,
    val patternCount: Int,
    val flags: Int,
    val trackerVersion: Int,
    val fileFormatVersion: Int,
    val globalVolume: Int,
    val masterVolume: Int,
    val tempo: Int,
    val bpmSpeed: Int
) {
    init {
        require(lengthInPatterns in 0..0xFFFF)
        require(sampleCount in 0..0xFFFF)
        require(patternCount in 0..0xFFFF)
        require(flags in 0..0xFFFF)
        require(trackerVersion in 0..0xFFFF)
        require(fileFormatVersion in 0..0xFFFF)
        require(globalVolume in 0..0xFF)
        require(masterVolume in 0..0xFF)
        require(tempo in 0..0xFF)
        require(bpmSpeed in 0..0xFF)
    }

    companion object {
        const val FLAG_ST2_VIBRATO = 0x0001
        const val FLAG_ST2_TEMPO = 0x0002
        const val FLAG_AMIGA_SLIDES = 0x0004
        const val FLAG_VOL0_MIX_OPTIMIZATIONS = 0x0008
        const val FLAG_AMIGA_LIMITS = 0x0010
        const val FLAG_ENABLE_FILTER = 0x0020
        const val FLAG_CUSTOM_DATA = 0x0080
    }
}
