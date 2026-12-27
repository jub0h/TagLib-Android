package io.github.jub0h.taglib.android

/** Detached presence snapshot for the WAV BEXT and iXML chunks. */
data class WavBroadcastInfo(
    val hasBextData: Boolean,
    val hasIXMLData: Boolean
)
