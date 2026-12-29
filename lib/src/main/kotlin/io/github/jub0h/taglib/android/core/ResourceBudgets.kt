package io.github.jub0h.taglib.android.core

/** Immutable limits for nested and repeated container elements. */
public data class ContainerLimits @JvmOverloads constructor(
    val maxContainerDepth: Int = 32,
    val maxContainerItemsPerLevel: Int = 4096,
    val maxTotalContainerItems: Int = 16384
) {
    init {
        require(maxContainerDepth in 1..MAX_DEPTH) {
            "maxContainerDepth must be within the supported absolute range."
        }
        require(maxContainerItemsPerLevel in 1..MAX_ITEMS_PER_LEVEL) {
            "maxContainerItemsPerLevel must be within the supported absolute range."
        }
        require(maxTotalContainerItems in 1..MAX_TOTAL_ITEMS) {
            "maxTotalContainerItems must be within the supported absolute range."
        }
    }

    public companion object {
        private const val MAX_DEPTH = 256
        private const val MAX_ITEMS_PER_LEVEL = 65_536
        private const val MAX_TOTAL_ITEMS = 1_000_000
    }
}

/** Immutable limits for compressed metadata expansion. */
public data class CompressionLimits @JvmOverloads constructor(
    val maxCompressedInputBytesPerFrame: Long = 64L * 1024L * 1024L,
    val maxExpandedBytesPerFrame: Long = 64L * 1024L * 1024L,
    val maxCompressionRatio: Int = 64,
    val maxTotalCompressedInputBytes: Long = 64L * 1024L * 1024L,
    val maxTotalExpandedBytes: Long = 64L * 1024L * 1024L,
    val maxDecompressionOperations: Int = 50_000
) {
    init {
        require(maxCompressedInputBytesPerFrame in 1L..MAX_FRAME_BYTES) {
            "maxCompressedInputBytesPerFrame must be within the supported absolute range."
        }
        require(maxExpandedBytesPerFrame in 1L..MAX_FRAME_BYTES) {
            "maxExpandedBytesPerFrame must be within the supported absolute range."
        }
        require(maxCompressionRatio in 1..MAX_RATIO) {
            "maxCompressionRatio must be within the supported absolute range."
        }
        require(maxTotalCompressedInputBytes in 1L..MAX_TOTAL_BYTES) {
            "maxTotalCompressedInputBytes must be within the supported absolute range."
        }
        require(maxTotalExpandedBytes in 1L..MAX_TOTAL_BYTES) {
            "maxTotalExpandedBytes must be within the supported absolute range."
        }
        require(maxDecompressionOperations in 1..MAX_OPERATIONS) {
            "maxDecompressionOperations must be within the supported absolute range."
        }
    }

    public companion object {
        private const val MAX_FRAME_BYTES = 256L * 1024L * 1024L
        private const val MAX_RATIO = 1024
        private const val MAX_TOTAL_BYTES = 1024L * 1024L * 1024L
        private const val MAX_OPERATIONS = 1_000_000
    }
}

/** Cumulative source traversal ceilings for the whole session lifetime. */
public data class ScanLimits @JvmOverloads constructor(
    val maxScanBytes: Long = 1024L * 1024L * 1024L,
    val maxScanReadOperations: Long = 1_000_000L,
    val maxScanSeekOperations: Long = 1_000_000L
) {
    init {
        require(maxScanBytes in 1L..MAX_SCAN_BYTES) {
            "maxScanBytes must be within the supported absolute range."
        }
        require(maxScanReadOperations in 1L..MAX_OPERATIONS) {
            "maxScanReadOperations must be within the supported absolute range."
        }
        require(maxScanSeekOperations in 1L..MAX_OPERATIONS) {
            "maxScanSeekOperations must be within the supported absolute range."
        }
    }

    public companion object {
        private const val MAX_SCAN_BYTES = 8L * 1024L * 1024L * 1024L
        private const val MAX_OPERATIONS = 16_000_000L
    }
}
