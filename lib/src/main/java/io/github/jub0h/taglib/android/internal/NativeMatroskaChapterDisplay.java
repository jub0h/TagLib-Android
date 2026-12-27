package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for one Matroska chapter display. */
final class NativeMatroskaChapterDisplay {
    final String text;
    final String language;

    NativeMatroskaChapterDisplay(String text, String language) {
        this.text = Objects.requireNonNull(text, "text");
        this.language = Objects.requireNonNull(language, "language");
    }
}
