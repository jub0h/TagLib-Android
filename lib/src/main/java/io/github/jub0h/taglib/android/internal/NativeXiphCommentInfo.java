package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for XiphComment metadata information. */
final class NativeXiphCommentInfo {
    final String vendorId;
    final long fieldCount;

    NativeXiphCommentInfo(String vendorId, long fieldCount) {
        this.vendorId = Objects.requireNonNull(vendorId, "vendorId");
        if (fieldCount < 0L) {
            throw new IllegalArgumentException("fieldCount must not be negative.");
        }
        this.fieldCount = fieldCount;
    }
}
