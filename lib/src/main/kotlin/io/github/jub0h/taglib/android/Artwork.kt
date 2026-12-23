package io.github.jub0h.taglib.android

/**
 * Standardized picture categories exposed by supported TagLib format handlers.
 *
 * [UNKNOWN] is used when TagLib reports a category not represented here. The
 * original TagLib category remains available through [ArtworkInfo.nativeType].
 */
enum class PictureType {
    OTHER,
    FILE_ICON,
    OTHER_FILE_ICON,
    FRONT_COVER,
    BACK_COVER,
    LEAFLET,
    MEDIA,
    LEAD_ARTIST,
    ARTIST,
    CONDUCTOR,
    BAND,
    COMPOSER,
    LYRICIST,
    RECORDING_LOCATION,
    DURING_RECORDING,
    DURING_PERFORMANCE,
    VIDEO_CAPTURE,
    BRIGHT_COLORED_FISH,
    ILLUSTRATION,
    BAND_LOGO,
    PUBLISHER_LOGO,
    UNKNOWN;

    companion object {
        internal fun fromNative(value: String?): PictureType {
            val normalized = value.orEmpty().filter(Char::isLetterOrDigit).uppercase()
            return when (normalized) {
                "OTHER" -> OTHER
                "FILEICON" -> FILE_ICON
                "OTHERFILEICON" -> OTHER_FILE_ICON
                "FRONTCOVER" -> FRONT_COVER
                "BACKCOVER" -> BACK_COVER
                "LEAFLETPAGE" -> LEAFLET
                "MEDIA" -> MEDIA
                "LEADARTIST" -> LEAD_ARTIST
                "ARTIST" -> ARTIST
                "CONDUCTOR" -> CONDUCTOR
                "BAND" -> BAND
                "COMPOSER" -> COMPOSER
                "LYRICIST" -> LYRICIST
                "RECORDINGLOCATION" -> RECORDING_LOCATION
                "DURINGRECORDING" -> DURING_RECORDING
                "DURINGPERFORMANCE" -> DURING_PERFORMANCE
                "MOVIESCREENSCAPTURE", "VIDEOCAPTURE" -> VIDEO_CAPTURE
                "ABRIGHTCOLOREDFISH", "BRIGHTCOLOREDFISH", "COLOUREDFISH" -> BRIGHT_COLORED_FISH
                "ILLUSTRATION" -> ILLUSTRATION
                "BANDLOGO" -> BAND_LOGO
                "PUBLISHERLOGO" -> PUBLISHER_LOGO
                else -> UNKNOWN
            }
        }
    }
}

/**
 * Metadata for one embedded picture. The image bytes are not included.
 *
 * A MIME type or dimensions may be absent or may reflect untrusted file
 * metadata; consumers must not treat them as proof that the bytes are valid.
 */
data class ArtworkInfo(
    val index: Int,
    val sizeBytes: Long,
    val mimeType: String?,
    val description: String?,
    val type: PictureType,
    val nativeType: String?,
    val width: Int?,
    val height: Int?,
    val colorDepth: Int?,
    val numberOfColors: Int?
)

/**
 * Detached image bytes and metadata returned by [TagSession.getArtwork].
 *
 * The byte array is defensively copied on construction and on every access so
 * callers cannot mutate the stored snapshot through an aliased array.
 */
class EmbeddedPicture internal constructor(
    val info: ArtworkInfo,
    data: ByteArray
) {
    private val content = data.copyOf()

    /** Returns a defensive copy of the original embedded image bytes. */
    val data: ByteArray
        get() = content.copyOf()

    /** Returns the number of original image bytes. */
    val sizeBytes: Long
        get() = content.size.toLong()
}
