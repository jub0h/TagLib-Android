package io.github.jub0h.taglib.android.simpleformats

/**
 * Detached information about one root-level or immediate child DSDIFF chunk.
 *
 * [index] is the position in [DsdiffChunkSnapshot.chunks]. [parentIndex] is
 * null for a root chunk and otherwise references the root container record
 * whose payload contains this chunk. [offset] is the absolute file offset of
 * the chunk payload, excluding its 12-byte DSDIFF chunk header. [isKnown]
 * identifies chunk IDs interpreted by TagLib 2.3.2's DSDIFF reader; it does not
 * imply that TagLib understands or preserves every field in the payload.
 * [isContainer] is true for PROP, DIIN, and DST root chunks whose immediate
 * child chunks are included in the snapshot.
 */
@ConsistentCopyVisibility
public data class DsdiffChunkInfo internal constructor(
    val index: Int,
    val parentIndex: Int?,
    val id: String,
    val dataSize: Long,
    val offset: Long,
    val paddingSize: Int,
    val isKnown: Boolean,
    val isContainer: Boolean
)
