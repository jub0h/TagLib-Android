package io.github.jub0h.taglib.android.mpeg

/** MPEG-specific technical properties reported by TagLib. */
@ConsistentCopyVisibility
public data class MpegAudioProperties internal constructor(
    /** Common properties measured or inferred by TagLib. */
    val durationMillis: Long?,
    val bitrateKbps: Int?,
    val sampleRateHz: Int?,
    val channels: Int?,
    /** MPEG audio version encoded in the first valid frame header. */
    val version: MpegVersion?,
    /** MPEG audio layer encoded in the first valid frame header. */
    val layer: Int?,
    val protectionEnabled: Boolean?,
    val channelMode: MpegChannelMode?,
    val channelConfiguration: MpegChannelConfiguration?,
    val isADTS: Boolean?,
    val isCopyrighted: Boolean?,
    val isOriginal: Boolean?,
    val frameBitrateKbps: Int?,
    val frameSampleRateHz: Int?,
    val isPadded: Boolean?,
    val frameLengthBytes: Int?,
    val samplesPerFrame: Int?,
    /** Xing/VBRI information declared by the stream, when present and valid. */
    val vbrHeader: MpegVbrHeader?
)

public enum class MpegVersion { MPEG_1, MPEG_2, MPEG_2_5, MPEG_4 }

public enum class MpegChannelMode { STEREO, JOINT_STEREO, DUAL_CHANNEL, SINGLE_CHANNEL }

public enum class MpegChannelConfiguration {
    CUSTOM,
    FRONT_CENTER,
    FRONT_LEFT_RIGHT,
    FRONT_CENTER_LEFT_RIGHT,
    FRONT_CENTER_LEFT_RIGHT_BACK_CENTER,
    FRONT_CENTER_LEFT_RIGHT_BACK_LEFT_RIGHT,
    FRONT_CENTER_LEFT_RIGHT_BACK_LEFT_RIGHT_LFE,
    FRONT_CENTER_LEFT_RIGHT_SIDE_LEFT_RIGHT_BACK_LEFT_RIGHT_LFE
}
