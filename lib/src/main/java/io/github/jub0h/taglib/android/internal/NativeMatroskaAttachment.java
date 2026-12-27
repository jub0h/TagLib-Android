package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable metadata-only JNI transport for one Matroska attachment. */
final class NativeMatroskaAttachment {
    final int index;
    final String fileName;
    final String mediaType;
    final String description;
    final long uid;
    final long sizeBytes;

    NativeMatroskaAttachment(
            int index, String fileName, String mediaType, String description,
            long uid, long sizeBytes
    ) {
        this.index = index;
        this.fileName = Objects.requireNonNull(fileName, "fileName");
        this.mediaType = Objects.requireNonNull(mediaType, "mediaType");
        this.description = description;
        this.uid = uid;
        this.sizeBytes = sizeBytes;
    }
}
