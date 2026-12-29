package io.github.jub0h.taglib.android.ape

/** Detached source/footer information for the APE tag exposed by the session. */
public data class ApeTagInfo(
    /** Whether an APE tag was detected in the file when the session was opened. */
    val presentInSource: Boolean,
    val footerVersion: Int?,
    val headerPresent: Boolean?,
    val footerPresent: Boolean?,
    val declaredItemCount: Int?,
    /** Number of items currently exposed by TagLib's in-memory item map. */
    val parsedItemCount: Int,
    val tagSizeBytes: Long?,
    val completeTagSizeBytes: Long?
)
