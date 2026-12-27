package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for one Matroska chapter edition. */
final class NativeMatroskaChapterEdition {
    final long uid;
    final boolean isDefault;
    final boolean isOrdered;
    final NativeMatroskaChapter[] chapters;

    NativeMatroskaChapterEdition(
            long uid,
            boolean isDefault,
            boolean isOrdered,
            NativeMatroskaChapter[] chapters
    ) {
        this.uid = uid;
        this.isDefault = isDefault;
        this.isOrdered = isOrdered;
        this.chapters = Objects.requireNonNull(chapters, "chapters").clone();
        for (NativeMatroskaChapter chapter : this.chapters) {
            Objects.requireNonNull(chapter, "chapter");
        }
    }
}
