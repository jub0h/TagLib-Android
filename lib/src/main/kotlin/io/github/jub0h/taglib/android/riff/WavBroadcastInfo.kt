package io.github.jub0h.taglib.android.riff

/** Detached presence snapshot for the WAV BEXT and iXML chunks. */
public data class WavBroadcastInfo(
    val hasBextData: Boolean,
    val hasIXMLData: Boolean
)
