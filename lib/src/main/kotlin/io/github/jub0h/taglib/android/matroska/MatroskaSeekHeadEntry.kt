package io.github.jub0h.taglib.android.matroska

/** Detached SeekHead target. Positions are byte offsets relative to Segment data or file start. */
@ConsistentCopyVisibility
public data class MatroskaSeekHeadEntry internal constructor(
    val elementId: Int,
    val relativePosition: Long,
    val absolutePosition: Long?
)
