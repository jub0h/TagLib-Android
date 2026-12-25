package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for Monkey's Audio source tag-presence information. */
final class NativeApeFileInfo {
    final boolean hasApeTag;
    final boolean hasID3v1Tag;

    NativeApeFileInfo(boolean hasApeTag, boolean hasID3v1Tag) {
        this.hasApeTag = hasApeTag;
        this.hasID3v1Tag = hasID3v1Tag;
    }
}
