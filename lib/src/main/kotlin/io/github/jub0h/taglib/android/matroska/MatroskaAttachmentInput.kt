package io.github.jub0h.taglib.android.matroska

/**
 * Immutable input for a Matroska attachment. The payload is defensively copied
 * on construction and every public read; it is never decoded or interpreted.
 * A UID of zero asks TagLib-Android to choose a unique non-zero UID.
 */
public class MatroskaAttachmentInput @JvmOverloads constructor(
    public val fileName: String,
    public val mediaType: String,
    data: ByteArray,
    public val description: String? = null,
    public val uid: Long = 0L
) {
    private val content = data.copyOf()

    /** Returns a defensive copy of the attachment payload. */
    public val data: ByteArray
        get() = content.copyOf()

    internal fun copyData(): ByteArray = content.copyOf()
}
