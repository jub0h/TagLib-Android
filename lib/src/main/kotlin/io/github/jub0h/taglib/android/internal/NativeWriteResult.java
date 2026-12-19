package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/**
 * Immutable Java transport result for properties TagLib could not apply.
 *
 * Property keys and value rows use matching indices. Each row preserves the
 * values rejected for its corresponding key.
 */
final class NativeWriteResult {

    final String[] unhandledPropertyKeys;
    final String[][] unhandledPropertyValues;

    NativeWriteResult(
            String[] unhandledPropertyKeys,
            String[][] unhandledPropertyValues
    ) {
        this.unhandledPropertyKeys = copyStrings(
                unhandledPropertyKeys,
                "unhandledPropertyKeys"
        );
        this.unhandledPropertyValues = copyStringRows(
                unhandledPropertyValues
        );

        if (this.unhandledPropertyKeys.length
                != this.unhandledPropertyValues.length) {
            throw new IllegalArgumentException(
                    "Unhandled property keys and value rows must have matching lengths."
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
        Objects.requireNonNull(source, "unhandledPropertyValues");

        String[][] copy = new String[source.length][];
        for (int index = 0; index < source.length; index++) {
            copy[index] = copyStrings(
                    source[index],
                    "unhandledPropertyValues[" + index + "]"
            );
        }
        return copy;
    }
}