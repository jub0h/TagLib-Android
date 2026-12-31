package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Immutable JNI transport for one PropertyMap-centered batch read. */
final class NativeBatchReadResult {

    final NativeTagSnapshot properties;
    final NativeAudioProperties audioProperties;
    final NativeArtworkInfo[] artworkInfo;
    final NativeFormatInfo formatInfo;

    NativeBatchReadResult(
            NativeTagSnapshot properties,
            NativeAudioProperties audioProperties,
            NativeArtworkInfo[] artworkInfo,
            NativeFormatInfo formatInfo
    ) {
        this.properties = Objects.requireNonNull(properties, "properties");
        this.audioProperties = audioProperties;
        this.artworkInfo = copyArtworkInfo(artworkInfo);
        this.formatInfo = formatInfo;
    }

    private static NativeArtworkInfo[] copyArtworkInfo(NativeArtworkInfo[] source) {
        if (source == null) return null;
        NativeArtworkInfo[] copy = source.clone();
        for (NativeArtworkInfo value : copy) {
            Objects.requireNonNull(value, "artworkInfo element");
        }
        return copy;
    }
}
