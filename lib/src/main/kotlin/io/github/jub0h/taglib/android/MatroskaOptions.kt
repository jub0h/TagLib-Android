package io.github.jub0h.taglib.android

/**
 * Controls how much of a Matroska file TagLib scans when opening a session.
 *
 * FAST scans a bounded initial portion, AVERAGE scans the Segment for general
 * audio properties, and ACCURATE additionally validates SeekHead and Cues
 * positions. [OpenOptions] defaults to FAST to bound initial Matroska scanning;
 * callers can opt into a more exhaustive style when appropriate.
 */
enum class MatroskaReadStyle {
    FAST,
    AVERAGE,
    ACCURATE
}

/**
 * Controls the layout strategy requested for Matroska serialization.
 *
 * These values preserve the order of TagLib 2.3.2 WriteStyle. The native
 * bridge reserves zero for a save call without an explicit style and maps
 * these values to the corresponding upstream entries. In phase 4.16.1 no
 * Matroska metadata mutation is enabled, so saving a Matroska Working Copy is
 * a byte-preserving no-op and does not invoke TagLib's serializer. The style
 * becomes effective when the later Matroska write operations are introduced.
 */
enum class MatroskaWriteStyle {
    COMPACT,
    DO_NOT_SHRINK,
    AVOID_INSERT
}
