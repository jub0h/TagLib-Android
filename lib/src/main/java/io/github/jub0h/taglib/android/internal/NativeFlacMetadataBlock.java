package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for a parsed FLAC PICTURE metadata block. */
final class NativeFlacMetadataBlock {
    final int typeCode;
    final int pictureType;
    final long payloadLength;
    final String mimeType;
    final String description;
    final int width;
    final int height;
    final int colorDepth;
    final int numberOfColors;
    final byte[] data;

    NativeFlacMetadataBlock(
            int typeCode,
            int pictureType,
            long payloadLength,
            String mimeType,
            String description,
            int width,
            int height,
            int colorDepth,
            int numberOfColors,
            byte[] data
    ) {
        this.typeCode = typeCode;
        this.pictureType = pictureType;
        if (payloadLength < 0L) {
            throw new IllegalArgumentException("payloadLength must not be negative.");
        }
        this.payloadLength = payloadLength;
        this.mimeType = Objects.requireNonNull(mimeType, "mimeType");
        this.description = Objects.requireNonNull(description, "description");
        this.width = width;
        this.height = height;
        this.colorDepth = colorDepth;
        this.numberOfColors = numberOfColors;
        this.data = Objects.requireNonNull(data, "data").clone();
    }
}
