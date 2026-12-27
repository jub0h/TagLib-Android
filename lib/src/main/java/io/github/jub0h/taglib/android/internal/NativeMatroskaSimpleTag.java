package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for a flat Matroska SimpleTag record. */
final class NativeMatroskaSimpleTag {
    final String name;
    final String value;
    final byte[] binaryValue;
    final int targetTypeValue;
    final String language;
    final boolean defaultLanguage;
    final long trackUid;
    final long editionUid;
    final long chapterUid;
    final long attachmentUid;

    NativeMatroskaSimpleTag(
            String name,
            String value,
            byte[] binaryValue,
            int targetTypeValue,
            String language,
            boolean defaultLanguage,
            long trackUid,
            long editionUid,
            long chapterUid,
            long attachmentUid
    ) {
        this.name = Objects.requireNonNull(name, "name");
        this.value = value;
        this.binaryValue = binaryValue == null ? null : binaryValue.clone();
        this.targetTypeValue = targetTypeValue;
        this.language = Objects.requireNonNull(language, "language");
        this.defaultLanguage = defaultLanguage;
        this.trackUid = trackUid;
        this.editionUid = editionUid;
        this.chapterUid = chapterUid;
        this.attachmentUid = attachmentUid;
        if ((value == null) == (binaryValue == null)) {
            throw new IllegalArgumentException("Exactly one SimpleTag value representation is required.");
        }
    }
}
