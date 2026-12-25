package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for APE source and footer information. */
final class NativeApeTagInfo {
    final boolean presentInSource;
    final int footerVersion;
    final int headerPresent;
    final int footerPresent;
    final int declaredItemCount;
    final int parsedItemCount;
    final long tagSizeBytes;
    final long completeTagSizeBytes;

    NativeApeTagInfo(
            boolean presentInSource,
            int footerVersion,
            int headerPresent,
            int footerPresent,
            int declaredItemCount,
            int parsedItemCount,
            long tagSizeBytes,
            long completeTagSizeBytes
    ) {
        this.presentInSource = presentInSource;
        this.footerVersion = footerVersion;
        this.headerPresent = headerPresent;
        this.footerPresent = footerPresent;
        this.declaredItemCount = declaredItemCount;
        this.parsedItemCount = parsedItemCount;
        this.tagSizeBytes = tagSizeBytes;
        this.completeTagSizeBytes = completeTagSizeBytes;
    }
}
