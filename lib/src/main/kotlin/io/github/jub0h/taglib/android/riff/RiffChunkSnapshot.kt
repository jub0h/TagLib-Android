package io.github.jub0h.taglib.android.riff

import java.util.Collections

/** Immutable, detached view of the top-level RIFF chunks in a WAV file. */
public class RiffChunkSnapshot internal constructor(
    chunks: List<RiffChunkInfo>,
    public val totalChunkCount: Int
) {
    /** Chunks in the order reported by TagLib's RIFF parser. */
    public val chunks: List<RiffChunkInfo> = Collections.unmodifiableList(chunks.toList())

    init {
        require(totalChunkCount >= 0 && totalChunkCount == this.chunks.size) {
            "The RIFF chunk count does not match the snapshot entries."
        }
    }
}
