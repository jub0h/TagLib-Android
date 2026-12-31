package io.github.jub0h.taglib.android.matroska

/** The structural kind of an EBML element payload. */
public enum class MatroskaEbmlElementKind {
    MASTER, UNSIGNED_INTEGER, FLOAT, STRING, BINARY, DEFERRED_BINARY, VOID, OPAQUE
}

/** A detached, typed view of an EBML element payload. */
public sealed interface MatroskaEbmlPayload {
    /** A master element whose children are represented by later snapshot entries. */
    public data class Master(val childrenDecoded: Boolean) : MatroskaEbmlPayload

    /** An unsigned EBML integer. [rawBits] preserves the complete 64-bit value. */
    public data class UnsignedInteger(val rawBits: Long) : MatroskaEbmlPayload {
        public val value: ULong get() = rawBits.toULong()
    }

    /** A decoded EBML floating-point value. */
    public data class FloatingPoint(val value: Double?) : MatroskaEbmlPayload

    /** A decoded UTF-8 text value. */
    public data class Text(val value: String?) : MatroskaEbmlPayload

    /** A binary payload that can be read separately when [readable] is true. */
    public data class Binary(
        val sizeBytes: Long,
        val deferred: Boolean,
        val readable: Boolean
    ) : MatroskaEbmlPayload

    /** A padding element; its bytes are never exposed. */
    public data class Void(val sizeBytes: Long) : MatroskaEbmlPayload

    /** An element whose semantic type is not represented by the pinned TagLib model. */
    public data class Opaque(val elementId: Int, val sizeBytes: Long) : MatroskaEbmlPayload
}

/** Detached structural description of one EBML element; no native object or payload is retained. */
@ConsistentCopyVisibility
public data class MatroskaEbmlElement internal constructor(
    val elementId: Int,
    val offset: Long,
    val headerSize: Long,
    val dataSize: Long,
    val totalSize: Long,
    val depth: Int,
    val parentElementId: Int,
    val payloadKind: MatroskaEbmlElementKind,
    val idLengthBytes: Int,
    val sizeLengthBytes: Int,
    val hasUnknownSize: Boolean,
    val binaryPayloadReadable: Boolean,
    val valueDecoded: Boolean,
    val payloadBytesExposed: Boolean,
    val decodedUnsignedValue: Long?,
    val decodedFloatingValue: Double?,
    val decodedStringValue: String?
) {
    /** Returns the value-preserving wrapper matching [payloadKind]. */
    val payload: MatroskaEbmlPayload
        get() = when (payloadKind) {
            MatroskaEbmlElementKind.MASTER -> MatroskaEbmlPayload.Master(valueDecoded)
            MatroskaEbmlElementKind.UNSIGNED_INTEGER ->
                decodedUnsignedValue?.let { MatroskaEbmlPayload.UnsignedInteger(it) }
                    ?: MatroskaEbmlPayload.Opaque(elementId, dataSize)
            MatroskaEbmlElementKind.FLOAT -> MatroskaEbmlPayload.FloatingPoint(decodedFloatingValue)
            MatroskaEbmlElementKind.STRING -> MatroskaEbmlPayload.Text(decodedStringValue)
            MatroskaEbmlElementKind.BINARY -> MatroskaEbmlPayload.Binary(dataSize, false, binaryPayloadReadable)
            MatroskaEbmlElementKind.DEFERRED_BINARY -> MatroskaEbmlPayload.Binary(dataSize, true, binaryPayloadReadable)
            MatroskaEbmlElementKind.VOID -> MatroskaEbmlPayload.Void(dataSize)
            MatroskaEbmlElementKind.OPAQUE -> MatroskaEbmlPayload.Opaque(elementId, dataSize)
        }
}

/** A bounded EBML tree snapshot. [isComplete] indicates whether the full Segment was scanned. */
@ConsistentCopyVisibility
public data class MatroskaEbmlSnapshot internal constructor(
    val elements: List<MatroskaEbmlElement>,
    val isComplete: Boolean
)
