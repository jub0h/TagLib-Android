package io.github.jub0h.taglib.android.matroska

/** Detached properties decoded from one Matroska TrackEntry. */
@ConsistentCopyVisibility
public data class MatroskaTrack internal constructor(
    val trackNumber: Long?,
    val trackUid: Long?,
    val trackType: Long?,
    val codecId: String?,
    val name: String?,
    val language: String?,
    val enabled: Boolean,
    val defaultTrack: Boolean,
    val forced: Boolean,
    val defaultDurationNanoseconds: Long?,
    val codecDelayNanoseconds: Long?,
    val seekPreRollNanoseconds: Long?,
    val audioSamplingFrequencyHz: Double?,
    val audioOutputSamplingFrequencyHz: Double?,
    val audioChannels: Long?,
    val audioBitDepth: Long?,
    val videoPixelWidth: Long?,
    val videoPixelHeight: Long?,
    val videoDisplayWidth: Long?,
    val videoDisplayHeight: Long?,
    val videoDisplayUnit: Long?
)
