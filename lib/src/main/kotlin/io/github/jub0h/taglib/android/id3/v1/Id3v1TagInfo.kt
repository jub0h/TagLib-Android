package io.github.jub0h.taglib.android.id3.v1

import io.github.jub0h.taglib.android.TagLibException

/** The ID3v1 layout detected by TagLib while parsing the tag. */
public enum class Id3v1Version {
    /** The comment occupies the complete 30-byte field and has no track number. */
    ID3V1_0,

    /** The final two comment bytes encode the separator and track number. */
    ID3V1_1
}

/** The text encoding assumed by TagLib's default ID3v1 string handler. */
public enum class Id3v1TextEncoding {
    ISO_8859_1
}

/**
 * Immutable format-specific details for the current ID3v1 tag.
 *
 * The version follows TagLib 2.3.2's detection rule. TagLib recognizes ID3v1.1
 * only when the comment's penultimate byte is zero and its final byte is
 * non-zero. ID3v1 writes are rendered using the ID3v1.1 field layout, so the
 * writable comment limit is always 28 bytes even when the source was ID3v1.0.
 *
 * @property version Detected ID3v1 layout.
 * @property genreNumber Raw unsigned genre byte, including values unknown to
 * the canonical genre table.
 * @property trackNumber Parsed track number, or zero when absent.
 */
@ConsistentCopyVisibility
public data class Id3v1TagInfo internal constructor(
    val version: Id3v1Version,
    val genreNumber: Int,
    val trackNumber: Int
) {
    /** Encoding used by TagLib's default ID3v1 string handler. */
    public val textEncoding: Id3v1TextEncoding = Id3v1TextEncoding.ISO_8859_1

    /** Canonical genre name, or null when the raw byte is not in TagLib's table. */
    @get:Throws(TagLibException::class)
    public val genreName: String?
        get() = Id3v1Genres.nameOf(genreNumber)

    /** Source comment field size implied by the detected version. */
    public val sourceCommentMaxBytes: Int
        get() = if (version == Id3v1Version.ID3V1_1) 28 else 30

    /** Comment size accepted for writes; TagLib always renders 28 bytes. */
    public val writableCommentMaxBytes: Int = 28

    public companion object {
        public const val TITLE_MAX_BYTES: Int = 30
        public const val ARTIST_MAX_BYTES: Int = 30
        public const val ALBUM_MAX_BYTES: Int = 30
        public const val YEAR_MAX_BYTES: Int = 4
        public const val TRACK_NUMBER_MIN: Int = 1
        public const val TRACK_NUMBER_MAX: Int = 255
        public const val GENRE_NUMBER_MIN: Int = 0
        public const val GENRE_NUMBER_MAX: Int = 255
    }
}
