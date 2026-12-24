package io.github.jub0h.taglib.android

/** Detached structural snapshot of all physical pages and logical streams in an Ogg file. */
data class OggContainerInfo(
    val pages: List<OggPageInfo>,
    val logicalStreams: List<OggLogicalStreamInfo>
)
