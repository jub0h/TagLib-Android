package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for a detached RIFF chunk list. */
final class NativeRiffChunkSnapshot {
    final NativeRiffChunkInfo[] chunks;
    final int totalChunkCount;

    NativeRiffChunkSnapshot(NativeRiffChunkInfo[] chunks, int totalChunkCount) {
        this.chunks = Objects.requireNonNull(chunks, "chunks").clone();
        this.totalChunkCount = totalChunkCount;
    }
}
