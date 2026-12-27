package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for Extended Module-specific technical properties. */
final class NativeXmAudioProperties {
    final int lengthInPatterns;
    final int version;
    final int restartPosition;
    final int patternCount;
    final int instrumentCount;
    final long sampleCount;
    final int flags;
    final int tempo;
    final int bpmSpeed;

    NativeXmAudioProperties(
            int lengthInPatterns,
            int version,
            int restartPosition,
            int patternCount,
            int instrumentCount,
            long sampleCount,
            int flags,
            int tempo,
            int bpmSpeed
    ) {
        this.lengthInPatterns = lengthInPatterns;
        this.version = version;
        this.restartPosition = restartPosition;
        this.patternCount = patternCount;
        this.instrumentCount = instrumentCount;
        this.sampleCount = sampleCount;
        this.flags = flags;
        this.tempo = tempo;
        this.bpmSpeed = bpmSpeed;
    }
}
