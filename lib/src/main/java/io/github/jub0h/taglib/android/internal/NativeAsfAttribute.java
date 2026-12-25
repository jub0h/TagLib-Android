package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for one ASF attribute value. */
final class NativeAsfAttribute {
    final String name;
    final int valueKind;
    final int language;
    final int stream;
    final String textValue;
    final byte[] data;
    final long numericValue;
    final boolean booleanValue;
    final String pictureType;
    final String mimeType;
    final String description;

    NativeAsfAttribute(
            String name,
            int valueKind,
            int language,
            int stream,
            String textValue,
            byte[] data,
            long numericValue,
            boolean booleanValue,
            String pictureType,
            String mimeType,
            String description
    ) {
        this.name = Objects.requireNonNull(name, "name");
        this.valueKind = valueKind;
        this.language = language;
        this.stream = stream;
        this.textValue = Objects.requireNonNull(textValue, "textValue");
        this.data = Objects.requireNonNull(data, "data").clone();
        this.numericValue = numericValue;
        this.booleanValue = booleanValue;
        this.pictureType = Objects.requireNonNull(pictureType, "pictureType");
        this.mimeType = Objects.requireNonNull(mimeType, "mimeType");
        this.description = Objects.requireNonNull(description, "description");
    }
}
