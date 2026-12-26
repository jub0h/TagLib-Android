package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for TrueAudio-specific technical properties. */
final class NativeTtaAudioProperties {
    final int ttaVersion;
    final int bitsPerSample;
    final long sampleFrames;

    NativeTtaAudioProperties(int ttaVersion, int bitsPerSample, long sampleFrames) {
        this.ttaVersion = ttaVersion;
        this.bitsPerSample = bitsPerSample;
        this.sampleFrames = sampleFrames;
    }
}
