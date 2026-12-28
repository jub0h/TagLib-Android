package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for WAVE-specific technical audio properties. */
final class NativeWavAudioProperties {
    final int formatId;
    final int bitsPerSample;
    final long sampleFrames;

    NativeWavAudioProperties(int formatId, int bitsPerSample, long sampleFrames) {
        this.formatId = formatId;
        this.bitsPerSample = bitsPerSample;
        this.sampleFrames = sampleFrames;
    }
}
