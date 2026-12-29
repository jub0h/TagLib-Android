package io.github.jub0h.taglib.android.mp4

/** Detached snapshot of one MP4 metadata item. */
public data class Mp4Item(
    val key: String,
    val value: Mp4ItemValue,
    /** Raw MP4 data-atom type, 255 for STEM values, or -1 when opaque. */
    val atomDataType: Int = when (value) {
        is Mp4ItemValue.OpaqueValue -> -1
        is Mp4ItemValue.ByteVectorListValue -> 0
        else -> 255
    },
    /** Handler selected by TagLib. UNKNOWN is accepted for newly constructed values. */
    val handler: Mp4ItemHandler = Mp4ItemHandler.UNKNOWN
) {
    public val type: Mp4ItemType
        get() = when (value) {
            is Mp4ItemValue.BooleanValue -> Mp4ItemType.BOOL
            is Mp4ItemValue.IntValue -> Mp4ItemType.INT
            is Mp4ItemValue.IntPairValue -> Mp4ItemType.INT_PAIR
            is Mp4ItemValue.ByteValue -> Mp4ItemType.BYTE
            is Mp4ItemValue.UIntValue -> Mp4ItemType.UINT
            is Mp4ItemValue.LongValue -> Mp4ItemType.LONG_LONG
            is Mp4ItemValue.StringListValue -> Mp4ItemType.STRING_LIST
            is Mp4ItemValue.ByteVectorListValue -> Mp4ItemType.BYTE_VECTOR_LIST
            is Mp4ItemValue.CoverArtListValue -> Mp4ItemType.COVER_ART_LIST
            is Mp4ItemValue.StemValue -> Mp4ItemType.STEM
            is Mp4ItemValue.OpaqueValue -> Mp4ItemType.OPAQUE
        }

    init {
        require(key.isNotEmpty()) { "MP4 item keys must not be empty." }
        require((value is Mp4ItemValue.OpaqueValue && atomDataType == -1) ||
            (value !is Mp4ItemValue.OpaqueValue && atomDataType in 0..255)) {
            "atomDataType must be in 0..255, or -1 for opaque items."
        }
        require(value !is Mp4ItemValue.StemValue || atomDataType == 255) {
            "STEM values use the default atom data type."
        }
    }
}
