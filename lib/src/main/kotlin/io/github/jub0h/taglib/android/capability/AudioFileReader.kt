package io.github.jub0h.taglib.android.capability

import io.github.jub0h.taglib.android.core.AudioFormatInfo
import io.github.jub0h.taglib.android.core.AudioProperties
import io.github.jub0h.taglib.android.core.AudioTagSnapshot
import io.github.jub0h.taglib.android.artwork.ArtworkInfo
import io.github.jub0h.taglib.android.preservation.MetadataPreservationReport

/**
 * Read-only capability shared by generic audio-file consumers.
 *
 * Implementations return detached snapshots. Format-specific access remains
 * available on [io.github.jub0h.taglib.android.TagSession] when a consumer
 * needs a specialized API.
 */
public interface AudioFileReader {
    /** Detected format and the capabilities enabled for the current session. */
    public val formatInfo: AudioFormatInfo

    /** Common technical properties reported by the parser. */
    public val audioProperties: AudioProperties

    /** Detached snapshots for every addressable tag family. */
    public fun tagSnapshots(): List<AudioTagSnapshot>

    /** Metadata-only artwork descriptors; image bytes are not transferred. */
    public fun artwork(): List<ArtworkInfo>

    /** Warnings and limitations reported by the active parser and writer. */
    public fun metadataPreservationReport(): MetadataPreservationReport
}
