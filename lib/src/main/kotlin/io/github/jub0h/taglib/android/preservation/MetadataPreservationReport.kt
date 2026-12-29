package io.github.jub0h.taglib.android.preservation

import io.github.jub0h.taglib.android.core.AudioFormat
import java.util.Collections

/** The kind of opaque or unsupported metadata described by a preservation report. */
public enum class MetadataPreservationKind {
    UNSUPPORTED_TAG_PROPERTY,
    ID3V2_HEADER,
    ID3V2_FRAME,
    APE_ITEM,
    ASF_ATTRIBUTE,
    FLAC_UNKNOWN_BLOCKS,
    MP4_ITEM,
    MP4_ATOM,
    RIFF_CHUNK,
    AIFF_CHUNK,
    DSDIFF_CHUNK,
    MATROSKA_EBML_ELEMENT
}

/** What the current TagLib writer and binding safety checks establish for one record. */
public enum class MetadataPreservationState {
    /** The TagLib writer retains this record when unrelated supported metadata is edited. */
    PRESERVED_BY_TAGLIB,

    /** The binding rejects a save that would make TagLib discard this record. */
    SAVE_REJECTED_TO_PREVENT_DATA_LOSS,

    /** TagLib's public API does not expose the record or its payload for enumeration. */
    NOT_ENUMERABLE,

    /** The record is visible, but the pinned writer does not provide a verified preservation guarantee. */
    PRESERVATION_NOT_VERIFIED
}

/** A detached description of one opaque or preservation-sensitive metadata record. */
@ConsistentCopyVisibility
public data class MetadataPreservationEntry internal constructor(
    val kind: MetadataPreservationKind,
    val identifier: String,
    /** Position in the corresponding format-specific snapshot, when available. */
    val index: Int? = null,
    /** Absolute source-file offset, when the format-specific snapshot provides one. */
    val offsetBytes: Long? = null,
    /** Payload size, excluding the record header, when known. */
    val sizeBytes: Long? = null,
    /** Whether an existing public API can return the record's payload or rendered data. */
    val payloadReadable: Boolean,
    val state: MetadataPreservationState,
    val detail: String
) {
    init {
        require(identifier.isNotEmpty()) { "Metadata identifiers must not be empty." }
        require(index == null || index >= 0) { "Metadata indexes must not be negative." }
        require(offsetBytes == null || offsetBytes >= 0L) {
            "Metadata offsets must not be negative."
        }
        require(sizeBytes == null || sizeBytes >= 0L) {
            "Metadata payload sizes must not be negative."
        }
        require(detail.isNotEmpty()) { "Metadata preservation details must not be empty." }
    }
}

/** A format-level limitation that prevents complete unknown-metadata inspection. */
@ConsistentCopyVisibility
public data class MetadataPreservationLimitation internal constructor(
    val kind: MetadataPreservationKind,
    val detail: String
) {
    init {
        require(detail.isNotEmpty()) { "Metadata preservation limitations must not be empty." }
    }
}

/**
 * Immutable inspection result for opaque metadata exposed by the active parser.
 *
 * A [PRESERVED_BY_TAGLIB][MetadataPreservationState.PRESERVED_BY_TAGLIB] state is
 * based on the pinned TagLib 2.3.2 writer path; it is not a byte-for-byte identity
 * guarantee. [PRESERVATION_NOT_VERIFIED][MetadataPreservationState.PRESERVATION_NOT_VERIFIED]
 * records must not be treated as safe to rewrite without format-specific validation.
 * Entries are limited to records exposed by the binding; consult [limitations] for
 * format areas that cannot be fully inventoried. The report does not modify metadata
 * or perform a save.
 */
public class MetadataPreservationReport internal constructor(
    public val format: AudioFormat,
    entries: List<MetadataPreservationEntry>,
    limitations: List<MetadataPreservationLimitation>
) {
    /** Opaque and preservation-sensitive records found by the available inspectors. */
    public val entries: List<MetadataPreservationEntry> =
        Collections.unmodifiableList(ArrayList(entries))

    /** Reasons why the report cannot fully classify or expose some source data. */
    public val limitations: List<MetadataPreservationLimitation> =
        Collections.unmodifiableList(ArrayList(limitations))

    /** True when a record or format-specific area lacks a complete preservation guarantee. */
    public val hasUnverifiedPreservation: Boolean
        get() = limitations.isNotEmpty() || entries.any {
            it.state == MetadataPreservationState.PRESERVATION_NOT_VERIFIED ||
                it.state == MetadataPreservationState.NOT_ENUMERABLE
        }

    /** True when the binding will reject a save to avoid losing a source record. */
    public val hasSaveProtection: Boolean
        get() = entries.any {
            it.state == MetadataPreservationState.SAVE_REJECTED_TO_PREVENT_DATA_LOSS
        }

    /** True when at least one metadata family or payload region cannot be fully enumerated. */
    public val hasNonEnumerableData: Boolean
        get() = entries.any {
            it.state == MetadataPreservationState.NOT_ENUMERABLE ||
                (it.kind == MetadataPreservationKind.MATROSKA_EBML_ELEMENT && !it.payloadReadable)
        } || limitations.any {
            it.kind == MetadataPreservationKind.FLAC_UNKNOWN_BLOCKS ||
                it.kind == MetadataPreservationKind.AIFF_CHUNK ||
                it.kind == MetadataPreservationKind.DSDIFF_CHUNK ||
                it.kind == MetadataPreservationKind.MATROSKA_EBML_ELEMENT
        }
}
