package io.github.jub0h.taglib.android.ape

/**
 * Detached technical audio properties parsed from a Monkey's Audio file.
 *
 * Zero-valued measurements mean TagLib did not provide a positive value for
 * that field. [sampleFrames] is widened from TagLib's unsigned 32-bit count.
 */
@ConsistentCopyVisibility
public data class ApeAudioProperties internal constructor(
    val version: Int,
    val bitsPerSample: Int,
    val sampleFrames: Long,
    val durationMillis: Long,
    val bitrateKbps: Int,
    val sampleRateHz: Int,
    val channels: Int
) {
    init {
        require(version >= 0) { "version must not be negative." }
        require(bitsPerSample >= 0) { "bitsPerSample must not be negative." }
        require(sampleFrames >= 0L) { "sampleFrames must not be negative." }
        require(durationMillis >= 0L) { "durationMillis must not be negative." }
        require(bitrateKbps >= 0) { "bitrateKbps must not be negative." }
        require(sampleRateHz >= 0) { "sampleRateHz must not be negative." }
        require(channels >= 0) { "channels must not be negative." }
    }
}
