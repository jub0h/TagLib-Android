package io.github.jub0h.taglib.android.simpleformats

import io.github.jub0h.taglib.android.core.AudioProperties

/**
 * Immutable Speex identification-header properties exposed by TagLib 2.3.2.
 *
 * [bitrateNominal] is preserved exactly as returned by TagLib. Common bitrate
 * information remains available from [AudioProperties].
 */
@ConsistentCopyVisibility
public data class SpeexAudioProperties internal constructor(
    val speexVersion: Int,
    val bitrateNominal: Int
)
