package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for WavPack-specific technical audio properties. */
final class NativeWavPackAudioProperties {
    final int version;
    final int bitsPerSample;
    final boolean isLossless;
    final boolean isDsd;
    final long sampleFrames;

    NativeWavPackAudioProperties(
            int version,
            int bitsPerSample,
            boolean isLossless,
            boolean isDsd,
            long sampleFrames
    ) {
        this.version = version;
        this.bitsPerSample = bitsPerSample;
        this.isLossless = isLossless;
        this.isDsd = isDsd;
        this.sampleFrames = sampleFrames;
    }
}
