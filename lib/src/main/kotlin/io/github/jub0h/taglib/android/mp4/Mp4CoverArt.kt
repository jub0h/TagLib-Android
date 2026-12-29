package io.github.jub0h.taglib.android.mp4

/**
 * Detached MP4 cover-art value backed by TagLib's `MP4::CoverArt` format enum
 * and byte payload.
 *
 * The MIME type is derived from the native format identifier; TagLib does not
 * store a separate MIME string in `MP4::CoverArt`. It is null for
 * [Mp4CoverArtFormat.UNKNOWN]. Image bytes are not decoded or validated
 * against the declared format. Existing empty payloads remain readable, but
 * empty payloads are rejected when this model is used for a write.
 */
public class Mp4CoverArt(
    public val format: Mp4CoverArtFormat,
    data: ByteArray
) {
    private val storedData: ByteArray

    /** Returns a defensive copy of the original image bytes. */
    public val data: ByteArray
        get() = storedData.clone()

    /** Returns the image size without exposing its backing array. */
    public val sizeBytes: Long
        get() = storedData.size.toLong()

    /** Returns the conventional MIME type for [format], or null when unknown. */
    public val mimeType: String?
        get() = when (format) {
            Mp4CoverArtFormat.JPEG -> "image/jpeg"
            Mp4CoverArtFormat.PNG -> "image/png"
            Mp4CoverArtFormat.BMP -> "image/bmp"
            Mp4CoverArtFormat.GIF -> "image/gif"
            Mp4CoverArtFormat.UNKNOWN -> null
        }

    init {
        storedData = data.clone()
    }

    internal fun copyData(): ByteArray = storedData.clone()

    override fun equals(other: Any?): Boolean = other is Mp4CoverArt &&
        format == other.format && storedData.contentEquals(other.storedData)

    override fun hashCode(): Int = 31 * format.hashCode() + storedData.contentHashCode()

    override fun toString(): String =
        "Mp4CoverArt(format=$format, sizeBytes=${storedData.size})"
}
