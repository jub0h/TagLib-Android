package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for one MP4 cover-art value. */
final class NativeMp4CoverArt {
    final int format;
    final byte[] data;

    NativeMp4CoverArt(int format, byte[] data) {
        this.format = format;
        this.data = Objects.requireNonNull(data, "data").clone();
    }
}
