package io.github.jub0h.taglib.android.id3.v2

/** ID3v2 version requested when serializing a supported tag family. */
public enum class Id3v2WriteVersion {
    /** Serialize using the ID3v2.3 frame and tag layout. */
    V2_3,

    /** Serialize using the ID3v2.4 frame and tag layout. */
    V2_4
}
