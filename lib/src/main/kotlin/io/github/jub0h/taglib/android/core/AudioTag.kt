package io.github.jub0h.taglib.android.core

import io.github.jub0h.taglib.android.TagLibException
import io.github.jub0h.taglib.android.publication.TagWriteResult

/**
 * Public contract for common textual metadata exposed by an audio source.
 *
 * This API represents the common property layer backed by TagLib's
 * PropertyMap. It does not replace format-specific metadata APIs.
 *
 * All returned collections must be immutable snapshots. Modifying a
 * collection obtained from this interface must never modify the active
 * audio session.
 */
public interface AudioTag {

    /**
     * Returns the common textual properties currently exposed by the parser.
     *
     * Keys use the canonical representation returned by TagLib. Values remain
     * lists because a property may contain multiple values.
     *
     * The returned map and its nested lists must be immutable snapshots.
     *
     * @return A snapshot of the common textual properties.
     * @throws TagLibException If the metadata cannot be read.
     */
    @Throws(TagLibException::class)
    public fun properties(): Map<String, List<String>>

    /**
     * Returns identifiers for metadata that TagLib could not represent as
     * common textual properties.
     *
     * These entries are separate from [properties] and may represent binary
     * data, unknown frames, or other format-specific metadata.
     *
     * The returned list must be an immutable snapshot.
     *
     * @throws TagLibException If the metadata cannot be read.
     */
    @get:Throws(TagLibException::class)
    public val unsupportedData: List<String>

    /**
     * Replaces the common textual properties represented by the supplied map.
     *
     * This operation follows the semantics of TagLib's PropertyMap API.
     * It is not a partial patch: callers should provide the complete set of
     * common properties they intend to retain. Depending on the concrete
     * format implementation, omitted common fields may be cleared.
     *
     * Values that the active format cannot apply are returned in
     * [TagWriteResult.unhandledProperties]. They are not silently discarded.
     *
     * This operation does not implicitly remove entries from [unsupportedData].
     * Removing unsupported metadata requires an explicit call to
     * [removeUnsupportedProperties].
     *
     * @param properties Complete set of common textual properties to apply.
     * @return The result describing properties that could not be applied.
     * @throws IllegalArgumentException If the supplied map contains invalid
     * arguments.
     * @throws IllegalStateException If the owning session is closed or does
     * not have a writable Context-backed working copy.
     * @throws TagLibException If the metadata cannot be modified.
     */
    @Throws(TagLibException::class)
    public fun setProperties(
        properties: Map<String, List<String>>
    ): TagWriteResult

    /**
     * Explicitly removes selected entries reported by [unsupportedData].
     *
     * Every supplied entry must be present in the current [unsupportedData]
     * snapshot. This operation must not be treated as a general-purpose
     * metadata clearing operation.
     *
     * @param keys Unsupported metadata entries to remove.
     * @throws IllegalArgumentException If an entry is not present in
     * [unsupportedData].
     * @throws IllegalStateException If the owning session is closed or does
     * not have a writable Context-backed working copy.
     * @throws TagLibException If the metadata cannot be modified.
     */
    @Throws(TagLibException::class)
    public fun removeUnsupportedProperties(keys: Set<String>): Unit

    /**
     * Gets or replaces the title convenience property.
     *
     * Assigning null clears this property.
     */
    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    public var title: String?

    /**
     * Gets or replaces the artist convenience property.
     *
     * Assigning null clears this property.
     */
    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    public var artist: String?

    /**
     * Gets or replaces the album convenience property.
     *
     * Assigning null clears this property.
     */
    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    public var album: String?

    /**
     * Gets or replaces the comment convenience property.
     *
     * Tracker formats use this field as a newline-delimited view of module
     * instrument/sample names (and, for IT, the message after those names).
     * Writing or clearing it can therefore replace or erase those names; it is
     * not an independent free-form comment field for MOD, IT, S3M, or XM.
     *
     * Assigning null clears this property.
     */
    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    public var comment: String?

    /**
     * Gets or replaces the genre convenience property.
     *
     * Assigning null clears this property.
     */
    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    public var genre: String?

    /**
     * Gets or replaces the year convenience property.
     *
     * Assigning null clears this property. The complete DATE property remains
     * available through [properties], including values that cannot be
     * represented by this numeric convenience property.
     */
    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    public var year: Int?

    /**
     * Gets or replaces the track-number convenience property.
     *
     * Assigning null clears this property. Complete TRACKNUMBER,
     * TRACKTOTAL, DISCNUMBER, and DISCTOTAL values remain available through
     * [properties] when supported by the format.
     */
    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    public var track: Int?
}