package io.github.jub0h.taglib.android.asf

/** Detached values supported by the public ASF attribute model. */
sealed interface AsfAttributeValue {
    /** ASF Unicode attribute text. */
    data class Text(val value: String) : AsfAttributeValue

    /** Opaque bytes stored by an ASF BytesType attribute. */
    class Binary(data: ByteArray) : AsfAttributeValue {
        private val content = data.copyOf()
        val data: ByteArray
            get() = content.copyOf()

        internal fun copyData(): ByteArray = content.copyOf()

        override fun equals(other: Any?): Boolean =
            other is Binary && content.contentEquals(other.content)

        override fun hashCode(): Int = content.contentHashCode()
        override fun toString(): String = "Binary(sizeBytes=${content.size})"
    }

    /** ASF BoolType attribute. */
    data class BooleanValue(val value: Boolean) : AsfAttributeValue

    /** Unsigned 16-bit ASF WordType value. */
    data class Word(val value: Int) : AsfAttributeValue {
        init {
            require(value in 0..0xFFFF) { "ASF Word values must be between 0 and 65535." }
        }
    }

    /** Unsigned 32-bit ASF DWordType value. */
    data class DWord(val value: Long) : AsfAttributeValue {
        init {
            require(value in 0L..0xFFFF_FFFFL) {
                "ASF DWord values must be between 0 and 4294967295."
            }
        }
    }

    /**
     * Unsigned 64-bit ASF QWordType value represented by its raw JVM Long bits.
     * Values above Long.MAX_VALUE are therefore exposed as negative Long values.
     */
    data class QWord(val value: Long) : AsfAttributeValue

    /** Opaque bytes stored by an ASF GuidType attribute. */
    class Guid(data: ByteArray) : AsfAttributeValue {
        private val content = data.copyOf()
        val data: ByteArray
            get() = content.copyOf()

        internal fun copyData(): ByteArray = content.copyOf()

        override fun equals(other: Any?): Boolean =
            other is Guid && content.contentEquals(other.content)

        override fun hashCode(): Int = content.contentHashCode()
        override fun toString(): String = "Guid(sizeBytes=${content.size})"
    }

    /**
     * Parsed ASF WM/Picture attribute. A malformed WM/Picture payload is exposed
     * as [Binary] instead, because TagLib does not produce a valid Picture for it.
     */
    class Picture(
        val mimeType: String,
        val description: String,
        val pictureType: String,
        data: ByteArray
    ) : AsfAttributeValue {
        private val content = data.copyOf()
        val data: ByteArray
            get() = content.copyOf()

        internal fun copyData(): ByteArray = content.copyOf()

        override fun equals(other: Any?): Boolean = other is Picture &&
            mimeType == other.mimeType && description == other.description &&
            pictureType == other.pictureType && content.contentEquals(other.content)

        override fun hashCode(): Int {
            var result = mimeType.hashCode()
            result = 31 * result + description.hashCode()
            result = 31 * result + pictureType.hashCode()
            result = 31 * result + content.contentHashCode()
            return result
        }

        override fun toString(): String =
            "Picture(mimeType=$mimeType, pictureType=$pictureType, sizeBytes=${content.size})"
    }
}
