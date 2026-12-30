package io.github.jub0h.taglib.android.capability

import io.github.jub0h.taglib.android.publication.PublishMode
import io.github.jub0h.taglib.android.publication.TagPublicationResult

/**
 * Capability that publishes a saved Working Copy to its original destination.
 *
 * Publication is intentionally separate from [MetadataEditor.save]. A caller
 * can therefore save and validate a private copy without changing the source.
 */
public interface PublicationSession {
    /** Publishes using the library's default verification mode. */
    public fun publish(): TagPublicationResult

    /** Publishes with explicit post-publication verification semantics. */
    public fun publish(mode: PublishMode): TagPublicationResult
}
