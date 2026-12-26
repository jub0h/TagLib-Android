package io.github.jub0h.taglib.android.internal;

/** Immutable JNI transport for WAV broadcast-metadata presence. */
final class NativeWavBroadcastInfo {
    final boolean hasBextData;
    final boolean hasIXMLData;

    NativeWavBroadcastInfo(boolean hasBextData, boolean hasIXMLData) {
        this.hasBextData = hasBextData;
        this.hasIXMLData = hasIXMLData;
    }
}
