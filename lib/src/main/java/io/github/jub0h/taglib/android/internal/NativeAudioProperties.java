package io.github.jub0h.taglib.android.internal;

/**
 * Immutable Java transport snapshot for common technical audio properties.
 *
 * Non-positive numeric values represent unavailable measurements. The Kotlin
 * adapter converts those values to nullable public model properties.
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