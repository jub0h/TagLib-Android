package io.github.jub0h.taglib.android.mp4

import java.util.Collections

/** A detached MP4 item value. Binary payloads are copied at API boundaries. */
public sealed interface Mp4ItemValue {
    public data class BooleanValue(val value: Boolean) : Mp4ItemValue
    public data class IntValue(val value: Int) : Mp4ItemValue
    public data class IntPairValue(val first: Int, val second: Int) : Mp4ItemValue
    /** An unsigned 8-bit value represented as an Int in the range 0..255. */
    public data class ByteValue(val value: Int) : Mp4ItemValue
    /** An unsigned 32-bit value represented as a Long in the range 0..2^32-1. */
    public data class UIntValue(val value: Long) : Mp4ItemValue
    public data class LongValue(val value: Long) : Mp4ItemValue
    public class StringListValue(values: List<String>) : Mp4ItemValue {
        public val values: List<String> = Collections.unmodifiableList(values.toList())
    }

    public class ByteVectorListValue(values: List<ByteArray>) : Mp4ItemValue {
        private val storedValues = values.map { it.clone() }
        public val values: List<ByteArray>
            get() = Collections.unmodifiableList(storedValues.map { it.clone() })

        internal fun copyValues(): List<ByteArray> = storedValues.map { it.clone() }
    }

    public class CoverArtListValue(values: List<Mp4CoverArtValue>) : Mp4ItemValue {
        public val values: List<Mp4CoverArtValue> = Collections.unmodifiableList(values.toList())
    }

    /**
     * Raw TagLib STEM payload; structured STEM interpretation is not exposed.
     */
    public class StemValue(data: ByteArray) : Mp4ItemValue {
        private val storedData = data.clone()
        public val data: ByteArray
            get() = storedData.clone()

        internal fun copyData(): ByteArray = storedData.clone()
    }

    /** Raw bytes after the outer ilst item atom header, preserved without interpretation. */
    public class OpaqueValue(data: ByteArray) : Mp4ItemValue {
        private val storedData = data.clone()
        public val data: ByteArray
            get() = storedData.clone()

        internal fun copyData(): ByteArray = storedData.clone()
    }
}

/** Detached image data carried by an MP4 `covr` item. */
public class Mp4CoverArtValue(
    public val format: Mp4CoverArtFormat,
    data: ByteArray
) {
    private val storedData = data.clone()
    public val data: ByteArray
        get() = storedData.clone()

    internal fun copyData(): ByteArray = storedData.clone()
}
