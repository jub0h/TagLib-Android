package io.github.jub0h.taglib.android.internal

/**
 * Detached I/O counters used by native regression tests and diagnostics.
 */
internal data class IoMetricsSnapshot(
    val bytesRead: Long,
    val readCalls: Long,
    val seekCalls: Long
)
