package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for DSDIFF-specific technical audio properties. */
final class NativeDsdiffAudioProperties {
    final int bitsPerSample;
    final long sampleCount;

    NativeDsdiffAudioProperties(int bitsPerSample, long sampleCount) {
        this.bitsPerSample = bitsPerSample;
        this.sampleCount = sampleCount;
    }
}
