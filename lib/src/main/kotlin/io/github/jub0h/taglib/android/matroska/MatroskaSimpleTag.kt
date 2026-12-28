package io.github.jub0h.taglib.android.matroska

/**
 * Detached snapshot or input for one direct-child Matroska SimpleTag.
 *
 * TagLib 2.3.2 exposes a flat list of direct SimpleTag children and does not
 * expose nested SimpleTag hierarchies. [value] and [binaryValue] are mutually
 * exclusive. UID values preserve the raw 64-bit EBML bit pattern; values whose
 * high bit is set therefore appear as negative Kotlin Long values.
 */
class MatroskaSimpleTag(
    val name: String,
    val value: String? = null,
    binaryValue: ByteArray? = null,
    val targetTypeValue: Int = TARGET_NONE,
    val language: String = "",
    val defaultLanguage: Boolean = true,
    val trackUid: Long = 0L,
    val editionUid: Long = 0L,
    val chapterUid: Long = 0L,
    val attachmentUid: Long = 0L
) {
    private val binaryValueData: ByteArray? = binaryValue?.copyOf()

    /** Returns a defensive copy of the binary value, or null for text tags. */
    val binaryValue: ByteArray?
        get() = binaryValueData?.copyOf()

    internal fun copyBinaryValue(): ByteArray? = binaryValueData?.copyOf()

    init {
        require((value == null) != (binaryValue == null)) {
            "Exactly one of value or binaryValue must be provided."
        }
    }

    companion object {
        const val TARGET_NONE = 0
        const val TARGET_SHOT = 10
        const val TARGET_SUBTRACK = 20
        const val TARGET_TRACK = 30
        const val TARGET_PART = 40
        const val TARGET_ALBUM = 50
        const val TARGET_EDITION = 60
        const val TARGET_COLLECTION = 70
    }
}
