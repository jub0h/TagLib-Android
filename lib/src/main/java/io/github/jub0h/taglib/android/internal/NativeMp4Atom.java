package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for one MP4 atom snapshot entry. */
final class NativeMp4Atom {
    final long snapshotGeneration;
    final int snapshotIndex;
    final int[] path;
    final String type;
    final long offsetBytes;
    final long sizeBytes;
    final int headerSizeBytes;
    final long payloadSizeBytes;
    final int depth;
    final boolean container;
    final boolean extendedSize;
    final String userTypeHex;

    NativeMp4Atom(
            long snapshotGeneration,
            int snapshotIndex,
            int[] path,
            String type,
            long offsetBytes,
            long sizeBytes,
            int headerSizeBytes,
            long payloadSizeBytes,
            int depth,
            boolean container,
            boolean extendedSize,
            String userTypeHex
    ) {
        this.snapshotGeneration = snapshotGeneration;
        this.snapshotIndex = snapshotIndex;
        this.path = Objects.requireNonNull(path, "path").clone();
        this.type = Objects.requireNonNull(type, "type");
        this.offsetBytes = offsetBytes;
        this.sizeBytes = sizeBytes;
        this.headerSizeBytes = headerSizeBytes;
        this.payloadSizeBytes = payloadSizeBytes;
        this.depth = depth;
        this.container = container;
        this.extendedSize = extendedSize;
        this.userTypeHex = userTypeHex;
        if (this.path.length == 0) {
            throw new IllegalArgumentException("An MP4 atom path must not be empty.");
        }
    }
}
