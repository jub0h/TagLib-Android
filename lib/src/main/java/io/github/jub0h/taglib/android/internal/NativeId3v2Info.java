package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for an ID3v2 structural snapshot. */
final class NativeId3v2Info {

    final int majorVersion;
    final int revisionNumber;
    final boolean unsynchronisation;
    final boolean hasExtendedHeader;
    final int extendedHeaderSizeBytes;
    final boolean experimentalIndicator;
    final boolean footerPresent;
    final long tagSizeBytes;
    final long completeTagSizeBytes;
    final long paddingBytes;
    final String[] frameIdsInOrder;

    NativeId3v2Info(
            int majorVersion,
            int revisionNumber,
            boolean unsynchronisation,
            boolean hasExtendedHeader,
            int extendedHeaderSizeBytes,
            boolean experimentalIndicator,
            boolean footerPresent,
            long tagSizeBytes,
            long completeTagSizeBytes,
            long paddingBytes,
            String[] frameIdsInOrder
    ) {
        this.majorVersion = majorVersion;
        this.revisionNumber = revisionNumber;
        this.unsynchronisation = unsynchronisation;
        this.hasExtendedHeader = hasExtendedHeader;
        this.extendedHeaderSizeBytes = extendedHeaderSizeBytes;
        this.experimentalIndicator = experimentalIndicator;
        this.footerPresent = footerPresent;
        this.tagSizeBytes = tagSizeBytes;
        this.completeTagSizeBytes = completeTagSizeBytes;
        this.paddingBytes = paddingBytes;
        this.frameIdsInOrder = Objects.requireNonNull(
                frameIdsInOrder, "frameIdsInOrder").clone();
        for (String frameId : this.frameIdsInOrder) {
            Objects.requireNonNull(frameId, "frameIdsInOrder element");
        }
    }
}
