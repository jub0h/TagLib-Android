package io.github.jub0h.taglib.android

/**
 * Immutable input for adding or replacing an embedded picture.
 *
 * The image bytes are retained as an owned copy and copied again whenever
 * [data] is accessed. This model validates metadata shape and the absolute
 * input-size ceiling; it does not decode the image or verify that its bytes
 * match [mimeType].
 *
 * Empty byte arrays are intentionally accepted at this stage. Their operation
 * semantics are defined by the artwork mutation phase rather than this model.
 *
 * @property mimeType A syntactically valid `image/<subtype>` media type.
 * @property description Optional picture description.
 * @property type Standardized picture category.
 * @property nativeType Optional original category string for [PictureType.UNKNOWN].
 * @property width Optional positive image width in pixels.
 * @property height Optional positive image height in pixels.
 * @property colorDepth Optional positive image color depth.
 * @property numberOfColors Optional positive number of colors.
 */
class ArtworkInput @JvmOverloads constructor(
    data: ByteArray,
    val mimeType: String,
    val description: String? = null,
    val type: PictureType = PictureType.OTHER,
    val nativeType: String? = null,
    val width: Int? = null,
    val height: Int? = null,
    val colorDepth: Int? = null,
    val numberOfColors: Int? = null
) {
    private val content = copyData(data)

    /** Returns a defensive copy of the supplied image bytes. */
    val data: ByteArray
        get() = content.copyOf()

    /** Returns the number of supplied image bytes. */
    val sizeBytes: Long
        get() = content.size.toLong()

    init {
        require(IMAGE_MIME_TYPE.matches(mimeType)) {
            "mimeType must be a valid image media type (image/*)."
        }
        require(nativeType == null || nativeType.isNotBlank()) {
            "nativeType must not be blank when provided."
        }
        require(nativeType == null || type == PictureType.UNKNOWN) {
            "nativeType can only be supplied when type is UNKNOWN."
        }
        require(width == null || width > 0) { "width must be positive when provided." }
        require(height == null || height > 0) { "height must be positive when provided." }
        require(colorDepth == null || colorDepth > 0) {
            "colorDepth must be positive when provided."
        }
        require(numberOfColors == null || numberOfColors > 0) {
            "numberOfColors must be positive when provided."
        }
    }

    override fun equals(other: Any?): Boolean = other is ArtworkInput &&
        content.contentEquals(other.content) &&
        mimeType == other.mimeType &&
        description == other.description &&
        type == other.type &&
        nativeType == other.nativeType &&
        width == other.width &&
        height == other.height &&
        colorDepth == other.colorDepth &&
        numberOfColors == other.numberOfColors

    override fun hashCode(): Int {
        var result = content.contentHashCode()
        result = 31 * result + mimeType.hashCode()
        result = 31 * result + (description?.hashCode() ?: 0)
        result = 31 * result + type.hashCode()
        result = 31 * result + (nativeType?.hashCode() ?: 0)
        result = 31 * result + (width ?: 0)
        result = 31 * result + (height ?: 0)
        result = 31 * result + (colorDepth ?: 0)
        result = 31 * result + (numberOfColors ?: 0)
        return result
    }

    override fun toString(): String =
        "ArtworkInput(mimeType=$mimeType, sizeBytes=${content.size}, type=$type)"

    private companion object {
        private const val MAX_ARTWORK_BYTES = 32L * 1024L * 1024L
        private val IMAGE_MIME_TYPE = Regex(
            "^image/[A-Za-z0-9!#$%&'*+.^_`|~-]+$",
            RegexOption.IGNORE_CASE
        )

        private fun copyData(data: ByteArray): ByteArray {
            require(data.size.toLong() <= MAX_ARTWORK_BYTES) {
                "Artwork data exceeds the supported absolute size limit."
            }
            return data.copyOf()
        }
    }
}
