package io.github.jub0h.taglib.android.artwork

/**
 * Immutable input for adding or replacing an embedded picture.
 *
 * The image bytes are retained as an owned copy and copied again whenever
 * [data] is accessed. This model validates metadata shape and absolute input
 * ceilings; session-specific limits are checked before JNI transport. It does
 * not decode the image or verify that its bytes match [mimeType].
 *
 * Empty image data is rejected. MIME and description limits may be lower for
 * an opened session and are checked again before mutation.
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
public class ArtworkInput @JvmOverloads constructor(
    data: ByteArray,
    public val mimeType: String,
    public val description: String? = null,
    public val type: PictureType = PictureType.OTHER,
    public val nativeType: String? = null,
    public val width: Int? = null,
    public val height: Int? = null,
    public val colorDepth: Int? = null,
    public val numberOfColors: Int? = null
) {
    private val content: ByteArray

    /** Returns a defensive copy of the supplied image bytes. */
    public val data: ByteArray
        get() = content.copyOf()

    internal fun copyDataForComplexProperty(): ByteArray = content.copyOf()

    /** Returns the number of supplied image bytes. */
    public val sizeBytes: Long
        get() = content.size.toLong()

    init {
        require(mimeType.length <= MAX_MIME_BYTES) {
            "mimeType exceeds the supported absolute byte limit."
        }
        require(IMAGE_MIME_TYPE.matches(mimeType)) {
            "mimeType must be a valid image media type (image/*)."
        }
        require(mimeType.toByteArray(Charsets.UTF_8).size <= MAX_MIME_BYTES) {
            "mimeType exceeds the supported absolute byte limit."
        }
        require(description == null || description.length <= MAX_DESCRIPTION_BYTES) {
            "description exceeds the supported absolute byte limit."
        }
        require(description == null || isValidText(description)) {
            "description must contain valid Unicode and must not contain NUL."
        }
        require(description == null || description.toByteArray(Charsets.UTF_8).size <= MAX_DESCRIPTION_BYTES) {
            "description exceeds the supported absolute byte limit."
        }
        require(nativeType == null || nativeType.length <= MAX_NATIVE_TYPE_CHARS) {
            "nativeType exceeds the supported absolute text limit."
        }
        require(nativeType == null || nativeType.isNotBlank()) {
            "nativeType must not be blank when provided."
        }
        require(nativeType == null || isValidText(nativeType)) {
            "nativeType must contain valid Unicode and must not contain NUL."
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
        require(data.isNotEmpty()) { "Artwork data must not be empty." }
        content = copyData(data)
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
        private const val MAX_MIME_BYTES = 1024
        private const val MAX_DESCRIPTION_BYTES = 1024 * 1024
        private const val MAX_NATIVE_TYPE_CHARS = 16 * 1024 * 1024
        private val IMAGE_MIME_TYPE = Regex(
            "^image/[A-Za-z0-9!#$%&'*+.^_`|~-]+$",
            RegexOption.IGNORE_CASE
        )

        private fun isValidText(value: String): Boolean {
            if ('\u0000' in value) return false
            var index = 0
            while (index < value.length) {
                when {
                    value[index].isHighSurrogate() -> {
                        if (index + 1 >= value.length || !value[index + 1].isLowSurrogate()) {
                            return false
                        }
                        index += 2
                    }
                    value[index].isLowSurrogate() -> return false
                    else -> index++
                }
            }
            return true
        }

        private fun copyData(data: ByteArray): ByteArray {
            require(data.size.toLong() <= MAX_ARTWORK_BYTES) {
                "Artwork data exceeds the supported absolute size limit."
            }
            return data.copyOf()
        }
    }
}
