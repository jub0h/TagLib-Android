package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for one TagLib VariantMap. */
final class NativeComplexProperty {

    final String[] keys;
    final NativeComplexValue[] values;

    NativeComplexProperty(String[] keys, NativeComplexValue[] values) {
        this.keys = Objects.requireNonNull(keys, "keys").clone();
        this.values = Objects.requireNonNull(values, "values").clone();
        if (this.keys.length != this.values.length) {
            throw new IllegalArgumentException("Complex map keys and values must match.");
        }
        for (int index = 0; index < this.keys.length; index++) {
            Objects.requireNonNull(this.keys[index], "map key");
            Objects.requireNonNull(this.values[index], "map value");
        }
    }
}
