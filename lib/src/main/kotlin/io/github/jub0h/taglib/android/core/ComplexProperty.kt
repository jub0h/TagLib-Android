package io.github.jub0h.taglib.android.core

import java.util.Collections
import java.util.LinkedHashMap

/**
 * A detached, typed value used by TagLib's generic complex-property API.
 *
 * The variants mirror the complete TagLib 2.3.2 Variant type set. Byte arrays,
 * lists, and maps are copied on construction and when exposed to callers.
 */
public sealed interface ComplexValue {

    /** An empty TagLib Variant. */
    public data object VoidValue : ComplexValue

    public data class BooleanValue(val value: Boolean) : ComplexValue
    public data class IntValue(val value: Int) : ComplexValue
    public data class UIntValue(val value: UInt) : ComplexValue
    public data class LongValue(val value: Long) : ComplexValue
    public data class ULongValue(val value: ULong) : ComplexValue
    public data class DoubleValue(val value: Double) : ComplexValue
    public data class StringValue(val value: String) : ComplexValue

    public class StringListValue(values: List<String>) : ComplexValue {
        public val values: List<String> = Collections.unmodifiableList(values.toList())

        override fun equals(other: Any?): Boolean =
            other is StringListValue && values == other.values

        override fun hashCode(): Int = values.hashCode()
        override fun toString(): String = "StringListValue(values=$values)"
    }

    public class BytesValue private constructor(
        private val content: ByteArray,
        @Suppress("UNUSED_PARAMETER") owned: Unit
    ) : ComplexValue {
        public constructor(bytes: ByteArray) : this(bytes.copyOf(), Unit)

        public val value: ByteArray get() = content.copyOf()
        internal val sizeBytes: Int get() = content.size
        internal val transportBytes: ByteArray get() = content

        override fun equals(other: Any?): Boolean =
            other is BytesValue && content.contentEquals(other.content)

        override fun hashCode(): Int = content.contentHashCode()
        override fun toString(): String = "BytesValue(size=${content.size})"

        public companion object {
            internal fun fromOwnedBytes(bytes: ByteArray): BytesValue = BytesValue(bytes, Unit)
        }
    }

    public class BytesListValue(values: List<ByteArray>) : ComplexValue {
        private val content = values.map { it.copyOf() }
        public val values: List<ByteArray> get() = Collections.unmodifiableList(content.map { it.copyOf() })

        override fun equals(other: Any?): Boolean = other is BytesListValue &&
            content.size == other.content.size && content.indices.all {
                content[it].contentEquals(other.content[it])
            }

        override fun hashCode(): Int = content.fold(1) { result, bytes ->
            31 * result + bytes.contentHashCode()
        }

        override fun toString(): String = "BytesListValue(count=${content.size})"
    }

    public class ListValue(values: List<ComplexValue>) : ComplexValue {
        public val values: List<ComplexValue> = Collections.unmodifiableList(values.toList())

        override fun equals(other: Any?): Boolean = other is ListValue && values == other.values
        override fun hashCode(): Int = values.hashCode()
        override fun toString(): String = "ListValue(values=$values)"
    }

    public class MapValue(values: Map<String, ComplexValue>) : ComplexValue {
        public val values: Map<String, ComplexValue> = Collections.unmodifiableMap(LinkedHashMap(values))

        override fun equals(other: Any?): Boolean = other is MapValue && values == other.values
        override fun hashCode(): Int = values.hashCode()
        override fun toString(): String = "MapValue(values=$values)"
    }
}
