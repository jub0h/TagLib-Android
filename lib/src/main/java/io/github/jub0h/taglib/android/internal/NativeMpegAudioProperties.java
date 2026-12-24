package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for MPEG technical properties. */
final class NativeMpegAudioProperties {
    final long durationMillis;
    final long[] values;

    NativeMpegAudioProperties(long durationMillis, long[] values) {
        this.durationMillis = durationMillis;
        this.values = values.clone();
    }
}
