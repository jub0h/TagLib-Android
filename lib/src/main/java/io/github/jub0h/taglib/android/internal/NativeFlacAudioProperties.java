package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for native FLAC and Ogg FLAC technical properties. */
final class NativeFlacAudioProperties {
    final int bitsPerSample;
    final long sampleFrames;
    final byte[] signature;

    NativeFlacAudioProperties(int bitsPerSample, long sampleFrames, byte[] signature) {
        if (bitsPerSample < 0 || sampleFrames < 0L) {
            throw new IllegalArgumentException("FLAC audio properties must not be negative.");
        }
        this.bitsPerSample = bitsPerSample;
        this.sampleFrames = sampleFrames;
        this.signature = signature.clone();
    }
}
