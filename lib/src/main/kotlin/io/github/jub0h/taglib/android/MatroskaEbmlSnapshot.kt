package io.github.jub0h.taglib.android

/** The structural kind of an EBML element payload. */
enum class MatroskaEbmlElementKind {
    MASTER, UNSIGNED_INTEGER, FLOAT, STRING, BINARY, DEFERRED_BINARY, VOID, OPAQUE
}

/** Detached structural description of one EBML element; payload bytes are never included. */
data class MatroskaEbmlElement internal constructor(
    val elementId: Int,
    val offset: Long,
    val headerSize: Long,
    val dataSize: Long,
    val totalSize: Long,
    val depth: Int,
    val parentElementId: Int,
    val payloadKind: MatroskaEbmlElementKind,
    val valueDecoded: Boolean,
    val payloadBytesExposed: Boolean,
    val decodedUnsignedValue: Long?,
    val decodedFloatingValue: Double?,
    val decodedStringValue: String?
)

/** A bounded EBML tree snapshot. [isComplete] indicates whether the full Segment was scanned. */
data class MatroskaEbmlSnapshot internal constructor(
    val elements: List<MatroskaEbmlElement>,
    val isComplete: Boolean
)
