package io.github.jub0h.taglib.android.id3.v2

import java.util.Collections

/**
 * Detached structural snapshot of an ID3v2 tag.
 *
 * Header flags and sizes are reported from TagLib's parsed header. Padding is
 * nullable because it can only be derived when the parsed frame and extended
 * header sizes fit consistently inside the declared tag body.
 *
 * @property majorVersion ID3v2 major version byte (2, 3, or 4 when recognized).
 * @property revisionNumber ID3v2 revision byte.
 * @property unsynchronisation Whether tag-level unsynchronisation is declared.
 * @property hasExtendedHeader Whether an extended header is declared.
 * @property extendedHeaderSizeBytes Parsed extended-header size, or null when absent/unavailable.
 * @property experimentalIndicator Whether the experimental indicator is set.
 * @property footerPresent Whether a footer is declared.
 * @property tagSizeBytes Declared tag body size, excluding the 10-byte header and footer.
 * @property completeTagSizeBytes Complete declared tag size including header and optional footer.
 * @property paddingBytes Derived padding size, or null when it cannot be determined reliably.
 * @property frameIdsInOrder Frame identifiers in TagLib's parsed order, including duplicates.
 */
public class Id3v2TagInfo internal constructor(
    public val majorVersion: Int,
    public val revisionNumber: Int,
    public val unsynchronisation: Boolean,
    public val hasExtendedHeader: Boolean,
    public val extendedHeaderSizeBytes: Long?,
    public val experimentalIndicator: Boolean,
    public val footerPresent: Boolean,
    public val tagSizeBytes: Long,
    public val completeTagSizeBytes: Long,
    public val paddingBytes: Long?,
    frameIds: List<String>
) {
    /** Immutable frame identifier sequence in original parsed order. */
    public val frameIdsInOrder: List<String> =
        Collections.unmodifiableList(ArrayList(frameIds))

    /** Number of parsed frames. */
    public val frameCount: Int
        get() = frameIdsInOrder.size

    public companion object {
        /** Maximum representable ID3v2 tag-body size (28-bit synchsafe integer). */
        public const val MAX_TAG_BODY_SIZE_BYTES: Long = 0x0FFFFFFFL

        /** ID3v2 header size. */
        public const val HEADER_SIZE_BYTES: Int = 10

        /** ID3v2 footer size when present. */
        public const val FOOTER_SIZE_BYTES: Int = 10
    }
}
