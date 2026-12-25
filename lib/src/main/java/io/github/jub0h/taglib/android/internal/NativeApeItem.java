package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for an APE item snapshot or mutation input. */
final class NativeApeItem {
    final String key;
    final int typeCode;
    final String[] textValues;
    final byte[] binaryData;
    final boolean readOnly;

    NativeApeItem(
            String key,
            int typeCode,
            String[] textValues,
            byte[] binaryData,
            boolean readOnly
    ) {
        this.key = Objects.requireNonNull(key, "key");
        this.typeCode = typeCode;
        this.textValues = Objects.requireNonNull(textValues, "textValues").clone();
        this.binaryData = Objects.requireNonNull(binaryData, "binaryData").clone();
        this.readOnly = readOnly;
        for (String value : this.textValues) {
            Objects.requireNonNull(value, "textValues element");
        }
    }
}
