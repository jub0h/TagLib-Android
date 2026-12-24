package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for the Ogg container snapshot. */
final class NativeOggContainerInfo {
    final NativeOggPageInfo[] pages;
    final NativeOggLogicalStreamInfo[] logicalStreams;

    NativeOggContainerInfo(NativeOggPageInfo[] pages,
            NativeOggLogicalStreamInfo[] logicalStreams) {
        this.pages = pages.clone();
        this.logicalStreams = logicalStreams.clone();
    }
}
