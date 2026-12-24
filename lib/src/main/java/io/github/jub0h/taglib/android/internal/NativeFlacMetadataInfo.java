package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for FLAC metadata-presence flags. */
final class NativeFlacMetadataInfo {
    final boolean hasID3v1Tag;
    final boolean hasID3v2Tag;
    final boolean hasXiphComment;
    final boolean hasIXMLData;
    final boolean hasBEXTData;

    NativeFlacMetadataInfo(
            boolean hasID3v1Tag,
            boolean hasID3v2Tag,
            boolean hasXiphComment,
            boolean hasIXMLData,
            boolean hasBEXTData
    ) {
        this.hasID3v1Tag = hasID3v1Tag;
        this.hasID3v2Tag = hasID3v2Tag;
        this.hasXiphComment = hasXiphComment;
        this.hasIXMLData = hasIXMLData;
        this.hasBEXTData = hasBEXTData;
    }
}
