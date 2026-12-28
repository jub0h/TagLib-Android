package io.github.jub0h.taglib.android.id3.v2

/**
 * Detached snapshot of one ID3v2 frame. [frameData] contains TagLib's rendered
 * representation, including its frame header; it is not guaranteed to be byte-for-byte
 * identical to the original source representation.
 */
class Id3v2FrameInfo internal constructor(
    val index: Int,
    val frameId: String,
    val dataSizeBytes: Int,
    val headerSizeBytes: Int,
    val readOnly: Boolean,
    val tagAlterPreservation: Boolean,
    val fileAlterPreservation: Boolean,
    val groupingIdentity: Boolean,
    val compression: Boolean,
    val encryption: Boolean,
    val unsynchronisation: Boolean,
    val dataLengthIndicator: Boolean,
    frameData: ByteArray
) {
    private val data = frameData.clone()

    /** A defensive copy of the complete rendered frame, including its header. */
    val frameData: ByteArray
        get() = data.clone()
}
