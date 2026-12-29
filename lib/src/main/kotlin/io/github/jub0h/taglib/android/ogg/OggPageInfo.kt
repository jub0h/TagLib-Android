package io.github.jub0h.taglib.android.ogg

/**
 * Describes one physical Ogg page.
 *
 * [packetFragmentSizes] contains page-local lacing fragments, not necessarily
 * complete packet sizes. A packet may continue on a later page.
 */
@ConsistentCopyVisibility
public data class OggPageInfo internal constructor(
    val fileOffset: Long,
    val pageSizeBytes: Int,
    val headerSizeBytes: Int,
    val dataSizeBytes: Int,
    val streamSerialNumber: Long,
    val pageSequenceNumber: Long,
    val absoluteGranularPosition: Long,
    val firstPacketContinued: Boolean,
    val lastPacketCompleted: Boolean,
    val firstPageOfStream: Boolean,
    val lastPageOfStream: Boolean,
    val packetFragmentSizes: List<Int>
)
