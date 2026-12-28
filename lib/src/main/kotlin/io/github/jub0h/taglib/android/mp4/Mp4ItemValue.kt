package io.github.jub0h.taglib.android.mp4

import java.util.Collections

/** A detached MP4 item value. Binary payloads are copied at API boundaries. */
sealed interface Mp4ItemValue {
    data class BooleanValue(val value: Boolean) : Mp4ItemValue
    data class IntValue(val value: Int) : Mp4ItemValue
    data class IntPairValue(val first: Int, val second: Int) : Mp4ItemValue
    /** An unsigned 8-bit value represented as an Int in the range 0..255. */
    data class ByteValue(val value: Int) : Mp4ItemValue
    /** An unsigned 32-bit value represented as a Long in the range 0..2^32-1. */
    data class UIntValue(val value: Long) : Mp4ItemValue
    data class LongValue(val value: Long) : Mp4ItemValue
    class StringListValue(values: List<String>) : Mp4ItemValue {
        val values: List<String> = Collections.unmodifiableList(values.toList())
    }

    class ByteVectorListValue(values: List<ByteArray>) : Mp4ItemValue {
        private val storedValues = values.map { it.clone() }
        val values: List<ByteArray>
            get() = Collections.unmodifiableList(storedValues.map { it.clone() })

        internal fun copyValues(): List<ByteArray> = storedValues.map { it.clone() }
    }

    class CoverArtListValue(values: List<Mp4CoverArtValue>) : Mp4ItemValue {
        val values: List<Mp4CoverArtValue> = Collections.unmodifiableList(values.toList())
    }

    /** Raw TagLib STEM payload; structured STEM interpretation remains a later phase. */
    class StemValue(data: ByteArray) : Mp4ItemValue {
        private val storedData = data.clone()
        val data: ByteArray
            get() = storedData.clone()

        internal fun copyData(): ByteArray = storedData.clone()
    }

    /** Raw bytes after the outer ilst item atom header, preserved without interpretation. */
    class OpaqueValue(data: ByteArray) : Mp4ItemValue {
        private val storedData = data.clone()
        val data: ByteArray
            get() = storedData.clone()

        internal fun copyData(): ByteArray = storedData.clone()
    }
}

/** Detached image data carried by an MP4 `covr` item. */
class Mp4CoverArtValue(
    val format: Mp4CoverArtFormat,
    data: ByteArray
) {
    private val storedData = data.clone()
    val data: ByteArray
        get() = storedData.clone()

    internal fun copyData(): ByteArray = storedData.clone()
}
