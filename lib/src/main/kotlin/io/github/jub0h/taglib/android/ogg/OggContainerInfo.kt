package io.github.jub0h.taglib.android.ogg

/** Detached structural snapshot of all physical pages and logical streams in an Ogg file. */
public data class OggContainerInfo(
    val pages: List<OggPageInfo>,
    val logicalStreams: List<OggLogicalStreamInfo>
)
