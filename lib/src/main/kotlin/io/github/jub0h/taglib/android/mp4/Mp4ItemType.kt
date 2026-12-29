package io.github.jub0h.taglib.android.mp4

/** Identifies the concrete value type stored by a TagLib MP4 item. */
public enum class Mp4ItemType {
    BOOL,
    INT,
    INT_PAIR,
    BYTE,
    UINT,
    LONG_LONG,
    STRING_LIST,
    BYTE_VECTOR_LIST,
    COVER_ART_LIST,
    STEM,
    OPAQUE
}

/** Identifies the TagLib ItemFactory handler selected for an MP4 item key. */
public enum class Mp4ItemHandler {
    UNKNOWN,
    FREE_FORM,
    INT_PAIR,
    INT_PAIR_NO_TRAILING,
    BOOL,
    INT,
    TEXT_OR_INT,
    UINT,
    LONG_LONG,
    BYTE,
    GNRE,
    COVER_ART,
    STEM,
    TEXT_IMPLICIT,
    TEXT
}

/** Image encoding values used by TagLib's MP4::CoverArt. */
public enum class Mp4CoverArtFormat(public val nativeValue: Int) {
    UNKNOWN(0),
    GIF(12),
    JPEG(13),
    PNG(14),
    BMP(27);

    public companion object {
        internal fun fromNative(value: Int): Mp4CoverArtFormat =
            entries.firstOrNull { it.nativeValue == value } ?: UNKNOWN
    }
}
