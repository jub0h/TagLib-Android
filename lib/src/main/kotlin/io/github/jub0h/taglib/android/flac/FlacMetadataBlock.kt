package io.github.jub0h.taglib.android.flac

/**
 * Immutable representation of a FLAC metadata block payload supported by
 * TagLib's public FLAC metadata-block API.
 *
 * [payloadLength] excludes the four-byte FLAC metadata block header.
 */
sealed interface FlacMetadataBlock {
    val typeCode: Int
    val payloadLength: Long

    /** A parsed FLAC PICTURE block. */
    class Picture internal constructor(
        val pictureType: Int,
        val mimeType: String,
        val description: String,
        val width: Int,
        val height: Int,
        val colorDepth: Int,
        val numberOfColors: Int,
        data: ByteArray,
        override val payloadLength: Long
    ) : FlacMetadataBlock {
        private val imageData = data.copyOf()

        override val typeCode: Int = FlacMetadataBlock.PICTURE_BLOCK_TYPE

        /** Returns a detached copy of the image bytes. */
        val data: ByteArray
            get() = imageData.copyOf()

        init {
            require(pictureType in 0..31) { "pictureType must be within the TagLib FLAC picture type range." }
            require(width >= 0 && height >= 0) { "Picture dimensions must not be negative." }
            require(colorDepth >= 0 && numberOfColors >= 0) {
                "Picture color metadata must not be negative."
            }
            require(payloadLength in 0L..FlacMetadataBlock.MAX_METADATA_BLOCK_PAYLOAD_BYTES) {
                "payloadLength exceeds the FLAC metadata block limit."
            }
        }

        override fun toString(): String =
            "Picture(pictureType=$pictureType, mimeType=$mimeType, width=$width, height=$height, payloadLength=$payloadLength)"
    }

    /**
     * An opaque block payload created by the caller. TagLib cannot enumerate
     * existing unknown blocks from a FLAC file through its public File API.
     */
    class Unknown internal constructor(
        override val typeCode: Int,
        payload: ByteArray
    ) : FlacMetadataBlock {
        private val blockPayload = payload.copyOf()

        override val payloadLength: Long = blockPayload.size.toLong()

        /** Returns a detached copy of the opaque block payload. */
        val data: ByteArray
            get() = blockPayload.copyOf()

        init {
            require(typeCode in FlacMetadataBlock.FIRST_UNKNOWN_BLOCK_TYPE..FlacMetadataBlock.LAST_UNKNOWN_BLOCK_TYPE) {
                "Unknown FLAC metadata block type must be in 7..126."
            }
            require(payloadLength <= FlacMetadataBlock.MAX_METADATA_BLOCK_PAYLOAD_BYTES) {
                "payload exceeds the FLAC metadata block limit."
            }
        }

        override fun toString(): String =
            "Unknown(typeCode=$typeCode, payloadLength=$payloadLength)"
    }

    companion object {
        const val PICTURE_BLOCK_TYPE: Int = 6
        const val FIRST_UNKNOWN_BLOCK_TYPE: Int = 7
        const val LAST_UNKNOWN_BLOCK_TYPE: Int = 126
        const val MAX_METADATA_BLOCK_PAYLOAD_BYTES: Long = 0x00FF_FFFFL
    }
}
