package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for DSF-specific technical audio properties. */
final class NativeDsfAudioProperties {
    final int formatVersion;
    final int formatId;
    final int channelType;
    final int bitsPerSample;
    final long sampleCount;
    final int blockSizePerChannel;

    NativeDsfAudioProperties(
            int formatVersion,
            int formatId,
            int channelType,
            int bitsPerSample,
            long sampleCount,
            int blockSizePerChannel
    ) {
        this.formatVersion = formatVersion;
        this.formatId = formatId;
        this.channelType = channelType;
        this.bitsPerSample = bitsPerSample;
        this.sampleCount = sampleCount;
        this.blockSizePerChannel = blockSizePerChannel;
    }
}
