package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for Vorbis-specific technical properties. */
final class NativeVorbisAudioProperties {
    final int vorbisVersion;
    final int bitrateMaximum;
    final int bitrateNominal;
    final int bitrateMinimum;

    NativeVorbisAudioProperties(
            int vorbisVersion,
            int bitrateMaximum,
            int bitrateNominal,
            int bitrateMinimum
    ) {
        this.vorbisVersion = vorbisVersion;
        this.bitrateMaximum = bitrateMaximum;
        this.bitrateNominal = bitrateNominal;
        this.bitrateMinimum = bitrateMinimum;
    }
}
