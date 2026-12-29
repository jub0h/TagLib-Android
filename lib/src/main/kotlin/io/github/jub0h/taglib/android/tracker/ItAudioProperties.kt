package io.github.jub0h.taglib.android.tracker

import io.github.jub0h.taglib.android.TagSession

/**
 * Detached Impulse Tracker-specific properties exposed by TagLib 2.3.2.
 *
 * Version, compatible version, flags, and special are the raw unsigned
 * 16-bit header values. The volume, tempo, panning, and pitch-wheel fields
 * are raw unsigned 8-bit values. [stereo] is TagLib's decoded stereo flag.
 * The channel count is available from [TagSession.audioProperties].
 */
@ConsistentCopyVisibility
public data class ItAudioProperties internal constructor(
    val lengthInPatterns: Int,
    val stereo: Boolean,
    val instrumentCount: Int,
    val sampleCount: Int,
    val patternCount: Int,
    val version: Int,
    val compatibleVersion: Int,
    val flags: Int,
    val special: Int,
    val globalVolume: Int,
    val mixVolume: Int,
    val tempo: Int,
    val bpmSpeed: Int,
    val panningSeparation: Int,
    val pitchWheelDepth: Int
) {
    init {
        require(lengthInPatterns in 0..0xFFFF)
        require(instrumentCount in 0..0xFFFF)
        require(sampleCount in 0..0xFFFF)
        require(patternCount in 0..0xFFFF)
        require(version in 0..0xFFFF)
        require(compatibleVersion in 0..0xFFFF)
        require(flags in 0..0xFFFF)
        require(special in 0..0xFFFF)
        require(globalVolume in 0..0xFF)
        require(mixVolume in 0..0xFF)
        require(tempo in 0..0xFF)
        require(bpmSpeed in 0..0xFF)
        require(panningSeparation in 0..0xFF)
        require(pitchWheelDepth in 0..0xFF)
    }

    public companion object {
        public const val FLAG_STEREO: Int = 0x0001
        public const val FLAG_VOL0_MIX_OPTIMIZATIONS: Int = 0x0002
        public const val FLAG_USE_INSTRUMENTS: Int = 0x0004
        public const val FLAG_LINEAR_SLIDES: Int = 0x0008
        public const val FLAG_OLD_EFFECTS: Int = 0x0010
        public const val FLAG_LINK_EFFECTS: Int = 0x0020
        public const val FLAG_USE_MIDI_PITCH_CONTROLLER: Int = 0x0040
        public const val FLAG_REQUEST_EMBEDDED_MIDI_CONFIG: Int = 0x0080

        public const val SPECIAL_MESSAGE_ATTACHED: Int = 0x0001
        public const val SPECIAL_MIDI_CONFIG_EMBEDDED: Int = 0x0008
    }
}
