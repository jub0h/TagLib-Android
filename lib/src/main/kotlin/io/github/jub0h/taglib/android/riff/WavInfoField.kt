package io.github.jub0h.taglib.android.riff

/**
 * A detached field from the RIFF INFO list in a WAV file.
 *
 * [id] is the original four-byte ASCII chunk identifier. [value] is the UTF-8
 * text decoded by TagLib's default RIFF INFO string handler.
 */
@ConsistentCopyVisibility
public data class WavInfoField internal constructor(
    val id: String,
    val value: String
)
