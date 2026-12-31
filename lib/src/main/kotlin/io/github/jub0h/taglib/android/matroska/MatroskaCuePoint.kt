package io.github.jub0h.taglib.android.matroska

/** One Matroska cue point; timeTicks uses the Segment TimestampScale context. */
@ConsistentCopyVisibility
public data class MatroskaCuePoint internal constructor(
    val timeTicks: Long,
    val positions: List<MatroskaCueTrackPosition>
)

/** Detached location and optional timing fields for one track at a cue point. */
@ConsistentCopyVisibility
public data class MatroskaCueTrackPosition internal constructor(
    val trackNumber: Long,
    val clusterPosition: Long,
    val relativePosition: Long?,
    val blockNumber: Long?,
    val durationSegmentTicks: Long?,
    val codecStatePosition: Long?,
    val referenceTimes: List<Long>
)
