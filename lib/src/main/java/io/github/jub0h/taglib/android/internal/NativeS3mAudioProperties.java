package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for Scream Tracker 3-specific technical properties. */
final class NativeS3mAudioProperties {
    final int lengthInPatterns;
    final boolean stereo;
    final int sampleCount;
    final int patternCount;
    final int flags;
    final int trackerVersion;
    final int fileFormatVersion;
    final int globalVolume;
    final int masterVolume;
    final int tempo;
    final int bpmSpeed;

    NativeS3mAudioProperties(
            int lengthInPatterns,
            boolean stereo,
            int sampleCount,
            int patternCount,
            int flags,
            int trackerVersion,
            int fileFormatVersion,
            int globalVolume,
            int masterVolume,
            int tempo,
            int bpmSpeed
    ) {
        this.lengthInPatterns = lengthInPatterns;
        this.stereo = stereo;
        this.sampleCount = sampleCount;
        this.patternCount = patternCount;
        this.flags = flags;
        this.trackerVersion = trackerVersion;
        this.fileFormatVersion = fileFormatVersion;
        this.globalVolume = globalVolume;
        this.masterVolume = masterVolume;
        this.tempo = tempo;
        this.bpmSpeed = bpmSpeed;
    }
}
