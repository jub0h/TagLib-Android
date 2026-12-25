package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for Monkey's Audio technical properties. */
final class NativeApeAudioProperties {
    final int version;
    final int bitsPerSample;
    final long sampleFrames;
    final long durationMillis;
    final int bitrateKbps;
    final int sampleRateHz;
    final int channels;

    NativeApeAudioProperties(
            int version,
            int bitsPerSample,
            long sampleFrames,
            long durationMillis,
            int bitrateKbps,
            int sampleRateHz,
            int channels
    ) {
        this.version = version;
        this.bitsPerSample = bitsPerSample;
        this.sampleFrames = sampleFrames;
        this.durationMillis = durationMillis;
        this.bitrateKbps = bitrateKbps;
        this.sampleRateHz = sampleRateHz;
        this.channels = channels;
    }
}
