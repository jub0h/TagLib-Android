package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable, recursively typed JNI transport for one TagLib Variant. */
final class NativeComplexValue {

    static final int VOID = 0;
    static final int BOOLEAN = 1;
    static final int INT = 2;
    static final int UINT = 3;
    static final int LONG = 4;
    static final int ULONG = 5;
    static final int DOUBLE = 6;
    static final int STRING = 7;
    static final int STRING_LIST = 8;
    static final int BYTES = 9;
    static final int BYTES_LIST = 10;
    static final int LIST = 11;
    static final int MAP = 12;

    final int type;
    final boolean booleanValue;
    final long integerValue;
    final double decimalValue;
    final String stringValue;
    final String[] stringValues;
    final byte[] bytesValue;
    final byte[][] bytesValues;
    final NativeComplexValue[] listValues;
    final String[] mapKeys;
    final NativeComplexValue[] mapValues;

    NativeComplexValue(
            int type,
            boolean booleanValue,
            long integerValue,
            double decimalValue,
            String stringValue,
            String[] stringValues,
            byte[] bytesValue,
            byte[][] bytesValues,
            NativeComplexValue[] listValues,
            String[] mapKeys,
            NativeComplexValue[] mapValues
    ) {
        if (type < VOID || type > MAP) {
            throw new IllegalArgumentException("Unknown complex value type.");
        }
        this.type = type;
        this.booleanValue = booleanValue;
        this.integerValue = integerValue;
        this.decimalValue = decimalValue;
        this.stringValue = stringValue;
        this.stringValues = copyStrings(stringValues);
        this.bytesValue = bytesValue == null ? null : bytesValue.clone();
        this.bytesValues = copyBytesRows(bytesValues);
        this.listValues = copyValues(listValues);
        this.mapKeys = copyStrings(mapKeys);
        this.mapValues = copyValues(mapValues);
        if ((this.mapKeys == null) != (this.mapValues == null)
                || (this.mapKeys != null && this.mapKeys.length != this.mapValues.length)) {
            throw new IllegalArgumentException("Complex map keys and values must match.");
        }
    }

    private static String[] copyStrings(String[] source) {
        if (source == null) return null;
        String[] copy = source.clone();
        for (String value : copy) Objects.requireNonNull(value, "string element");
        return copy;
    }

    private static byte[][] copyBytesRows(byte[][] source) {
        if (source == null) return null;
        byte[][] copy = new byte[source.length][];
        for (int index = 0; index < source.length; index++) {
            copy[index] = Objects.requireNonNull(source[index], "byte row").clone();
        }
        return copy;
    }

    private static NativeComplexValue[] copyValues(NativeComplexValue[] source) {
        if (source == null) return null;
        NativeComplexValue[] copy = source.clone();
        for (NativeComplexValue value : copy) Objects.requireNonNull(value, "complex value");
        return copy;
    }
}
