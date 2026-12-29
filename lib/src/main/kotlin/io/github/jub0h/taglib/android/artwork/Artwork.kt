package io.github.jub0h.taglib.android.artwork

import io.github.jub0h.taglib.android.TagSession
import io.github.jub0h.taglib.android.core.ComplexValue

/**
 * Standardized picture categories exposed by supported TagLib format handlers.
 *
 * [UNKNOWN] is used when TagLib reports a category not represented here. The
 * original TagLib category remains available through [ArtworkInfo.nativeType].
 */
public enum class PictureType {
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

    public companion object {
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
public data class ArtworkInfo(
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
 * The stored byte array is privately owned, and every public access returns a
 * defensive copy. The internal JNI path may adopt a freshly allocated native
 * transport array without making an unnecessary second copy.
 */
public class EmbeddedPicture private constructor(
    public val info: ArtworkInfo,
    data: ByteArray,
    copyData: Boolean
) {
    internal constructor(info: ArtworkInfo, data: ByteArray) : this(info, data, true)

    private val content = if (copyData) data.copyOf() else data

    /** Returns a defensive copy of the original embedded image bytes. */
    public val data: ByteArray
        get() = content.copyOf()

    /** Returns the number of original image bytes. */
    public val sizeBytes: Long
        get() = content.size.toLong()

    internal companion object {
        public fun fromNativeData(info: ArtworkInfo, data: ByteArray): EmbeddedPicture =
            EmbeddedPicture(info, data, false)
    }
}

/** Converts the common input model to TagLib's normalized PICTURE record. */
internal fun ArtworkInput.toComplexProperty(): Map<String, ComplexValue> {
    val nativePictureType = nativeType ?: type.toNativePictureType()
    return linkedMapOf(
        "data" to ComplexValue.BytesValue.fromOwnedBytes(copyDataForComplexProperty()),
        "mimeType" to ComplexValue.StringValue(mimeType.lowercase(java.util.Locale.ROOT)),
        "description" to ComplexValue.StringValue(description.orEmpty()),
        "pictureType" to ComplexValue.StringValue(nativePictureType),
        "width" to ComplexValue.IntValue(width ?: 0),
        "height" to ComplexValue.IntValue(height ?: 0),
        "colorDepth" to ComplexValue.IntValue(colorDepth ?: 0),
        "numColors" to ComplexValue.IntValue(numberOfColors ?: 0)
    )
}

internal fun PictureType.toNativePictureType(): String = when (this) {
    PictureType.OTHER -> "Other"
    PictureType.FILE_ICON -> "File Icon"
    PictureType.OTHER_FILE_ICON -> "Other File Icon"
    PictureType.FRONT_COVER -> "Front Cover"
    PictureType.BACK_COVER -> "Back Cover"
    PictureType.LEAFLET -> "Leaflet Page"
    PictureType.MEDIA -> "Media"
    PictureType.LEAD_ARTIST -> "Lead Artist"
    PictureType.ARTIST -> "Artist"
    PictureType.CONDUCTOR -> "Conductor"
    PictureType.BAND -> "Band"
    PictureType.COMPOSER -> "Composer"
    PictureType.LYRICIST -> "Lyricist"
    PictureType.RECORDING_LOCATION -> "Recording Location"
    PictureType.DURING_RECORDING -> "During Recording"
    PictureType.DURING_PERFORMANCE -> "During Performance"
    PictureType.VIDEO_CAPTURE -> "Movie Screen Capture"
    PictureType.BRIGHT_COLORED_FISH -> "Coloured Fish"
    PictureType.ILLUSTRATION -> "Illustration"
    PictureType.BAND_LOGO -> "Band Logo"
    PictureType.PUBLISHER_LOGO -> "Publisher Logo"
    PictureType.UNKNOWN -> "Other"
}
