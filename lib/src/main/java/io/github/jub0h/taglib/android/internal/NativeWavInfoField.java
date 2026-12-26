package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for one RIFF INFO field. */
final class NativeWavInfoField {
    final String id;
    final String value;

    NativeWavInfoField(String id, String value) {
        this.id = Objects.requireNonNull(id, "id");
        this.value = Objects.requireNonNull(value, "value");
    }
}
