package io.github.jub0h.taglib.android

/** Detached SeekHead target. Positions are byte offsets relative to Segment data or file start. */
data class MatroskaSeekHeadEntry internal constructor(
    val elementId: Int,
    val relativePosition: Long,
    val absolutePosition: Long?
)
