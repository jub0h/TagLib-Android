package io.github.jub0h.taglib.android

/**
 * Immutable Speex identification-header properties exposed by TagLib 2.3.2.
 *
 * [bitrateNominal] is preserved exactly as returned by TagLib. Common bitrate
 * information remains available from [AudioProperties].
 */
data class SpeexAudioProperties(
    val speexVersion: Int,
    val bitrateNominal: Int
)
