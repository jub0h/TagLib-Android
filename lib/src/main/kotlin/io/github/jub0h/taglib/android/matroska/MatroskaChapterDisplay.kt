package io.github.jub0h.taglib.android.matroska

/** One localized text representation of a Matroska chapter. */
data class MatroskaChapterDisplay(
    val text: String,
    val language: String = ""
)
