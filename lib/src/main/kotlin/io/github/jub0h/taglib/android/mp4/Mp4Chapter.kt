package io.github.jub0h.taglib.android.mp4

/** Selects the independent chapter representation stored in an MP4 file. */
public enum class Mp4ChapterSystem {
    /** Nero `moov/udta/chpl` chapter atom. */
    NERO,

    /** QuickTime text chapter track referenced by an audio track. */
    QUICKTIME
}

/**
 * One chapter entry. Duration is derived from subsequent start times or movie duration;
 * it is informational and is ignored when chapter entries are written.
 */
public data class Mp4Chapter(
    val title: String,
    val startTimeMillis: Long,
    val durationMillis: Long?
)

/** Describes whether the selected chapter representation exists and can be interpreted. */
public enum class Mp4ChapterListState {
    /** No chapter atom or referenced QuickTime chapter track exists. */
    ABSENT,

    /** The chapter representation was read successfully, including an empty list. */
    PRESENT,

    /** Chapter storage exists but its structure or payload is not safely interpretable. */
    MALFORMED
}

/** Detached snapshot of one MP4 chapter representation. */
@ConsistentCopyVisibility
public data class Mp4ChapterList internal constructor(
    val system: Mp4ChapterSystem,
    val state: Mp4ChapterListState,
    val chapters: List<Mp4Chapter>
)
