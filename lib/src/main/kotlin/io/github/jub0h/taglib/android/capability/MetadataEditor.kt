package io.github.jub0h.taglib.android.capability

import io.github.jub0h.taglib.android.publication.SavePlan
import io.github.jub0h.taglib.android.publication.TagSessionState

/**
 * Mutation and save capability for a TagLib session.
 *
 * The contract deliberately exposes the existing no-argument save operation.
 * Format-specific save overloads remain available through [TagSession] and
 * are not silently collapsed into a generic API.
 */
public interface MetadataEditor {
    /** Current lifecycle state of the native session. */
    public val state: TagSessionState

    /** Conservative preflight for the next save/publication cycle. */
    public fun prepareSave(): SavePlan

    /** Writes the Working Copy without publishing it to the original source. */
    public fun save()
}
