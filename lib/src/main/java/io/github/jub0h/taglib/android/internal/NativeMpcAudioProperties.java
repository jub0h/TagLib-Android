package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for Musepack-specific technical audio properties. */
final class NativeMpcAudioProperties {
    final int mpcVersion;
    final long totalFrames;
    final long sampleFrames;
    final int trackGainQ8_8;
    final int trackPeakQ8_8;
    final int albumGainQ8_8;
    final int albumPeakQ8_8;

    NativeMpcAudioProperties(
            int mpcVersion,
            long totalFrames,
            long sampleFrames,
            int trackGainQ8_8,
            int trackPeakQ8_8,
            int albumGainQ8_8,
            int albumPeakQ8_8
    ) {
        this.mpcVersion = mpcVersion;
        this.totalFrames = totalFrames;
        this.sampleFrames = sampleFrames;
        this.trackGainQ8_8 = trackGainQ8_8;
        this.trackPeakQ8_8 = trackPeakQ8_8;
        this.albumGainQ8_8 = albumGainQ8_8;
        this.albumPeakQ8_8 = albumPeakQ8_8;
    }
}
