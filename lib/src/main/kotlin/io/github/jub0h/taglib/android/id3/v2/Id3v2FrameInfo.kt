package io.github.jub0h.taglib.android.id3.v2

/**
 * Detached snapshot of one ID3v2 frame. [frameData] contains TagLib's rendered
 * representation, including its frame header; it is not guaranteed to be byte-for-byte
 * identical to the original source representation.
 */
public class Id3v2FrameInfo internal constructor(
    public val index: Int,
    public val frameId: String,
    public val dataSizeBytes: Int,
    public val headerSizeBytes: Int,
    public val readOnly: Boolean,
    public val tagAlterPreservation: Boolean,
    public val fileAlterPreservation: Boolean,
    public val groupingIdentity: Boolean,
    public val compression: Boolean,
    public val encryption: Boolean,
    public val unsynchronisation: Boolean,
    public val dataLengthIndicator: Boolean,
    frameData: ByteArray
) {
    private val data = frameData.clone()

    /** A defensive copy of the complete rendered frame, including its header. */
    public val frameData: ByteArray
        get() = data.clone()
}
