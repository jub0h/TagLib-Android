package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for one ID3v2 frame snapshot. */
final class NativeId3v2Frame {
    final int index;
    final String frameId;
    final int dataSizeBytes;
    final int headerSizeBytes;
    final boolean readOnly;
    final boolean tagAlterPreservation;
    final boolean fileAlterPreservation;
    final boolean groupingIdentity;
    final boolean compression;
    final boolean encryption;
    final boolean unsynchronisation;
    final boolean dataLengthIndicator;
    final byte[] frameData;

    NativeId3v2Frame(int index, String frameId, int dataSizeBytes, int headerSizeBytes,
            boolean readOnly, boolean tagAlterPreservation, boolean fileAlterPreservation,
            boolean groupingIdentity, boolean compression, boolean encryption,
            boolean unsynchronisation, boolean dataLengthIndicator, byte[] frameData) {
        this.index = index;
        this.frameId = Objects.requireNonNull(frameId, "frameId");
        this.dataSizeBytes = dataSizeBytes;
        this.headerSizeBytes = headerSizeBytes;
        this.readOnly = readOnly;
        this.tagAlterPreservation = tagAlterPreservation;
        this.fileAlterPreservation = fileAlterPreservation;
        this.groupingIdentity = groupingIdentity;
        this.compression = compression;
        this.encryption = encryption;
        this.unsynchronisation = unsynchronisation;
        this.dataLengthIndicator = dataLengthIndicator;
        this.frameData = Objects.requireNonNull(frameData, "frameData").clone();
    }
}
