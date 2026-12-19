package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/**
 * Immutable Java transport snapshot for common textual metadata.
 *
 * Property keys and value rows use matching indices. Each value row preserves
 * the order and multiplicity reported by TagLib. Unsupported metadata remains
 * separate from ordinary textual properties.
 */
final class NativeTagSnapshot {

    final String[] propertyKeys;
    final String[][] propertyValues;
    final String[] unsupportedData;

    NativeTagSnapshot(
            String[] propertyKeys,
            String[][] propertyValues,
            String[] unsupportedData
    ) {
        this.propertyKeys = copyStrings(propertyKeys, "propertyKeys");
        this.propertyValues = copyStringRows(propertyValues);
        this.unsupportedData = copyStrings(
                unsupportedData,
                "unsupportedData"
        );

        if (this.propertyKeys.length != this.propertyValues.length) {
            throw new IllegalArgumentException(
                    "Property keys and value rows must have matching lengths."
            );
        }
    }

    private static String[] copyStrings(String[] source, String name) {
        Objects.requireNonNull(source, name);

        String[] copy = source.clone();
        for (String value : copy) {
            Objects.requireNonNull(value, name + " element");
        }
        return copy;
    }

    private static String[][] copyStringRows(String[][] source) {
        Objects.requireNonNull(source, "propertyValues");

        String[][] copy = new String[source.length][];
        for (int index = 0; index < source.length; index++) {
            copy[index] = copyStrings(
                    source[index],
                    "propertyValues[" + index + "]"
            );
        }
        return copy;
    }
}