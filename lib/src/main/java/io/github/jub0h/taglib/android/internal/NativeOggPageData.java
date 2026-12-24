package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for the original bytes of one Ogg page. */
final class NativeOggPageData {
    final NativeOggPageInfo info;
    final byte[] data;

    NativeOggPageData(NativeOggPageInfo info, byte[] data) {
        this.info = info;
        this.data = data.clone();
    }
}
