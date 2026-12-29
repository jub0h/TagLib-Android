package io.github.jub0h.taglib.android.riff

/** Detached presence snapshot for the WAV BEXT and iXML chunks. */
@ConsistentCopyVisibility
public data class WavBroadcastInfo internal constructor(
    val hasBextData: Boolean,
    val hasIXMLData: Boolean
)
