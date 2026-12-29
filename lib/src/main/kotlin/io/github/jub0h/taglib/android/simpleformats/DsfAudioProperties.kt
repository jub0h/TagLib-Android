package io.github.jub0h.taglib.android.simpleformats

/**
 * Detached snapshot of the DSF-specific technical audio properties exposed by TagLib 2.3.2.
 *
 * The numeric values preserve zero because it is part of the parser result. Negative values
 * are represented as null when TagLib's signed accessors cannot represent the source value.
 * [sampleCount] is exposed only when TagLib returns a non-negative signed 64-bit value.
 */
@ConsistentCopyVisibility
public data class DsfAudioProperties internal constructor(
    val formatVersion: Int?,
    val formatId: Int?,
    val channelType: Int?,
    val bitsPerSample: Int?,
    val sampleCount: Long?,
    val blockSizePerChannel: Int?
)
