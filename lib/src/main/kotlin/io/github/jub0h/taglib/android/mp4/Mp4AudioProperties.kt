package io.github.jub0h.taglib.android.mp4

/** Codec families exposed by TagLib 2.3.2 for MP4 audio sample descriptions. */
public enum class Mp4AudioCodec {
    UNKNOWN,
    AAC,
    ALAC,
    AC3,
    EAC3,
    FLAC,
    DTS,
    OPUS
}

/**
 * Detached snapshot of the audio properties specific to an MP4 file.
 *
 * Numeric measurements are null when TagLib reports a non-positive or
 * unavailable value. [codecId] preserves the sample-description FourCC even
 * when [codec] is [Mp4AudioCodec.UNKNOWN].
 */
@ConsistentCopyVisibility
public data class Mp4AudioProperties internal constructor(
    val durationMillis: Long?,
    val bitrateKbps: Int?,
    val sampleRateHz: Int?,
    val channels: Int?,
    val bitsPerSample: Int?,
    val isEncrypted: Boolean,
    val codec: Mp4AudioCodec,
    val codecId: String?
)
