package io.github.jub0h.taglib.android.simpleformats

import java.util.Collections

/** Immutable, detached flattened view of DSDIFF root and immediate child chunks. */
public class DsdiffChunkSnapshot internal constructor(
    chunks: List<DsdiffChunkInfo>,
    public val totalChunkCount: Int
) {
    /** Root chunks followed by each supported container's children in file order. */
    public val chunks: List<DsdiffChunkInfo> = Collections.unmodifiableList(chunks.toList())

    /** Root-level chunks in their original file order. */
    public val rootChunks: List<DsdiffChunkInfo> = Collections.unmodifiableList(
        this.chunks.filter { it.parentIndex == null }
    )

    init {
        require(totalChunkCount >= 0 && totalChunkCount == this.chunks.size) {
            "The DSDIFF chunk count does not match the snapshot entries."
        }
    }
}
