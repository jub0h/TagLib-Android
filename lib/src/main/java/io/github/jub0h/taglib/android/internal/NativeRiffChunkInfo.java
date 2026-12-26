package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for one RIFF chunk. */
final class NativeRiffChunkInfo {
    final int index;
    final String id;
    final long dataSize;
    final long offset;
    final int paddingSize;
    final boolean known;

    NativeRiffChunkInfo(
            int index,
            String id,
            long dataSize,
            long offset,
            int paddingSize,
            boolean known
    ) {
        this.index = index;
        this.id = Objects.requireNonNull(id, "id");
        this.dataSize = dataSize;
        this.offset = offset;
        this.paddingSize = paddingSize;
        this.known = known;
    }
}
