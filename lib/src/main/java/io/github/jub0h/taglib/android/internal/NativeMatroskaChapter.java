package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for one direct-child Matroska chapter. */
final class NativeMatroskaChapter {
    final long timeStartNanoseconds;
    final long timeEndNanoseconds;
    final long uid;
    final boolean hidden;
    final NativeMatroskaChapterDisplay[] displays;

    NativeMatroskaChapter(
            long timeStartNanoseconds,
            long timeEndNanoseconds,
            long uid,
            boolean hidden,
            NativeMatroskaChapterDisplay[] displays
    ) {
        this.timeStartNanoseconds = timeStartNanoseconds;
        this.timeEndNanoseconds = timeEndNanoseconds;
        this.uid = uid;
        this.hidden = hidden;
        this.displays = Objects.requireNonNull(displays, "displays").clone();
        for (NativeMatroskaChapterDisplay display : this.displays) {
            Objects.requireNonNull(display, "display");
        }
    }
}
