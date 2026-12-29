package io.github.jub0h.taglib.android.flac

/**
 * Immutable technical properties exposed by TagLib for FLAC streams, including
 * native FLAC and Ogg FLAC.
 *
 * The MD5 signature is the raw 16-byte STREAMINFO signature when TagLib
 * provides it. An empty array means the parser did not provide a complete
 * signature. An all-zero signature is preserved as reported by TagLib and
 * means that no checksum value was recorded in the stream.
 */
public class FlacAudioProperties internal constructor(
    public val bitsPerSample: Int,
    public val sampleFrames: Long,
    signature: ByteArray
) {
    private val signatureBytes = signature.copyOf()

    /** Returns a detached copy of the STREAMINFO MD5 signature (16 bytes, or empty if unavailable). */
    public val signature: ByteArray
        get() = signatureBytes.copyOf()

    init {
        require(bitsPerSample >= 0) { "bitsPerSample must not be negative." }
        require(sampleFrames >= 0L) { "sampleFrames must not be negative." }
        require(signatureBytes.isEmpty() || signatureBytes.size == 16) {
            "A FLAC STREAMINFO signature must be empty or contain 16 bytes."
        }
    }

    override fun toString(): String =
        "FlacAudioProperties(bitsPerSample=$bitsPerSample, sampleFrames=$sampleFrames)"
}
