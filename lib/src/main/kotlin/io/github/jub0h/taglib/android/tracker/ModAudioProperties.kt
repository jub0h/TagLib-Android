package io.github.jub0h.taglib.android.tracker

import io.github.jub0h.taglib.android.TagSession

/**
 * Detached MOD-specific properties exposed by TagLib 2.3.2.
 *
 * [instrumentCount] and [lengthInPatterns] are the values reported by
 * `Mod::Properties`. The channel count is available from
 * [TagSession.audioProperties]. These describe tracker module structure rather
 * than encoded-audio stream properties.
 */
@ConsistentCopyVisibility
public data class ModAudioProperties internal constructor(
    val instrumentCount: Long,
    val lengthInPatterns: Int
) {
    init {
        require(instrumentCount >= 0L) { "instrumentCount must be non-negative." }
        require(lengthInPatterns in 0..255) { "lengthInPatterns must fit an unsigned byte." }
    }
}
