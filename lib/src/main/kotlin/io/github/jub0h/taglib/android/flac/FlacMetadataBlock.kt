package io.github.jub0h.taglib.android.flac

/**
 * Immutable representation of a FLAC metadata block payload supported by
 * TagLib's public FLAC metadata-block API.
 *
 * [payloadLength] excludes the four-byte FLAC metadata block header.
 */
public sealed interface FlacMetadataBlock {
    public val typeCode: Int
    public val payloadLength: Long

    /** A parsed FLAC PICTURE block. */
    public class Picture internal constructor(
        public val pictureType: Int,
        public val mimeType: String,
        public val description: String,
        public val width: Int,
        public val height: Int,
        public val colorDepth: Int,
        public val numberOfColors: Int,
        data: ByteArray,
        override val payloadLength: Long
    ) : FlacMetadataBlock {
        private val imageData = data.copyOf()

        override val typeCode: Int = FlacMetadataBlock.PICTURE_BLOCK_TYPE

        /** Returns a detached copy of the image bytes. */
        public val data: ByteArray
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
    public class Unknown internal constructor(
        override val typeCode: Int,
        payload: ByteArray
    ) : FlacMetadataBlock {
        private val blockPayload = payload.copyOf()

        override val payloadLength: Long = blockPayload.size.toLong()

        /** Returns a detached copy of the opaque block payload. */
        public val data: ByteArray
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

    public companion object {
        public const val PICTURE_BLOCK_TYPE: Int = 6
        public const val FIRST_UNKNOWN_BLOCK_TYPE: Int = 7
        public const val LAST_UNKNOWN_BLOCK_TYPE: Int = 126
        public const val MAX_METADATA_BLOCK_PAYLOAD_BYTES: Long = 0x00FF_FFFFL
    }
}
