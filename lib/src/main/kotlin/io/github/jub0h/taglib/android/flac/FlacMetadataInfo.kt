package io.github.jub0h.taglib.android.flac

/**
 * Snapshot of the metadata-presence flags reported by TagLib's FLAC::File.
 *
 * TagLib documents these flags as describing metadata present in the parsed
 * file. After an in-memory mutation they may continue to describe the original
 * on-disk state until the file is saved and reopened.
 */
@ConsistentCopyVisibility
public data class FlacMetadataInfo internal constructor(
    val hasID3v1Tag: Boolean,
    val hasID3v2Tag: Boolean,
    val hasXiphComment: Boolean,
    val hasIXMLData: Boolean,
    val hasBEXTData: Boolean
)
