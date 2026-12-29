package io.github.jub0h.taglib.android.flac

import io.github.jub0h.taglib.android.internal.NativeSessionAdapter

/**
 * Encodes and decodes FLAC metadata block payloads using TagLib 2.3.2.
 *
 * The returned byte arrays contain only the block payload, not the FLAC
 * metadata block header.
 */
public object FlacMetadataBlockCodec {

    /** Parses a PICTURE payload with TagLib. */
    @JvmStatic
    public fun decodePicture(payload: ByteArray): FlacMetadataBlock.Picture {
        validatePayloadSize(payload.size)
        return NativeSessionAdapter.decodeFlacPicture(payload.copyOf())
    }

    /** Creates and serializes a PICTURE payload with TagLib. */
    @JvmStatic
    public fun createPicture(
        pictureType: Int,
        mimeType: String,
        description: String = "",
        width: Int = 0,
        height: Int = 0,
        colorDepth: Int = 0,
        numberOfColors: Int = 0,
        data: ByteArray
    ): FlacMetadataBlock.Picture {
        require(pictureType in 0..31) { "pictureType must be within the TagLib FLAC picture type range." }
        require(width >= 0 && height >= 0) { "Picture dimensions must not be negative." }
        require(colorDepth >= 0 && numberOfColors >= 0) {
            "Picture color metadata must not be negative."
        }
        validatePayloadSize(data.size)
        val payload = NativeSessionAdapter.renderFlacPicture(
            pictureType, mimeType, description, width, height, colorDepth,
            numberOfColors, data.copyOf()
        )
        return decodePicture(payload)
    }

    /** Creates an opaque block using a reserved/unknown FLAC block type. */
    @JvmStatic
    public fun createUnknown(typeCode: Int, payload: ByteArray): FlacMetadataBlock.Unknown {
        require(typeCode in FlacMetadataBlock.FIRST_UNKNOWN_BLOCK_TYPE..
            FlacMetadataBlock.LAST_UNKNOWN_BLOCK_TYPE) {
            "Unknown FLAC metadata block type must be in 7..126."
        }
        validatePayloadSize(payload.size)
        val rendered = NativeSessionAdapter.renderFlacUnknown(typeCode, payload.copyOf())
        return FlacMetadataBlock.Unknown(typeCode, rendered)
    }

    /** Renders the payload represented by [block]. */
    @JvmStatic
    public fun render(block: FlacMetadataBlock): ByteArray = when (block) {
        is FlacMetadataBlock.Picture -> NativeSessionAdapter.renderFlacPicture(
            block.pictureType, block.mimeType, block.description, block.width,
            block.height, block.colorDepth, block.numberOfColors, block.data
        )
        is FlacMetadataBlock.Unknown -> NativeSessionAdapter.renderFlacUnknown(
            block.typeCode, block.data
        )
    }

    private fun validatePayloadSize(size: Int) {
        require(size.toLong() <= FlacMetadataBlock.MAX_METADATA_BLOCK_PAYLOAD_BYTES) {
            "FLAC metadata block payload exceeds 0xFFFFFF bytes."
        }
    }
}
