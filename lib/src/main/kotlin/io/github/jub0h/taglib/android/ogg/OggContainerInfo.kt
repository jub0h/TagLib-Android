package io.github.jub0h.taglib.android.ogg

/** Detached structural snapshot of all physical pages and logical streams in an Ogg file. */
@ConsistentCopyVisibility
public data class OggContainerInfo internal constructor(
    val pages: List<OggPageInfo>,
    val logicalStreams: List<OggLogicalStreamInfo>
)
