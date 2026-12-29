package io.github.jub0h.taglib.android.diagnostics

/**
 * Detached, cumulative counters observed by one open [io.github.jub0h.taglib.android.TagSession].
 *
 * Values are snapshots taken when `TagSession.ioMetrics` is read. They do not represent
 * TagLib's total heap use, Android process I/O, provider-side work, or activity
 * performed outside the instrumented native stream and budget helpers. Counters
 * are non-negative and may saturate at [Long.MAX_VALUE].
 *
 * A zero value means that the corresponding instrumentation recorded no work
 * at the time of the snapshot; it does not imply that the format has no such
 * structure or that all upstream internal allocations were measured.
 *
 * @property bytesRead Bytes returned by the checked session stream.
 * @property readCalls Non-empty readBlock requests observed before size/traversal budget checks; rejected requests may be included.
 * @property seekCalls Seek requests observed by the checked stream, including requests rejected by its seek budget.
 * @property containerElements Elements charged to the session container budget.
 * @property maxContainerDepthReached Maximum container nesting depth observed by the container budget.
 * @property decompressionOperations Decompression operations charged to the session compression budget.
 * @property compressedInputBytes Compressed input bytes charged to that budget.
 * @property expandedOutputBytes Expanded output bytes charged to that budget.
 * @property artworkCount Artwork payload transfers recorded by the session.
 * @property artworkBytesTransferred Sum of artwork payload bytes transferred by the session.
 */
@ConsistentCopyVisibility
public data class TagSessionMetrics internal constructor(
    val bytesRead: Long,
    val readCalls: Long,
    val seekCalls: Long,
    val containerElements: Long,
    val maxContainerDepthReached: Long,
    val decompressionOperations: Long,
    val compressedInputBytes: Long,
    val expandedOutputBytes: Long,
    val artworkCount: Long,
    val artworkBytesTransferred: Long
) {
    init {
        require(bytesRead >= 0L) { "bytesRead must not be negative." }
        require(readCalls >= 0L) { "readCalls must not be negative." }
        require(seekCalls >= 0L) { "seekCalls must not be negative." }
        require(containerElements >= 0L) { "containerElements must not be negative." }
        require(maxContainerDepthReached >= 0L) {
            "maxContainerDepthReached must not be negative."
        }
        require(decompressionOperations >= 0L) {
            "decompressionOperations must not be negative."
        }
        require(compressedInputBytes >= 0L) {
            "compressedInputBytes must not be negative."
        }
        require(expandedOutputBytes >= 0L) {
            "expandedOutputBytes must not be negative."
        }
        require(artworkCount >= 0L) { "artworkCount must not be negative." }
        require(artworkBytesTransferred >= 0L) {
            "artworkBytesTransferred must not be negative."
        }
    }
}
