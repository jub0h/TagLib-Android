package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for MP4-specific technical audio properties. */
final class NativeMp4AudioProperties {
    final long durationMillis;
    final int bitrateKbps;
    final int sampleRateHz;
    final int channels;
    final int bitsPerSample;
    final boolean isEncrypted;
    final int codec;
    final String codecId;

    NativeMp4AudioProperties(
            long durationMillis,
            int bitrateKbps,
            int sampleRateHz,
            int channels,
            int bitsPerSample,
            boolean isEncrypted,
            int codec,
            String codecId
    ) {
        this.durationMillis = durationMillis;
        this.bitrateKbps = bitrateKbps;
        this.sampleRateHz = sampleRateHz;
        this.channels = channels;
        this.bitsPerSample = bitsPerSample;
        this.isEncrypted = isEncrypted;
        this.codec = codec;
        this.codecId = Objects.requireNonNull(codecId, "codecId");
    }
}
