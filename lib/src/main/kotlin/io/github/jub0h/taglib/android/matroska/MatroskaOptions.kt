package io.github.jub0h.taglib.android.matroska

import io.github.jub0h.taglib.android.OpenOptions

/**
 * Controls how much of a Matroska file TagLib scans when opening a session.
 *
 * FAST scans at most the first 512 KiB of the Segment, AVERAGE scans the full
 * Segment, and ACCURATE additionally validates SeekHead and Cues positions.
 * [OpenOptions] defaults to FAST to bound initial scanning. Matroska metadata
 * mutations are disabled for FAST sessions whose source exceeds that scan
 * window, because unseen Tags, Attachments, or Chapters cannot be ruled out.
 * Choose AVERAGE or ACCURATE when a large file may need metadata mutation.
 */
public enum class MatroskaReadStyle {
    FAST,
    AVERAGE,
    ACCURATE
}

/**
 * Controls the layout strategy requested for Matroska serialization.
 *
 * These values preserve the order of TagLib 2.3.2 WriteStyle. The native
 * bridge reserves zero for a save call without an explicit style and maps
 * these values to the corresponding upstream entries. TagLib's serializer is
 * invoked only when the source was scanned completely and had no pre-existing
 * Tags block, attachments, chapters, or other reported complex elements, so
 * deferred attachment payloads and unmodelled tag children are not discarded.
 */
public enum class MatroskaWriteStyle {
    COMPACT,
    DO_NOT_SHRINK,
    AVOID_INSERT
}
