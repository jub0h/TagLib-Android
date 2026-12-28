package io.github.jub0h.taglib.android.internal;

/**
 * Immutable Java transport snapshot for common technical audio properties.
 *
 * Negative numeric values represent unavailable measurements. Zero is
 * preserved when a supported TagLib getter reports it. The Kotlin adapter
 * converts negative values to nullable public model properties.
 */
final class NativeAudioProperties {

    final long durationMillis;
    final int bitrateKbps;
    final int sampleRateHz;
    final int channels;

    NativeAudioProperties(
            long durationMillis,
            int bitrateKbps,
            int sampleRateHz,
            int channels
    ) {
        this.durationMillis = durationMillis;
        this.bitrateKbps = bitrateKbps;
        this.sampleRateHz = sampleRateHz;
        this.channels = channels;
    }
}