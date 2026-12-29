package io.github.jub0h.taglib.android.ogg

/** Aggregated structural information for one Ogg logical stream serial. */
public data class OggLogicalStreamInfo(
    val serialNumber: Long,
    val pageCount: Int,
    val firstPageSequenceNumber: Long,
    val lastPageSequenceNumber: Long,
    val firstGranulePosition: Long,
    val lastGranulePosition: Long,
    val hasBeginningOfStream: Boolean,
    val hasEndOfStream: Boolean
)
