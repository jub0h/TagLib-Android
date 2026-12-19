package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for one embedded-picture metadata record. */
final class NativeArtworkInfo {

    final int index;
    final long sizeBytes;
    final String mimeType;
    final String description;
    final String pictureType;
    final int width;
    final int height;
    final int colorDepth;
    final int numberOfColors;

    NativeArtworkInfo(
            int index,
            long sizeBytes,
            String mimeType,
            String description,
            String pictureType,
            int width,
            int height,
            int colorDepth,
            int numberOfColors
    ) {
        this.index = index;
        this.sizeBytes = sizeBytes;
        this.mimeType = mimeType;
        this.description = description;
        this.pictureType = pictureType;
        this.width = width;
        this.height = height;
        this.colorDepth = colorDepth;
        this.numberOfColors = numberOfColors;
    }
}
