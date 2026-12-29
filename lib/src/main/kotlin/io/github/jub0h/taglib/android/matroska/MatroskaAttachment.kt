package io.github.jub0h.taglib.android.matroska

/** Detached metadata for one Matroska AttachedFile. Payload bytes are not included. */
@ConsistentCopyVisibility
public data class MatroskaAttachment internal constructor(
    val index: Int,
    val fileName: String,
    val mediaType: String,
    val description: String?,
    /** The raw unsigned 64-bit Matroska UID bit pattern, represented by a Kotlin Long. */
    val uid: Long,
    val sizeBytes: Long
) {
    /** True when the attachment declares an image media type. */
    public val isImage: Boolean
        get() = mediaType.startsWith("image/", ignoreCase = true)
}
