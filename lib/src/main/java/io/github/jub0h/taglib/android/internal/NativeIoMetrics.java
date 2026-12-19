package io.github.jub0h.taglib.android.internal;

/**
 * Immutable JNI snapshot of descriptor-backed stream activity.
 */
final class NativeIoMetrics {

    final long bytesRead;
    final long readCalls;
    final long seekCalls;

    NativeIoMetrics(long bytesRead, long readCalls, long seekCalls) {
        this.bytesRead = bytesRead;
        this.readCalls = readCalls;
        this.seekCalls = seekCalls;
    }
}
