package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for Impulse Tracker-specific technical properties. */
final class NativeItAudioProperties {
    final int lengthInPatterns;
    final boolean stereo;
    final int instrumentCount;
    final int sampleCount;
    final int patternCount;
    final int version;
    final int compatibleVersion;
    final int flags;
    final int special;
    final int globalVolume;
    final int mixVolume;
    final int tempo;
    final int bpmSpeed;
    final int panningSeparation;
    final int pitchWheelDepth;

    NativeItAudioProperties(
            int lengthInPatterns,
            boolean stereo,
            int instrumentCount,
            int sampleCount,
            int patternCount,
            int version,
            int compatibleVersion,
            int flags,
            int special,
            int globalVolume,
            int mixVolume,
            int tempo,
            int bpmSpeed,
            int panningSeparation,
            int pitchWheelDepth
    ) {
        this.lengthInPatterns = lengthInPatterns;
        this.stereo = stereo;
        this.instrumentCount = instrumentCount;
        this.sampleCount = sampleCount;
        this.patternCount = patternCount;
        this.version = version;
        this.compatibleVersion = compatibleVersion;
        this.flags = flags;
        this.special = special;
        this.globalVolume = globalVolume;
        this.mixVolume = mixVolume;
        this.tempo = tempo;
        this.bpmSpeed = bpmSpeed;
        this.panningSeparation = panningSeparation;
        this.pitchWheelDepth = pitchWheelDepth;
    }
}
