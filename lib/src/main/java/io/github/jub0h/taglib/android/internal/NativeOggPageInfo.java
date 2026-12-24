package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for one physical Ogg page. */
final class NativeOggPageInfo {
    final long fileOffset;
    final int pageSizeBytes;
    final int headerSizeBytes;
    final int dataSizeBytes;
    final long streamSerialNumber;
    final long pageSequenceNumber;
    final long absoluteGranularPosition;
    final boolean firstPacketContinued;
    final boolean lastPacketCompleted;
    final boolean firstPageOfStream;
    final boolean lastPageOfStream;
    final int[] packetFragmentSizes;

    NativeOggPageInfo(long fileOffset, int pageSizeBytes, int headerSizeBytes,
            int dataSizeBytes, long streamSerialNumber, long pageSequenceNumber,
            long absoluteGranularPosition, boolean firstPacketContinued,
            boolean lastPacketCompleted, boolean firstPageOfStream,
            boolean lastPageOfStream, int[] packetFragmentSizes) {
        this.fileOffset = fileOffset;
        this.pageSizeBytes = pageSizeBytes;
        this.headerSizeBytes = headerSizeBytes;
        this.dataSizeBytes = dataSizeBytes;
        this.streamSerialNumber = streamSerialNumber;
        this.pageSequenceNumber = pageSequenceNumber;
        this.absoluteGranularPosition = absoluteGranularPosition;
        this.firstPacketContinued = firstPacketContinued;
        this.lastPacketCompleted = lastPacketCompleted;
        this.firstPageOfStream = firstPageOfStream;
        this.lastPageOfStream = lastPageOfStream;
        this.packetFragmentSizes = packetFragmentSizes.clone();
    }
}
