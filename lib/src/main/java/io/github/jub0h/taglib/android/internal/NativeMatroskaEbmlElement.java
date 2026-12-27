package io.github.jub0h.taglib.android.internal;

/** Detached structural descriptor for an EBML element; it never contains payload bytes. */
public final class NativeMatroskaEbmlElement {
    public final int elementId;
    public final long offset;
    public final long headerSize;
    public final long dataSize;
    public final long totalSize;
    public final int depth;
    public final int parentElementId;
    public final int payloadKind;
    public final int idLengthBytes;
    public final int sizeLengthBytes;
    public final boolean valueDecoded;
    public final boolean payloadBytesExposed;
    public final boolean hasUnknownSize;
    public final boolean binaryPayloadReadable;
    public final long unsignedValue;
    public final boolean hasUnsignedValue;
    public final double floatingValue;
    public final boolean hasFloatingValue;
    public final String stringValue;
    public final boolean hasStringValue;

    public NativeMatroskaEbmlElement(int elementId, long offset, long headerSize,
            long dataSize, long totalSize, int depth, int parentElementId,
            int payloadKind, int idLengthBytes, int sizeLengthBytes,
            boolean valueDecoded, boolean payloadBytesExposed, boolean hasUnknownSize,
            boolean binaryPayloadReadable, long unsignedValue, boolean hasUnsignedValue,
            double floatingValue, boolean hasFloatingValue, String stringValue,
            boolean hasStringValue) {
        this.elementId = elementId;
        this.offset = offset;
        this.headerSize = headerSize;
        this.dataSize = dataSize;
        this.totalSize = totalSize;
        this.depth = depth;
        this.parentElementId = parentElementId;
        this.payloadKind = payloadKind;
        this.idLengthBytes = idLengthBytes;
        this.sizeLengthBytes = sizeLengthBytes;
        this.valueDecoded = valueDecoded;
        this.payloadBytesExposed = payloadBytesExposed;
        this.hasUnknownSize = hasUnknownSize;
        this.binaryPayloadReadable = binaryPayloadReadable;
        this.unsignedValue = unsignedValue;
        this.hasUnsignedValue = hasUnsignedValue;
        this.floatingValue = floatingValue;
        this.hasFloatingValue = hasFloatingValue;
        this.stringValue = stringValue;
        this.hasStringValue = hasStringValue;
    }
}
