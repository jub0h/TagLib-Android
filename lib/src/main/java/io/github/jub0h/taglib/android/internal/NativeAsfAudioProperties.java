package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for ASF-specific technical audio properties. */
final class NativeAsfAudioProperties {
    final int bitsPerSample;
    final int codec;
    final String codecName;
    final String codecDescription;
    final boolean isEncrypted;

    NativeAsfAudioProperties(
            int bitsPerSample,
            int codec,
            String codecName,
            String codecDescription,
            boolean isEncrypted
    ) {
        this.bitsPerSample = bitsPerSample;
        this.codec = codec;
        this.codecName = Objects.requireNonNull(codecName, "codecName");
        this.codecDescription = Objects.requireNonNull(codecDescription, "codecDescription");
        this.isEncrypted = isEncrypted;
    }
}
