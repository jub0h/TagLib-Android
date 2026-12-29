package io.github.jub0h.taglib.android.ape

/** Original-source tag presence reported by TagLib's Monkey's Audio parser. */
@ConsistentCopyVisibility
public data class ApeFileInfo internal constructor(
    /** Whether an APE tag was detected when the APE file was opened. */
    val hasApeTag: Boolean,
    /** Whether an ID3v1 tag was detected when the APE file was opened. */
    val hasID3v1Tag: Boolean
)
