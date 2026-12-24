package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for an MP4 item snapshot or mutation input. */
final class NativeMp4Item {
    final String key;
    final int typeCode;
    final int atomDataType;
    final String handler;
    final boolean booleanValue;
    final long[] numericValues;
    final String[] stringValues;
    final byte[][] binaryValues;
    final NativeMp4CoverArt[] coverArts;

    NativeMp4Item(
            String key,
            int typeCode,
            int atomDataType,
            String handler,
            boolean booleanValue,
            long[] numericValues,
            String[] stringValues,
            byte[][] binaryValues,
            NativeMp4CoverArt[] coverArts
    ) {
        this.key = Objects.requireNonNull(key, "key");
        this.typeCode = typeCode;
        this.atomDataType = atomDataType;
        this.handler = Objects.requireNonNull(handler, "handler");
        this.booleanValue = booleanValue;
        this.numericValues = Objects.requireNonNull(numericValues, "numericValues").clone();
        this.stringValues = Objects.requireNonNull(stringValues, "stringValues").clone();
        this.binaryValues = cloneBinaryValues(binaryValues);
        this.coverArts = Objects.requireNonNull(coverArts, "coverArts").clone();
        for (NativeMp4CoverArt coverArt : this.coverArts) {
            Objects.requireNonNull(coverArt, "coverArts element");
        }
    }

    private static byte[][] cloneBinaryValues(byte[][] values) {
        Objects.requireNonNull(values, "binaryValues");
        byte[][] copy = new byte[values.length][];
        for (int index = 0; index < values.length; index++) {
            copy[index] = Objects.requireNonNull(values[index], "binaryValues element").clone();
        }
        return copy;
    }
}
