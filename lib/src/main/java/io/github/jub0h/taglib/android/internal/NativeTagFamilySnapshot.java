package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/**
 * Immutable JNI transport for one tag-family metadata snapshot.
 */
final class NativeTagFamilySnapshot {
    final String typeName;
    final String[] propertyKeys;
    final String[][] propertyValues;
    final String[] unsupportedData;
    final String[] complexPropertyKeys;
    final boolean presentInSource;

    NativeTagFamilySnapshot(
            String typeName,
            String[] propertyKeys,
            String[][] propertyValues,
            String[] unsupportedData,
            String[] complexPropertyKeys,
            boolean presentInSource
    ) {
        this.typeName = Objects.requireNonNull(typeName, "typeName");
        this.propertyKeys = copyStrings(propertyKeys, "propertyKeys");
        this.propertyValues = copyRows(propertyValues);
        this.unsupportedData = copyStrings(unsupportedData, "unsupportedData");
        this.complexPropertyKeys = copyStrings(complexPropertyKeys, "complexPropertyKeys");
        this.presentInSource = presentInSource;
        if (this.propertyKeys.length != this.propertyValues.length) {
            throw new IllegalArgumentException("Property keys and value rows must match.");
        }
    }

    private static String[] copyStrings(String[] source, String name) {
        String[] copy = Objects.requireNonNull(source, name).clone();
        for (String value : copy) Objects.requireNonNull(value, name + " element");
        return copy;
    }

    private static String[][] copyRows(String[][] source) {
        Objects.requireNonNull(source, "propertyValues");
        String[][] copy = new String[source.length][];
        for (int i = 0; i < source.length; i++) {
            copy[i] = copyStrings(source[i], "propertyValues[" + i + "]");
        }
        return copy;
    }
}
