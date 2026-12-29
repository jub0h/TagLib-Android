package io.github.jub0h.taglib.android.riff

/**
 * Detached metadata for one RIFF chunk reported by TagLib's WAV parser.
 *
 * [offset] is the absolute file offset of the chunk payload, not its eight-byte
 * RIFF header. [dataSize] is TagLib's effective payload size; TagLib may clamp
 * malformed declared sizes to the bytes available in the source. [isKnown]
 * means that TagLib's WAV parser, WAV properties reader, or generic RF64/BW64
 * handling recognizes the four-byte identifier; it does not mean every
 * possible subtype or payload is interpreted.
 */
@ConsistentCopyVisibility
public data class RiffChunkInfo internal constructor(
    val index: Int,
    val id: String,
    val dataSize: Long,
    val offset: Long,
    val paddingSize: Int,
    val isKnown: Boolean
)
