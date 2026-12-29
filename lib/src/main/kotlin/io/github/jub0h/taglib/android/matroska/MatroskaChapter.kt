package io.github.jub0h.taglib.android.matroska

import java.util.Collections

/**
 * One direct-child Matroska chapter represented by TagLib 2.3.2.
 *
 * Timestamps are nanoseconds. A null [timeEndNanoseconds] means no end time
 * was stored. The UID preserves its raw unsigned 64-bit EBML bit pattern and
 * can therefore appear negative when represented by Kotlin's signed Long.
 * This model does not represent nested ChapterAtom elements or chapter
 * references that are not exposed by TagLib's public Matroska API.
 */
public class MatroskaChapter @JvmOverloads constructor(
    public val timeStartNanoseconds: Long,
    public val timeEndNanoseconds: Long? = null,
    public val uid: Long = 0L,
    public val isHidden: Boolean = false,
    displays: List<MatroskaChapterDisplay> = emptyList()
) {
    /** Immutable localized display strings in their original order. */
    public val displays: List<MatroskaChapterDisplay> =
        Collections.unmodifiableList(displays.toList())
}
