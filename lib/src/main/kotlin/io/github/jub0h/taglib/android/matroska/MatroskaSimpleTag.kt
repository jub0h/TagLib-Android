package io.github.jub0h.taglib.android.matroska

/**
 * Detached snapshot or input for one direct-child Matroska SimpleTag.
 *
 * TagLib 2.3.2 exposes a flat list of direct SimpleTag children and does not
 * expose nested SimpleTag hierarchies. [value] and [binaryValue] are mutually
 * exclusive. UID values preserve the raw 64-bit EBML bit pattern; values whose
 * high bit is set therefore appear as negative Kotlin Long values.
 */
public class MatroskaSimpleTag(
    public val name: String,
    public val value: String? = null,
    binaryValue: ByteArray? = null,
    public val targetTypeValue: Int = TARGET_NONE,
    public val language: String = "",
    public val defaultLanguage: Boolean = true,
    public val trackUid: Long = 0L,
    public val editionUid: Long = 0L,
    public val chapterUid: Long = 0L,
    public val attachmentUid: Long = 0L
) {
    private val binaryValueData: ByteArray? = binaryValue?.copyOf()

    /** Returns a defensive copy of the binary value, or null for text tags. */
    public val binaryValue: ByteArray?
        get() = binaryValueData?.copyOf()

    internal fun copyBinaryValue(): ByteArray? = binaryValueData?.copyOf()

    init {
        require((value == null) != (binaryValue == null)) {
            "Exactly one of value or binaryValue must be provided."
        }
    }

    public companion object {
        public const val TARGET_NONE: Int = 0
        public const val TARGET_SHOT: Int = 10
        public const val TARGET_SUBTRACK: Int = 20
        public const val TARGET_TRACK: Int = 30
        public const val TARGET_PART: Int = 40
        public const val TARGET_ALBUM: Int = 50
        public const val TARGET_EDITION: Int = 60
        public const val TARGET_COLLECTION: Int = 70
    }
}
