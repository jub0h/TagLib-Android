package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for Shorten-specific technical audio properties. */
final class NativeShortenAudioProperties {
    final int shortenVersion;
    final int fileType;
    final int bitsPerSample;
    final long sampleFrames;

    NativeShortenAudioProperties(
            int shortenVersion,
            int fileType,
            int bitsPerSample,
            long sampleFrames
    ) {
        this.shortenVersion = shortenVersion;
        this.fileType = fileType;
        this.bitsPerSample = bitsPerSample;
        this.sampleFrames = sampleFrames;
    }
}
