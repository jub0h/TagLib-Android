package io.github.jub0h.taglib.android.internal;

/** Flat JNI transport. Field order: container (3), compression (6), scan (3), attachments (3). */
final class NativeResourceBudgets {
    final int maxContainerDepth;
    final int maxContainerItemsPerLevel;
    final int maxTotalContainerItems;
    final long maxCompressedInputBytesPerFrame;
    final long maxExpandedBytesPerFrame;
    final int maxCompressionRatio;
    final long maxTotalCompressedInputBytes;
    final long maxTotalExpandedBytes;
    final int maxDecompressionOperations;
    final long maxScanBytes;
    final long maxScanReadOperations;
    final long maxScanSeekOperations;
    final long maxAttachmentBytes;
    final int maxAttachmentCount;
    final long maxTotalAttachmentBytes;

    NativeResourceBudgets(
            int maxContainerDepth, int maxContainerItemsPerLevel, int maxTotalContainerItems,
            long maxCompressedInputBytesPerFrame, long maxExpandedBytesPerFrame,
            int maxCompressionRatio, long maxTotalCompressedInputBytes,
            long maxTotalExpandedBytes, int maxDecompressionOperations,
            long maxScanBytes, long maxScanReadOperations, long maxScanSeekOperations,
            long maxAttachmentBytes, int maxAttachmentCount, long maxTotalAttachmentBytes
    ) {
        this.maxContainerDepth = maxContainerDepth;
        this.maxContainerItemsPerLevel = maxContainerItemsPerLevel;
        this.maxTotalContainerItems = maxTotalContainerItems;
        this.maxCompressedInputBytesPerFrame = maxCompressedInputBytesPerFrame;
        this.maxExpandedBytesPerFrame = maxExpandedBytesPerFrame;
        this.maxCompressionRatio = maxCompressionRatio;
        this.maxTotalCompressedInputBytes = maxTotalCompressedInputBytes;
        this.maxTotalExpandedBytes = maxTotalExpandedBytes;
        this.maxDecompressionOperations = maxDecompressionOperations;
        this.maxScanBytes = maxScanBytes;
        this.maxScanReadOperations = maxScanReadOperations;
        this.maxScanSeekOperations = maxScanSeekOperations;
        this.maxAttachmentBytes = maxAttachmentBytes;
        this.maxAttachmentCount = maxAttachmentCount;
        this.maxTotalAttachmentBytes = maxTotalAttachmentBytes;
    }
}
