package io.github.jub0h.taglib.android.matroska

import java.util.Collections

/**
 * One Matroska edition and its direct chapters in source order.
 *
 * The UID preserves its raw unsigned 64-bit EBML bit pattern. TagLib 2.3.2
 * exposes direct chapters and their displays, but not nested chapter atoms,
 * chapter tracks, segment references, or chapter processes.
 */
class MatroskaChapterEdition @JvmOverloads constructor(
    val uid: Long = 0L,
    val isDefault: Boolean = false,
    val isOrdered: Boolean = false,
    chapters: List<MatroskaChapter>
) {
    /** Immutable direct-child chapters in their original order. */
    val chapters: List<MatroskaChapter> =
        Collections.unmodifiableList(chapters.toList())
}
