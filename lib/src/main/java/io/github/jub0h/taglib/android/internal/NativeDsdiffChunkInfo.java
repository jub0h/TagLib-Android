package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for one DSDIFF chunk. */
final class NativeDsdiffChunkInfo {
    final int index;
    final int parentIndex;
    final String id;
    final long dataSize;
    final long offset;
    final int paddingSize;
    final boolean known;
    final boolean container;

    NativeDsdiffChunkInfo(
            int index,
            int parentIndex,
            String id,
            long dataSize,
            long offset,
            int paddingSize,
            boolean known,
            boolean container
    ) {
        this.index = index;
        this.parentIndex = parentIndex;
        this.id = Objects.requireNonNull(id, "id");
        this.dataSize = dataSize;
        this.offset = offset;
        this.paddingSize = paddingSize;
        this.known = known;
        this.container = container;
    }
}
