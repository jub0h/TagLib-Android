package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for Speex-specific technical properties. */
final class NativeSpeexAudioProperties {
    final int speexVersion;
    final int bitrateNominal;

    NativeSpeexAudioProperties(int speexVersion, int bitrateNominal) {
        this.speexVersion = speexVersion;
        this.bitrateNominal = bitrateNominal;
    }
}
