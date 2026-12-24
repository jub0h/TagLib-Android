package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for one Ogg logical stream. */
final class NativeOggLogicalStreamInfo {
    final long serialNumber;
    final int pageCount;
    final long firstPageSequenceNumber;
    final long lastPageSequenceNumber;
    final long firstGranulePosition;
    final long lastGranulePosition;
    final boolean hasBeginningOfStream;
    final boolean hasEndOfStream;

    NativeOggLogicalStreamInfo(long serialNumber, int pageCount,
            long firstPageSequenceNumber, long lastPageSequenceNumber,
            long firstGranulePosition, long lastGranulePosition,
            boolean hasBeginningOfStream, boolean hasEndOfStream) {
        this.serialNumber = serialNumber;
        this.pageCount = pageCount;
        this.firstPageSequenceNumber = firstPageSequenceNumber;
        this.lastPageSequenceNumber = lastPageSequenceNumber;
        this.firstGranulePosition = firstGranulePosition;
        this.lastGranulePosition = lastGranulePosition;
        this.hasBeginningOfStream = hasBeginningOfStream;
        this.hasEndOfStream = hasEndOfStream;
    }
}
