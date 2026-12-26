package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for AIFF-specific technical audio properties. */
final class NativeAiffAudioProperties {
    final int bitsPerSample;
    final long sampleFrames;
    final boolean isAiffC;
    final byte[] compressionType;
    final String compressionName;

    NativeAiffAudioProperties(
            int bitsPerSample,
            long sampleFrames,
            boolean isAiffC,
            byte[] compressionType,
            String compressionName
    ) {
        this.bitsPerSample = bitsPerSample;
        this.sampleFrames = sampleFrames;
        this.isAiffC = isAiffC;
        this.compressionType = Objects.requireNonNull(
                compressionType, "compressionType").clone();
        this.compressionName = Objects.requireNonNull(compressionName, "compressionName");
    }
}
