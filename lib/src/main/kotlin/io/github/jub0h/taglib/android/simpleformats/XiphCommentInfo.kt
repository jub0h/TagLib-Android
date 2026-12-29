package io.github.jub0h.taglib.android.simpleformats

/**
 * Detached information about the XiphComment exposed by the active parser.
 *
 * [fieldCount] includes both textual comment values and embedded picture
 * records represented by METADATA_BLOCK_PICTURE. The vendor identifier is
 * read-only because TagLib 2.3.2 does not expose a public setter for it.
 */
@ConsistentCopyVisibility
public data class XiphCommentInfo internal constructor(
    val vendorId: String,
    val fieldCount: Long
)
