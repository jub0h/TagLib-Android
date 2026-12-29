package io.github.jub0h.taglib.android.asf

/** ASF audio codec families recognized by TagLib 2.3.2. */
public enum class AsfAudioCodec {
    UNKNOWN,
    WMA1,
    WMA2,
    WMA9_PRO,
    WMA9_LOSSLESS
}

/**
 * Detached snapshot of the audio properties specific to an ASF file.
 *
 * [bitsPerSample] is null when TagLib reports no positive value. Empty codec
 * strings are exposed as null; [codec] remains UNKNOWN when TagLib cannot map
 * the source codec identifier to one of its supported families.
 */
@ConsistentCopyVisibility
public data class AsfAudioProperties internal constructor(
    val bitsPerSample: Int?,
    val codec: AsfAudioCodec,
    val codecName: String?,
    val codecDescription: String?,
    val isEncrypted: Boolean
)
