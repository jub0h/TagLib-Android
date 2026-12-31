package io.github.jub0h.taglib.android.capability

import io.github.jub0h.taglib.android.publication.PublishMode
import io.github.jub0h.taglib.android.publication.TagPublicationResult

/**
 * Capability that publishes a saved Working Copy to its original destination.
 *
 * Publication is intentionally separate from [MetadataEditor.save]. A caller
 * can therefore save and validate a private copy without changing the source.
 *
 * For `content://` destinations, conflict detection depends on the identity
 * exposed by the provider's file descriptor. A descriptor is treated as
 * identity-stable only when its nonzero inode and `(st_dev, st_ino)` pair match
 * the source snapshot (or the most recent successful publication snapshot).
 * In that case, the library can compare size, modification time, and change
 * time before writing. If the pair does not match, or the inode is zero, the
 * provider is treated as identity-unstable and only size can be compared
 * reliably. An external replacement or modification that preserves the size
 * may therefore go undetected before publication.
 *
 * Provider-backed writes are in-place and are not generally atomic. `VERIFIED`
 * performs a bounded post-publication read-back of the expected bytes, but it
 * does not make the provider write atomic or prevent a concurrent same-size
 * change from being overwritten.
 */
public interface PublicationSession {
    /** Publishes using the library's default verification mode. */
    public fun publish(): TagPublicationResult

    /** Publishes with explicit post-publication verification semantics. */
    public fun publish(mode: PublishMode): TagPublicationResult
}
