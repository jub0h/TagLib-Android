package io.github.jub0h.taglib.android.internal;

/** Immutable JNI snapshot of measured session resource counters. */
final class NativeIoMetrics {
    final long bytesRead;
    final long readCalls;
    final long seekCalls;
    final long containerElements;
    final long maxContainerDepthReached;
    final long decompressionOperations;
    final long compressedInputBytes;
    final long expandedOutputBytes;
    final long artworkCount;
    final long artworkBytesTransferred;

    NativeIoMetrics(long bytesRead, long readCalls, long seekCalls,
            long containerElements, long maxContainerDepthReached,
            long decompressionOperations, long compressedInputBytes,
            long expandedOutputBytes, long artworkCount, long artworkBytesTransferred) {
        this.bytesRead = bytesRead;
        this.readCalls = readCalls;
        this.seekCalls = seekCalls;
        this.containerElements = containerElements;
        this.maxContainerDepthReached = maxContainerDepthReached;
        this.decompressionOperations = decompressionOperations;
        this.compressedInputBytes = compressedInputBytes;
        this.expandedOutputBytes = expandedOutputBytes;
        this.artworkCount = artworkCount;
        this.artworkBytesTransferred = artworkBytesTransferred;
    }
}
