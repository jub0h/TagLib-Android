package io.github.jub0h.taglib.android.mpeg

/** Stream-declared frame count and size from a valid Xing/VBRI header. */
public data class MpegVbrHeader(
    val type: Type,
    val totalFrames: Long,
    val totalSizeBytes: Long
) {
    public enum class Type { XING, VBRI }
}
