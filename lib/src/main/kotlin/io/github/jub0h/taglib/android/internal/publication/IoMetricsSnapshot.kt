package io.github.jub0h.taglib.android.internal.publication

/** Measured internal counters; these do not represent TagLib's total heap usage. */
internal data class IoMetricsSnapshot(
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
)
