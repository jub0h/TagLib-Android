package io.github.jub0h.taglib.android.riff

/**
 * Detached snapshot of the AIFF-specific audio properties exposed by TagLib 2.3.2.
 *
 * [compressionType] contains the raw four-byte AIFF-C compression identifier,
 * or an empty array for standard AIFF. [compressionName] is the name decoded by
 * TagLib and is empty for standard AIFF. Bit depth is null when TagLib reports
 * no positive value; the unsigned sample-frame count preserves zero.
 */
public class AiffAudioProperties internal constructor(
    public val bitsPerSample: Int?,
    public val sampleFrames: Long?,
    public val isAiffC: Boolean,
    compressionType: ByteArray,
    public val compressionName: String
) {
    private val compressionTypeBytes = compressionType.copyOf()

    /** Returns a detached copy of the raw AIFF-C compression identifier. */
    public val compressionType: ByteArray
        get() = compressionTypeBytes.copyOf()

    init {
        require(bitsPerSample == null || bitsPerSample > 0) {
            "bitsPerSample must be positive when present."
        }
        require(sampleFrames == null || sampleFrames >= 0L) {
            "sampleFrames must be non-negative when present."
        }
        require(compressionTypeBytes.isEmpty() || compressionTypeBytes.size == 4) {
            "An AIFF-C compression identifier must contain exactly four bytes."
        }
        require(isAiffC == compressionTypeBytes.isNotEmpty()) {
            "The AIFF-C flag must match the presence of its compression identifier."
        }
    }

    override fun toString(): String =
        "AiffAudioProperties(bitsPerSample=$bitsPerSample, sampleFrames=$sampleFrames, " +
                "isAiffC=$isAiffC, compressionName=$compressionName)"
}
