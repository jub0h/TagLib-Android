package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for a detached DSDIFF chunk list. */
final class NativeDsdiffChunkSnapshot {
    final NativeDsdiffChunkInfo[] chunks;
    final int totalChunkCount;

    NativeDsdiffChunkSnapshot(NativeDsdiffChunkInfo[] chunks, int totalChunkCount) {
        this.chunks = Objects.requireNonNull(chunks, "chunks").clone();
        this.totalChunkCount = totalChunkCount;
    }
}
