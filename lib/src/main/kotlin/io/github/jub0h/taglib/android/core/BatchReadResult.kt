package io.github.jub0h.taglib.android.core

import io.github.jub0h.taglib.android.artwork.ArtworkInfo
import java.util.ArrayList
import java.util.Collections
import java.util.LinkedHashMap

/**
 * Immutable result of one PropertyMap-centered batch read.
 *
 * [properties] contains only the requested keys that were present. Optional
 * snapshots are null when they were not requested; an empty artwork list
 * means artwork information was requested but no embedded pictures exist.
 * Artwork payload bytes are never included in this result.
 */
public class BatchReadResult internal constructor(
    properties: Map<String, List<String>>,
    public val audioProperties: AudioProperties?,
    artworkInfo: List<ArtworkInfo>?,
    public val formatInfo: AudioFormatInfo?
) {

    /** Requested common PropertyMap values, preserving TagLib's value order for each key. */
    public val properties: Map<String, List<String>> =
        Collections.unmodifiableMap(LinkedHashMap<String, List<String>>(properties.size).apply {
            properties.forEach { (key, values) ->
                put(key, Collections.unmodifiableList(ArrayList(values)))
            }
        })

    /** Artwork metadata without image bytes, or null when not requested. */
    public val artworkInfo: List<ArtworkInfo>? = artworkInfo?.let {
        Collections.unmodifiableList(ArrayList(it))
    }
}
