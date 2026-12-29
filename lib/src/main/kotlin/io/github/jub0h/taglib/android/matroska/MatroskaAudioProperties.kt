package io.github.jub0h.taglib.android.matroska

import io.github.jub0h.taglib.android.TagSession

/**
 * Detached technical properties exposed by TagLib 2.3.2 for Matroska files.
 *
 * [docType] is the EBML document type, commonly `matroska` or `webm`.
 * [docTypeVersion] is the document type version. [codecName] is TagLib's
 * CodecID string for the first audio track whose properties it recognizes.
 * [segmentTitle] is the general Segment name, not the Matroska tag TITLE.
 * [bitsPerSample] is the bit depth reported for that recognized audio track.
 *
 * Common duration, bitrate, sample rate, and channel count remain available
 * through [TagSession.audioProperties]. TagLib 2.3.2 does not expose the raw
 * Segment Info object, TimestampScale, individual track entries, or per-track
 * enumeration through its public Matroska properties API. The codec and bit
 * depth fields therefore describe TagLib's aggregate audio-properties result,
 * not a complete track inventory.
 */
@ConsistentCopyVisibility
public data class MatroskaAudioProperties internal constructor(
    val docType: String?,
    val docTypeVersion: Int?,
    val codecName: String?,
    val segmentTitle: String?,
    val bitsPerSample: Int?
) {
    init {
        require(docTypeVersion == null || docTypeVersion >= 0) {
            "docTypeVersion must not be negative."
        }
        require(bitsPerSample == null || bitsPerSample >= 0) {
            "bitsPerSample must not be negative."
        }
    }
}
