package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for one embedded picture and its detached bytes. */
final class NativeArtwork {

    final int index;
    final byte[] data;
    final String mimeType;
    final String description;
    final String pictureType;
    final int width;
    final int height;
    final int colorDepth;
    final int numberOfColors;

    NativeArtwork(
            int index,
            byte[] data,
            String mimeType,
            String description,
            String pictureType,
            int width,
            int height,
            int colorDepth,
            int numberOfColors
    ) {
        this.index = index;
        this.data = Objects.requireNonNull(data, "data");
        this.mimeType = mimeType;
        this.description = description;
        this.pictureType = pictureType;
        this.width = width;
        this.height = height;
        this.colorDepth = colorDepth;
        this.numberOfColors = numberOfColors;
    }
}
