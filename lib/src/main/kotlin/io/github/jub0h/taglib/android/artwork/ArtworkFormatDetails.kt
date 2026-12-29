package io.github.jub0h.taglib.android.artwork

import io.github.jub0h.taglib.android.core.AudioFormat

/**
 * Identifies the native artwork representation selected by the active parser.
 * This describes storage capabilities, not validation of the image bytes.
 */
public enum class ArtworkStorageFormat {
    ID3V2_APIC,
    FLAC_PICTURE_BLOCK,
    XIPH_COMMENT_PICTURE,
    ASF_WM_PICTURE,
    MP4_COVR,
    APE_COVER_ART,
    MATROSKA_ATTACHMENTS,
    TAGLIB_COMPLEX_PROPERTY,
    UNSUPPORTED
}

/**
 * Format-specific artwork fields represented by TagLib 2.3.2.
 *
 * A false field means that the native representation does not carry that
 * metadata; it does not mean the corresponding common input field is invalid.
 * [hasNativeImageFormatEnum] distinguishes a native format enum such as MP4's
 * `CoverArt::Format` from representations that store a MIME string instead.
 */
@ConsistentCopyVisibility
public data class ArtworkFormatDetails internal constructor(
    val storageFormat: ArtworkStorageFormat,
    val nativeTypeName: String,
    val supportsDescription: Boolean,
    val supportsPictureType: Boolean,
    val supportsDimensions: Boolean,
    val supportsTextEncoding: Boolean,
    val hasNativeImageFormatEnum: Boolean,
    val supportsMultiplePictures: Boolean,
    val maximumPictureCount: Int?,
    val formatMutationSupported: Boolean,
    val limitation: String? = null
) {
    public companion object {
        internal fun forFormat(format: AudioFormat): ArtworkFormatDetails = when (format) {
            AudioFormat.MPEG -> ArtworkFormatDetails(
                ArtworkStorageFormat.ID3V2_APIC, "ID3v2::AttachedPictureFrame",
                true, true, false, true, false, true, null, true,
                "Artwork mutations target ID3v2 APIC frames only; ID3v1 and APE tags are preserved."
            )
            AudioFormat.FLAC -> ArtworkFormatDetails(
                ArtworkStorageFormat.FLAC_PICTURE_BLOCK, "FLAC::Picture",
                true, true, true, false, false, true, null, true
            )
            AudioFormat.OGG_VORBIS, AudioFormat.OGG_OPUS, AudioFormat.OGG_SPEEX,
            AudioFormat.OGG_FLAC -> ArtworkFormatDetails(
                ArtworkStorageFormat.XIPH_COMMENT_PICTURE, "Ogg::XiphComment / FLAC::Picture",
                true, true, true, false, false, true, null, format != AudioFormat.OGG_FLAC,
                if (format == AudioFormat.OGG_FLAC) "Artwork mutation remains disabled for the specialized Ogg FLAC save path." else null
            )
            AudioFormat.ASF -> ArtworkFormatDetails(
                ArtworkStorageFormat.ASF_WM_PICTURE, "ASF::Picture / WM/Picture",
                true, true, false, false, false, true, null, true
            )
            AudioFormat.MP4 -> ArtworkFormatDetails(
                ArtworkStorageFormat.MP4_COVR, "MP4::CoverArt / covr",
                false, false, false, false, true, true, null, true,
                "MP4 covr stores a native image-format enum and bytes; MIME is derived for recognized formats and absent for Unknown. Description, picture type and dimensions are not represented."
            )
            AudioFormat.APE -> ArtworkFormatDetails(
                ArtworkStorageFormat.APE_COVER_ART, "APE::Tag cover-art items",
                false, false, false, false, false, false, null, false,
                "APE commonly stores front-cover and back-cover binary items, but this binding has no verified APE artwork adapter."
            )
            AudioFormat.WAV, AudioFormat.AIFF, AudioFormat.DSF, AudioFormat.MPC,
            AudioFormat.TRUEAUDIO, AudioFormat.WAVPACK -> ArtworkFormatDetails(
                ArtworkStorageFormat.TAGLIB_COMPLEX_PROPERTY, "TagLib::File::complexProperties(PICTURE)",
                false, false, false, false, false, false, null, false,
                "No verified format-specific artwork adapter is enabled."
            )
            AudioFormat.MATROSKA -> ArtworkFormatDetails(
                ArtworkStorageFormat.MATROSKA_ATTACHMENTS, "Matroska::AttachedFile",
                true, false, false, false, false, true, null, false,
                "Matroska images are stored as Attachments. Use matroskaAttachments() and readMatroskaAttachment(); generic PictureType and artwork mutation are not represented."
            )
            AudioFormat.SHORTEN, AudioFormat.DSDIFF, AudioFormat.MOD, AudioFormat.IT, AudioFormat.S3M,
            AudioFormat.XM -> ArtworkFormatDetails(
                ArtworkStorageFormat.UNSUPPORTED, "", false, false, false, false,
                false, false, null, false, "The active parser does not expose a verified artwork adapter."
            )
        }
    }
}
