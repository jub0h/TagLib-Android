package io.github.jub0h.taglib.android.simpleformats

import io.github.jub0h.taglib.android.core.AudioProperties

/**
 * Immutable Vorbis identification-header properties exposed by TagLib 2.3.2.
 *
 * The bitrate bounds are the raw values reported by TagLib without rescaling.
 * A zero value is preserved when the corresponding header field is unset or
 * unavailable; common bitrate information remains available from [AudioProperties].
 */
@ConsistentCopyVisibility
public data class VorbisAudioProperties internal constructor(
    val vorbisVersion: Int,
    val bitrateMaximum: Int,
    val bitrateNominal: Int,
    val bitrateMinimum: Int
)
