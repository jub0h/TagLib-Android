package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for Matroska-specific technical audio properties. */
final class NativeMatroskaAudioProperties {
    final String docType;
    final int docTypeVersion;
    final String codecName;
    final String segmentTitle;
    final int bitsPerSample;

    NativeMatroskaAudioProperties(
            String docType,
            int docTypeVersion,
            String codecName,
            String segmentTitle,
            int bitsPerSample
    ) {
        this.docType = docType;
        this.docTypeVersion = docTypeVersion;
        this.codecName = codecName;
        this.segmentTitle = segmentTitle;
        this.bitsPerSample = bitsPerSample;
    }
}
