package io.github.jub0h.taglib.android.core

import java.util.Collections
import java.util.LinkedHashMap

/**
 * A detached, typed value used by TagLib's generic complex-property API.
 *
 * The variants mirror the complete TagLib 2.3.2 Variant type set. Byte arrays,
 * lists, and maps are copied on construction and when exposed to callers.
 */
sealed interface ComplexValue {

    /** An empty TagLib Variant. */
    data object VoidValue : ComplexValue

    data class BooleanValue(val value: Boolean) : ComplexValue
    data class IntValue(val value: Int) : ComplexValue
    data class UIntValue(val value: UInt) : ComplexValue
    data class LongValue(val value: Long) : ComplexValue
    data class ULongValue(val value: ULong) : ComplexValue
    data class DoubleValue(val value: Double) : ComplexValue
    data class StringValue(val value: String) : ComplexValue

    class StringListValue(values: List<String>) : ComplexValue {
        val values: List<String> = Collections.unmodifiableList(values.toList())

        override fun equals(other: Any?): Boolean =
            other is StringListValue && values == other.values

        override fun hashCode(): Int = values.hashCode()
        override fun toString(): String = "StringListValue(values=$values)"
    }

    class BytesValue private constructor(
        private val content: ByteArray,
        @Suppress("UNUSED_PARAMETER") owned: Unit
    ) : ComplexValue {
        constructor(bytes: ByteArray) : this(bytes.copyOf(), Unit)

        val value: ByteArray get() = content.copyOf()
        internal val sizeBytes: Int get() = content.size
        internal val transportBytes: ByteArray get() = content

        override fun equals(other: Any?): Boolean =
            other is BytesValue && content.contentEquals(other.content)

        override fun hashCode(): Int = content.contentHashCode()
        override fun toString(): String = "BytesValue(size=${content.size})"

        companion object {
            internal fun fromOwnedBytes(bytes: ByteArray): BytesValue = BytesValue(bytes, Unit)
        }
    }

    class BytesListValue(values: List<ByteArray>) : ComplexValue {
        private val content = values.map { it.copyOf() }
        val values: List<ByteArray> get() = Collections.unmodifiableList(content.map { it.copyOf() })

        override fun equals(other: Any?): Boolean = other is BytesListValue &&
            content.size == other.content.size && content.indices.all {
                content[it].contentEquals(other.content[it])
            }

        override fun hashCode(): Int = content.fold(1) { result, bytes ->
            31 * result + bytes.contentHashCode()
        }

        override fun toString(): String = "BytesListValue(count=${content.size})"
    }

    class ListValue(values: List<ComplexValue>) : ComplexValue {
        val values: List<ComplexValue> = Collections.unmodifiableList(values.toList())

        override fun equals(other: Any?): Boolean = other is ListValue && values == other.values
        override fun hashCode(): Int = values.hashCode()
        override fun toString(): String = "ListValue(values=$values)"
    }

    class MapValue(values: Map<String, ComplexValue>) : ComplexValue {
        val values: Map<String, ComplexValue> = Collections.unmodifiableMap(LinkedHashMap(values))

        override fun equals(other: Any?): Boolean = other is MapValue && values == other.values
        override fun hashCode(): Int = values.hashCode()
        override fun toString(): String = "MapValue(values=$values)"
    }
}
