package io.github.jub0h.taglib.android.ogg

/** Aggregated structural information for one Ogg logical stream serial. */
@ConsistentCopyVisibility
public data class OggLogicalStreamInfo internal constructor(
    val serialNumber: Long,
    val pageCount: Int,
    val firstPageSequenceNumber: Long,
    val lastPageSequenceNumber: Long,
    val firstGranulePosition: Long,
    val lastGranulePosition: Long,
    val hasBeginningOfStream: Boolean,
    val hasEndOfStream: Boolean
)
