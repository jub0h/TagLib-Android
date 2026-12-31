package io.github.jub0h.taglib.android.internal

import android.system.ErrnoException
import io.github.jub0h.taglib.android.OpenOptions
import io.github.jub0h.taglib.android.ResourceLimits
import io.github.jub0h.taglib.android.ape.ApeAudioProperties
import io.github.jub0h.taglib.android.ape.ApeFileInfo
import io.github.jub0h.taglib.android.ape.ApeItem
import io.github.jub0h.taglib.android.ape.ApeItemValue
import io.github.jub0h.taglib.android.ape.ApeTagInfo
import io.github.jub0h.taglib.android.artwork.ArtworkInfo
import io.github.jub0h.taglib.android.artwork.ArtworkInput
import io.github.jub0h.taglib.android.artwork.EmbeddedPicture
import io.github.jub0h.taglib.android.artwork.PictureType
import io.github.jub0h.taglib.android.artwork.toNativePictureType
import io.github.jub0h.taglib.android.asf.AsfAttribute
import io.github.jub0h.taglib.android.asf.AsfAttributeValue
import io.github.jub0h.taglib.android.asf.AsfAudioCodec
import io.github.jub0h.taglib.android.asf.AsfAudioProperties
import io.github.jub0h.taglib.android.core.BatchReadResult
import io.github.jub0h.taglib.android.core.AudioCapability
import io.github.jub0h.taglib.android.core.AudioFileStructure
import io.github.jub0h.taglib.android.core.AudioFormat
import io.github.jub0h.taglib.android.core.AudioFormatInfo
import io.github.jub0h.taglib.android.core.AudioFormatLimitation
import io.github.jub0h.taglib.android.core.AudioProperties
import io.github.jub0h.taglib.android.core.AudioTagSnapshot
import io.github.jub0h.taglib.android.core.AudioTagType
import io.github.jub0h.taglib.android.core.ComplexValue
import io.github.jub0h.taglib.android.flac.FlacAudioProperties
import io.github.jub0h.taglib.android.flac.FlacMetadataBlock
import io.github.jub0h.taglib.android.flac.FlacMetadataInfo
import io.github.jub0h.taglib.android.id3.v1.Id3v1Genres
import io.github.jub0h.taglib.android.id3.v2.Id3v2FrameInfo
import io.github.jub0h.taglib.android.id3.v2.Id3v2TagInfo
import io.github.jub0h.taglib.android.id3.v2.Id3v2WriteVersion
import io.github.jub0h.taglib.android.diagnostics.TagSessionMetrics
import io.github.jub0h.taglib.android.matroska.MatroskaAttachment
import io.github.jub0h.taglib.android.matroska.MatroskaAttachmentInput
import io.github.jub0h.taglib.android.matroska.MatroskaAudioProperties
import io.github.jub0h.taglib.android.matroska.MatroskaChapter
import io.github.jub0h.taglib.android.matroska.MatroskaChapterDisplay
import io.github.jub0h.taglib.android.matroska.MatroskaChapterEdition
import io.github.jub0h.taglib.android.matroska.MatroskaCuePoint
import io.github.jub0h.taglib.android.matroska.MatroskaCueTrackPosition
import io.github.jub0h.taglib.android.matroska.MatroskaEbmlElement
import io.github.jub0h.taglib.android.matroska.MatroskaEbmlElementKind
import io.github.jub0h.taglib.android.matroska.MatroskaEbmlSnapshot
import io.github.jub0h.taglib.android.matroska.MatroskaReadStyle
import io.github.jub0h.taglib.android.matroska.MatroskaSeekHeadEntry
import io.github.jub0h.taglib.android.matroska.MatroskaSimpleTag
import io.github.jub0h.taglib.android.matroska.MatroskaTrack
import io.github.jub0h.taglib.android.matroska.MatroskaWriteStyle
import io.github.jub0h.taglib.android.mp4.Mp4Atom
import io.github.jub0h.taglib.android.mp4.Mp4AudioCodec
import io.github.jub0h.taglib.android.mp4.Mp4AudioProperties
import io.github.jub0h.taglib.android.mp4.Mp4Chapter
import io.github.jub0h.taglib.android.mp4.Mp4ChapterList
import io.github.jub0h.taglib.android.mp4.Mp4ChapterListState
import io.github.jub0h.taglib.android.mp4.Mp4ChapterSystem
import io.github.jub0h.taglib.android.mp4.Mp4CoverArt
import io.github.jub0h.taglib.android.mp4.Mp4CoverArtFormat
import io.github.jub0h.taglib.android.mp4.Mp4CoverArtValue
import io.github.jub0h.taglib.android.mp4.Mp4Item
import io.github.jub0h.taglib.android.mp4.Mp4ItemHandler
import io.github.jub0h.taglib.android.mp4.Mp4ItemValue
import io.github.jub0h.taglib.android.internal.publication.SourceFileVersion
import io.github.jub0h.taglib.android.mpeg.MpegAudioProperties
import io.github.jub0h.taglib.android.mpeg.MpegChannelConfiguration
import io.github.jub0h.taglib.android.mpeg.MpegChannelMode
import io.github.jub0h.taglib.android.mpeg.MpegVbrHeader
import io.github.jub0h.taglib.android.mpeg.MpegVersion
import io.github.jub0h.taglib.android.ogg.OggContainerInfo
import io.github.jub0h.taglib.android.ogg.OggLogicalStreamInfo
import io.github.jub0h.taglib.android.ogg.OggPageData
import io.github.jub0h.taglib.android.ogg.OggPageInfo
import io.github.jub0h.taglib.android.publication.TagWriteResult
import io.github.jub0h.taglib.android.riff.AiffAudioProperties
import io.github.jub0h.taglib.android.riff.RiffChunkInfo
import io.github.jub0h.taglib.android.riff.RiffChunkSnapshot
import io.github.jub0h.taglib.android.riff.WavAudioProperties
import io.github.jub0h.taglib.android.riff.WavBroadcastInfo
import io.github.jub0h.taglib.android.riff.WavInfoField
import io.github.jub0h.taglib.android.simpleformats.DsdiffAudioProperties
import io.github.jub0h.taglib.android.simpleformats.DsdiffChunkInfo
import io.github.jub0h.taglib.android.simpleformats.DsdiffChunkSnapshot
import io.github.jub0h.taglib.android.simpleformats.DsfAudioProperties
import io.github.jub0h.taglib.android.simpleformats.MpcAudioProperties
import io.github.jub0h.taglib.android.simpleformats.OpusAudioProperties
import io.github.jub0h.taglib.android.simpleformats.ShortenAudioProperties
import io.github.jub0h.taglib.android.simpleformats.SpeexAudioProperties
import io.github.jub0h.taglib.android.simpleformats.TtaAudioProperties
import io.github.jub0h.taglib.android.simpleformats.VorbisAudioProperties
import io.github.jub0h.taglib.android.simpleformats.WavPackAudioProperties
import io.github.jub0h.taglib.android.simpleformats.XiphCommentInfo
import io.github.jub0h.taglib.android.tracker.ItAudioProperties
import io.github.jub0h.taglib.android.tracker.ModAudioProperties
import io.github.jub0h.taglib.android.tracker.S3mAudioProperties
import io.github.jub0h.taglib.android.tracker.XmAudioProperties
import io.github.jub0h.taglib.android.toolkit.VersionNumber
import java.util.Collections
import java.util.LinkedHashMap
import java.util.LinkedHashSet

/**
 * Kotlin-facing adapter colocated with the package-private Java JNI bridge
 * and transport DTOs so it can access them without widening their visibility.
 */
internal object NativeSessionAdapter {

    public fun tagLibVersion(): VersionNumber {
        NativeBridge.ensureLoaded()
        return VersionNumber.fromCombinedVersion(NativeBridge.nativeGetTagLibVersion())
    }

    private val IMAGE_MIME_TYPE = Regex(
        "^image/[A-Za-z0-9!#$%&'*+.^_`|~-]+$",
        RegexOption.IGNORE_CASE
    )

    private val ASF_PICTURE_TYPES = setOf(
        "Other", "File Icon", "Other File Icon", "Front Cover", "Back Cover",
        "Leaflet Page", "Media", "Lead Artist", "Artist", "Conductor", "Band",
        "Composer", "Lyricist", "Recording Location", "During Recording",
        "During Performance", "Movie Screen Capture", "Coloured Fish", "Illustration",
        "Band Logo", "Publisher Logo"
    )

    public fun captureSourceFileVersion(fileDescriptor: Int): SourceFileVersion {
        require(fileDescriptor >= 0) {
            "The source file descriptor must be valid."
        }
        return translate {
            NativeBridge.ensureLoaded()
            SourceFileVersion.fromNativeArray(
                NativeBridge.nativeGetSourceFileVersion(fileDescriptor)
            )
        }
    }

    public fun lockFile(fileDescriptor: Int, nonBlocking: Boolean) {
        NativeBridge.ensureLoaded()
        val error = NativeBridge.nativeLockFile(fileDescriptor, nonBlocking)
        if (error != 0) {
            throw ErrnoException("flock", error)
        }
    }

    public fun unlockFile(fileDescriptor: Int) {
        NativeBridge.ensureLoaded()
        val error = NativeBridge.nativeUnlockFile(fileDescriptor)
        if (error != 0) {
            throw ErrnoException("flock", error)
        }
    }

    public fun open(
        sourceFileDescriptor: Int,
        workingCopyFileDescriptor: Int,
        expectedSourceVersion: SourceFileVersion?,
        options: OpenOptions
    ): Long {
        require(sourceFileDescriptor >= 0) {
            "The source file descriptor must be valid."
        }
        require(workingCopyFileDescriptor >= -1) {
            "The working-copy file descriptor must be valid or absent."
        }
        require((workingCopyFileDescriptor < 0) == (expectedSourceVersion == null)) {
            "A source-version snapshot is required exactly when a working copy is present."
        }

        return translate {
            NativeBridge.ensureLoaded()
            val limits = options.resourceLimits
            NativeBridge.nativeOpen(
                sourceFileDescriptor,
                workingCopyFileDescriptor,
                workingCopyFileDescriptor < 0,
                expectedSourceVersion?.toNativeArray(),
                limits.maxFileSizeBytes ?: 0L,
                limits.maxSingleReadBytes,
                limits.maxMetadataBytes,
                limits.maxTextFieldBytes,
                limits.maxTextFields,
                limits.maxArtworkBytes,
                limits.maxArtworkCount,
                limits.maxTotalArtworkBytes,
                limits.maxArtworkMimeBytes,
                limits.maxArtworkDescriptionBytes,
                NativeResourceBudgets(
                    limits.containerLimits.maxContainerDepth,
                    limits.containerLimits.maxContainerItemsPerLevel,
                    limits.containerLimits.maxTotalContainerItems,
                    limits.compressionLimits.maxCompressedInputBytesPerFrame,
                    limits.compressionLimits.maxExpandedBytesPerFrame,
                    limits.compressionLimits.maxCompressionRatio,
                    limits.compressionLimits.maxTotalCompressedInputBytes,
                    limits.compressionLimits.maxTotalExpandedBytes,
                    limits.compressionLimits.maxDecompressionOperations,
                    limits.scanLimits.maxScanBytes,
                    limits.scanLimits.maxScanReadOperations,
                    limits.scanLimits.maxScanSeekOperations,
                    limits.maxAttachmentBytes,
                    limits.maxAttachmentCount,
                    limits.maxTotalAttachmentBytes
                ),
                options.matroskaReadStyle.ordinal,
                options.audioPropertiesReadStyle.ordinal
            )
        }
    }

    public fun audioProperties(handle: Long): AudioProperties {
        return translate {
            val native = NativeBridge.nativeGetAudioProperties(handle)
            AudioProperties(
                durationMillis = native.durationMillis.takeIf { it >= 0L },
                bitrateKbps = native.bitrateKbps.takeIf { it >= 0 },
                sampleRateHz = native.sampleRateHz.takeIf { it >= 0 },
                channels = native.channels.takeIf { it >= 0 }
            )
        }
    }

    public fun mp4AudioProperties(handle: Long): Mp4AudioProperties? = translate {
        NativeBridge.nativeGetMp4AudioProperties(handle)?.let { native ->
            val codec = Mp4AudioCodec.values().getOrNull(native.codec)
                ?: throw IllegalStateException("TagLib returned an unknown MP4 codec enum value.")
            Mp4AudioProperties(
                durationMillis = native.durationMillis.takeIf { it > 0L },
                bitrateKbps = native.bitrateKbps.takeIf { it > 0 },
                sampleRateHz = native.sampleRateHz.takeIf { it > 0 },
                channels = native.channels.takeIf { it > 0 },
                bitsPerSample = native.bitsPerSample.takeIf { it > 0 },
                isEncrypted = native.isEncrypted,
                codec = codec,
                codecId = native.codecId.takeIf { it.isNotEmpty() }
            )
        }
    }

    public fun hasMp4Tag(handle: Long): Boolean = translate {
        NativeBridge.nativeHasMp4Tag(handle)
    }

    public fun apeFileInfo(handle: Long): ApeFileInfo? = translate {
        NativeBridge.nativeGetApeFileInfo(handle)?.let { native ->
            ApeFileInfo(
                hasApeTag = native.hasApeTag,
                hasID3v1Tag = native.hasID3v1Tag
            )
        }
    }

    public fun apeAudioProperties(handle: Long): ApeAudioProperties? = translate {
        NativeBridge.nativeGetApeAudioProperties(handle)?.let { native ->
            ApeAudioProperties(
                version = native.version,
                bitsPerSample = native.bitsPerSample,
                sampleFrames = native.sampleFrames,
                durationMillis = native.durationMillis,
                bitrateKbps = native.bitrateKbps,
                sampleRateHz = native.sampleRateHz,
                channels = native.channels
            )
        }
    }

    public fun mpcAudioProperties(handle: Long): MpcAudioProperties? = translate {
        NativeBridge.nativeGetMpcAudioProperties(handle)?.let { native ->
            MpcAudioProperties(
                mpcVersion = native.mpcVersion.takeIf { it > 0 },
                totalFrames = native.totalFrames,
                sampleFrames = native.sampleFrames.takeIf { it >= 0L },
                trackGainQ8_8 = native.trackGainQ8_8,
                trackPeakQ8_8 = native.trackPeakQ8_8,
                albumGainQ8_8 = native.albumGainQ8_8,
                albumPeakQ8_8 = native.albumPeakQ8_8
            )
        }
    }

    public fun ttaAudioProperties(handle: Long): TtaAudioProperties? = translate {
        NativeBridge.nativeGetTtaAudioProperties(handle)?.let { native ->
            TtaAudioProperties(
                ttaVersion = native.ttaVersion.takeIf { it > 0 },
                bitsPerSample = native.bitsPerSample.takeIf { it > 0 },
                sampleFrames = native.sampleFrames.takeIf { it >= 0L }
            )
        }
    }

    public fun wavPackAudioProperties(handle: Long): WavPackAudioProperties? = translate {
        NativeBridge.nativeGetWavPackAudioProperties(handle)?.let { native ->
            WavPackAudioProperties(
                version = native.version,
                bitsPerSample = native.bitsPerSample.takeIf { it > 0 },
                isLossless = native.isLossless,
                isDsd = native.isDsd,
                sampleFrames = native.sampleFrames
            )
        }
    }

    public fun matroskaAudioProperties(handle: Long): MatroskaAudioProperties? = translate {
        NativeBridge.nativeGetMatroskaAudioProperties(handle)?.let { native ->
            MatroskaAudioProperties(
                docType = native.docType.takeIf { it.isNotEmpty() },
                docTypeVersion = native.docTypeVersion.takeIf { it > 0 },
                codecName = native.codecName.takeIf { it.isNotEmpty() },
                segmentTitle = native.segmentTitle.takeIf { it.isNotEmpty() },
                bitsPerSample = native.bitsPerSample.takeIf { it > 0 }
            )
        }
    }

    public fun matroskaTracks(handle: Long, limits: ResourceLimits): List<MatroskaTrack> = translate {
        val nativeItems = NativeBridge.nativeGetMatroskaTracks(handle)
        require(nativeItems.size <= limits.containerLimits.maxTotalContainerItems &&
            nativeItems.size <= limits.containerLimits.maxContainerItemsPerLevel) {
            "Matroska track count exceeds the configured container limits."
        }
        val tracks = nativeItems.map { item ->
            val values = item.unsignedValues
            val present = item.unsignedPresent
            val doubles = item.floatingValues
            val doublesPresent = item.floatingPresent
            val strings = item.strings
            val flags = item.flags
            require(values.size == 13 && present.size == 13 && doubles.size == 2 &&
                doublesPresent.size == 2 && strings.size == 3 && flags.size == 3) {
                "The native Matroska track snapshot has an invalid field layout."
            }
            MatroskaTrack(
                trackNumber = values[0].takeIf { present[0] },
                trackUid = values[1].takeIf { present[1] },
                trackType = values[2].takeIf { present[2] },
                codecId = strings[0].takeIf { it.isNotEmpty() },
                name = strings[1].takeIf { it.isNotEmpty() },
                language = strings[2].takeIf { it.isNotEmpty() },
                enabled = flags[0], defaultTrack = flags[1], forced = flags[2],
                defaultDurationNanoseconds = values[3].takeIf { present[3] },
                codecDelayNanoseconds = values[4].takeIf { present[4] },
                seekPreRollNanoseconds = values[5].takeIf { present[5] },
                audioSamplingFrequencyHz = doubles[0].takeIf { doublesPresent[0] },
                audioOutputSamplingFrequencyHz = doubles[1].takeIf { doublesPresent[1] },
                audioChannels = values[6].takeIf { present[6] },
                audioBitDepth = values[7].takeIf { present[7] },
                videoPixelWidth = values[8].takeIf { present[8] },
                videoPixelHeight = values[9].takeIf { present[9] },
                videoDisplayWidth = values[10].takeIf { present[10] },
                videoDisplayHeight = values[11].takeIf { present[11] },
                videoDisplayUnit = values[12].takeIf { present[12] }
            )
        }
        Collections.unmodifiableList(tracks)
    }

    public fun matroskaCuePoints(handle: Long, limits: ResourceLimits): List<MatroskaCuePoint> = translate {
        val nativeItems = NativeBridge.nativeGetMatroskaCuePoints(handle)
        require(nativeItems.size <= limits.containerLimits.maxContainerItemsPerLevel &&
            nativeItems.size <= limits.containerLimits.maxTotalContainerItems) {
            "Matroska CuePoint count exceeds the configured container limits."
        }
        var totalItems = nativeItems.size.toLong()
        val points = nativeItems.map { item ->
            val positions = item.positions
            require(positions.size <= limits.containerLimits.maxContainerItemsPerLevel) {
                "Matroska CueTrackPositions count exceeds maxContainerItemsPerLevel."
            }
            totalItems += positions.size.toLong()
            require(totalItems <= limits.containerLimits.maxTotalContainerItems.toLong()) {
                "Matroska cue snapshot exceeds maxTotalContainerItems."
            }
            val converted = positions.map { position ->
                val values = position.values
                val present = position.present
                require(values.size == 6 && present.size == 6) {
                    "The native Matroska cue-position snapshot has an invalid field layout."
                }
                totalItems += position.referenceTimes.size.toLong()
                require(totalItems <= limits.containerLimits.maxTotalContainerItems.toLong()) {
                    "Matroska cue reference times exceed maxTotalContainerItems."
                }
                require(position.referenceTimes.size <= limits.containerLimits.maxContainerItemsPerLevel) {
                    "Matroska cue reference times exceed maxContainerItemsPerLevel."
                }
                MatroskaCueTrackPosition(
                    trackNumber = values[0], clusterPosition = values[1],
                    relativePosition = values[2].takeIf { present[2] },
                    blockNumber = values[3].takeIf { present[3] },
                    durationSegmentTicks = values[4].takeIf { present[4] },
                    codecStatePosition = values[5].takeIf { present[5] },
                    referenceTimes = Collections.unmodifiableList(position.referenceTimes.toList())
                )
            }
            MatroskaCuePoint(item.timeTicks, Collections.unmodifiableList(converted))
        }
        Collections.unmodifiableList(points)
    }

    public fun matroskaSeekHeadEntries(handle: Long, limits: ResourceLimits): List<MatroskaSeekHeadEntry> = translate {
        val nativeItems = NativeBridge.nativeGetMatroskaSeekHeadEntries(handle)
        require(nativeItems.size <= limits.containerLimits.maxContainerItemsPerLevel &&
            nativeItems.size <= limits.containerLimits.maxTotalContainerItems) {
            "Matroska SeekHead entry count exceeds the configured container limits."
        }
        val entries = nativeItems.map { item ->
            MatroskaSeekHeadEntry(
                elementId = item.elementId,
                relativePosition = item.relativePosition,
                absolutePosition = item.absolutePosition.takeIf { item.hasAbsolutePosition }
            )
        }
        Collections.unmodifiableList(entries)
    }

    public fun matroskaEbmlSnapshot(handle: Long, limits: ResourceLimits): MatroskaEbmlSnapshot = translate {
        val native = NativeBridge.nativeGetMatroskaEbmlSnapshot(handle)
            ?: throw IllegalStateException("The native Matroska EBML snapshot is unavailable for this format.")
        require(native.elements.size <= limits.containerLimits.maxTotalContainerItems) {
            "Matroska EBML element count exceeds maxTotalContainerItems."
        }
        val elementsPerDepth = HashMap<Int, Int>()
        val seenElements = HashSet<Pair<Long, Int>>()
        val parentStack = ArrayList<MatroskaEbmlElement>()
        val elements = native.elements.map { item ->
            require(item.depth >= 0 && item.depth <= limits.containerLimits.maxContainerDepth) {
                "A Matroska EBML element exceeds maxContainerDepth."
            }
            val depthCount = (elementsPerDepth[item.depth] ?: 0) + 1
            require(depthCount <= limits.containerLimits.maxContainerItemsPerLevel) {
                "Matroska EBML elements exceed maxContainerItemsPerLevel at depth ${item.depth}."
            }
            elementsPerDepth[item.depth] = depthCount
            require(item.offset >= 0L && item.headerSize in 2L..12L && item.dataSize >= 0L &&
                item.totalSize >= item.headerSize &&
                item.offset <= Long.MAX_VALUE - item.totalSize &&
                item.totalSize - item.headerSize == item.dataSize) {
                "A Matroska EBML element contains an invalid offset or size."
            }
            require(item.idLengthBytes in 1..4 && item.sizeLengthBytes in 1..8 &&
                item.headerSize == item.idLengthBytes.toLong() + item.sizeLengthBytes.toLong()) {
                "A Matroska EBML element contains an invalid VINT header."
            }
            require(!item.hasUnknownSize || item.payloadKind == 0) {
                "Only EBML Master elements may use an unknown size."
            }
            require(!item.binaryPayloadReadable || item.payloadKind == 4 || item.payloadKind == 5) {
                "Only binary EBML elements may expose bounded payload reads."
            }
            require(seenElements.add(item.offset to item.elementId)) {
                "The Matroska EBML snapshot contains a duplicate element descriptor."
            }
            while (parentStack.isNotEmpty() && parentStack.last().depth >= item.depth) {
                parentStack.removeAt(parentStack.lastIndex)
            }
            if (item.depth == 0) {
                require(item.parentElementId == 0) {
                    "A root EBML element cannot declare a parent element ID."
                }
            } else {
                val parent = parentStack.lastOrNull()
                require(parent != null && parent.depth == item.depth - 1 &&
                    parent.elementId == item.parentElementId &&
                    parent.payloadKind == MatroskaEbmlElementKind.MASTER &&
                    parent.offset <= Long.MAX_VALUE - parent.headerSize &&
                    item.offset >= parent.offset + parent.headerSize &&
                    item.offset <= Long.MAX_VALUE - item.totalSize &&
                    item.offset + item.totalSize <= parent.offset + parent.totalSize) {
                    "A Matroska EBML descriptor has an invalid parent or child range."
                }
            }
            val kind = MatroskaEbmlElementKind.entries.getOrElse(item.payloadKind) {
                MatroskaEbmlElementKind.OPAQUE
            }
            val element = MatroskaEbmlElement(
                elementId = item.elementId, offset = item.offset,
                headerSize = item.headerSize, dataSize = item.dataSize,
                totalSize = item.totalSize, depth = item.depth,
                parentElementId = item.parentElementId, payloadKind = kind,
                idLengthBytes = item.idLengthBytes, sizeLengthBytes = item.sizeLengthBytes,
                hasUnknownSize = item.hasUnknownSize,
                binaryPayloadReadable = item.binaryPayloadReadable,
                valueDecoded = item.valueDecoded, payloadBytesExposed = item.payloadBytesExposed,
                decodedUnsignedValue = item.unsignedValue.takeIf { item.hasUnsignedValue },
                decodedFloatingValue = item.floatingValue.takeIf { item.hasFloatingValue },
                decodedStringValue = item.stringValue.takeIf { item.hasStringValue }
            )
            if (element.payloadKind == MatroskaEbmlElementKind.MASTER) {
                parentStack.add(element)
            }
            element
        }
        require(elements.none { it.payloadBytesExposed }) {
            "The native Matroska EBML snapshot unexpectedly exposed payload bytes."
        }
        MatroskaEbmlSnapshot(Collections.unmodifiableList(elements), native.complete)
    }

    public fun readMatroskaEbmlBinaryElement(
        handle: Long,
        index: Int,
        limits: ResourceLimits
    ): ByteArray = translate {
        require(index >= 0) { "Matroska EBML element index must not be negative." }
        val result = NativeBridge.nativeReadMatroskaEbmlBinaryElement(
            handle, index, limits.maxEbmlBinaryElementBytes, limits.maxTotalEbmlBinaryBytes
        ) ?: throw IllegalStateException("The selected Matroska EBML binary element is unavailable.")
        require(result.size.toLong() <= limits.maxEbmlBinaryElementBytes) {
            "The Matroska EBML binary element exceeds maxEbmlBinaryElementBytes."
        }
        result.copyOf()
    }

    public fun matroskaSimpleTags(handle: Long, limits: ResourceLimits): List<MatroskaSimpleTag> = translate {
        val tags = NativeBridge.nativeGetMatroskaSimpleTags(handle).map(::fromNativeMatroskaSimpleTag)
        validateMatroskaSimpleTagSnapshot(tags, limits)
        Collections.unmodifiableList(tags)
    }

    public fun addMatroskaSimpleTag(
        handle: Long,
        tag: MatroskaSimpleTag,
        limits: ResourceLimits
    ): Boolean {
        validateMatroskaSimpleTagInput(tag, limits)
        if (AudioCapability.MATROSKA_SIMPLE_TAGS_WRITE !in formatInfo(handle).capabilities) {
            return false
        }
        return translate {
            NativeBridge.nativeAddMatroskaSimpleTag(handle, toNativeMatroskaSimpleTag(tag))
        }
    }

    public fun replaceMatroskaSimpleTag(
        handle: Long,
        index: Int,
        tag: MatroskaSimpleTag,
        limits: ResourceLimits
    ): Boolean {
        require(index >= 0) { "Matroska SimpleTag index must not be negative." }
        validateMatroskaSimpleTagInput(tag, limits)
        if (AudioCapability.MATROSKA_SIMPLE_TAGS_WRITE !in formatInfo(handle).capabilities) {
            return false
        }
        return translate {
            NativeBridge.nativeReplaceMatroskaSimpleTag(
                handle, index, toNativeMatroskaSimpleTag(tag)
            )
        }
    }

    public fun removeMatroskaSimpleTag(handle: Long, index: Int): Boolean {
        require(index >= 0) { "Matroska SimpleTag index must not be negative." }
        if (AudioCapability.MATROSKA_SIMPLE_TAGS_WRITE !in formatInfo(handle).capabilities) {
            return false
        }
        return translate { NativeBridge.nativeRemoveMatroskaSimpleTag(handle, index) }
    }

    public fun removeAllMatroskaSimpleTags(handle: Long): Boolean {
        if (AudioCapability.MATROSKA_SIMPLE_TAGS_WRITE !in formatInfo(handle).capabilities) {
            return false
        }
        return translate { NativeBridge.nativeRemoveAllMatroskaSimpleTags(handle) }
    }

    public fun matroskaChapterEditions(
        handle: Long,
        limits: ResourceLimits
    ): List<MatroskaChapterEdition> = translate {
        val editions = NativeBridge.nativeGetMatroskaChapterEditions(handle)
            .map(::fromNativeMatroskaChapterEdition)
        validateMatroskaChapterEditionsInput(editions, limits, forWrite = false)
        Collections.unmodifiableList(editions)
    }

    public fun setMatroskaChapterEditions(
        handle: Long,
        editions: List<MatroskaChapterEdition>,
        limits: ResourceLimits
    ): Boolean {
        validateMatroskaChapterEditionsInput(editions, limits, forWrite = true)
        if (AudioCapability.CHAPTERS_WRITE !in formatInfo(handle).capabilities) {
            return false
        }
        return translate {
            NativeBridge.nativeSetMatroskaChapterEditions(
                handle, editions.map(::toNativeMatroskaChapterEdition).toTypedArray()
            )
        }
    }


    public fun matroskaAttachments(handle: Long, limits: ResourceLimits): List<MatroskaAttachment> =
        translate {
            val nativeItems = NativeBridge.nativeGetMatroskaAttachments(handle)
            require(nativeItems.size <= limits.maxAttachmentCount) {
                "The native Matroska attachment count exceeds maxAttachmentCount."
            }
            var totalBytes = 0L
            val result = nativeItems.mapIndexed { index, native ->
                require(native.index == index) { "Native Matroska attachment indexes are not contiguous." }
                require(native.sizeBytes >= 0L) { "A native Matroska attachment has a negative size." }
                require(native.fileName.toByteArray(Charsets.UTF_8).size <= limits.maxTextFieldBytes &&
                    native.mediaType.toByteArray(Charsets.UTF_8).size <= limits.maxTextFieldBytes &&
                    (native.description?.toByteArray(Charsets.UTF_8)?.size ?: 0) <= limits.maxTextFieldBytes) {
                    "Native Matroska attachment metadata exceeds maxTextFieldBytes."
                }
                require(native.sizeBytes <= limits.maxTotalAttachmentBytes - totalBytes) {
                    "Native Matroska attachment payloads exceed maxTotalAttachmentBytes."
                }
                totalBytes += native.sizeBytes
                MatroskaAttachment(
                    index = native.index,
                    fileName = native.fileName,
                    mediaType = native.mediaType,
                    description = native.description?.takeIf { it.isNotEmpty() },
                    uid = native.uid,
                    sizeBytes = native.sizeBytes
                )
            }
            Collections.unmodifiableList(result)
        }

    public fun readMatroskaAttachment(
        handle: Long,
        index: Int,
        limits: ResourceLimits
    ): ByteArray {
        require(index >= 0) { "Matroska attachment index must not be negative." }
        val metadata = matroskaAttachments(handle, limits).getOrNull(index)
            ?: throw IndexOutOfBoundsException("No Matroska attachment exists at index $index.")
        require(metadata.sizeBytes <= limits.maxAttachmentBytes &&
            metadata.sizeBytes <= limits.maxSingleReadBytes.toLong()) {
            "The selected Matroska attachment exceeds the configured single-read limits."
        }
        return translate {
            val payload = NativeBridge.nativeReadMatroskaAttachment(handle, index)
                ?: throw IllegalStateException("TagLib returned no data for the selected attachment.")
            require(payload.size.toLong() == metadata.sizeBytes) {
                "The selected Matroska attachment payload size does not match its metadata snapshot."
            }
            payload.copyOf()
        }
    }

    public fun addMatroskaAttachment(
        handle: Long,
        attachment: MatroskaAttachmentInput,
        limits: ResourceLimits
    ): Boolean {
        val payload = validateMatroskaAttachmentInput(attachment, limits)
        val capabilities = formatInfo(handle).capabilities
        if (AudioCapability.MATROSKA_ATTACHMENTS_CREATE !in capabilities ||
            AudioCapability.MATROSKA_ATTACHMENTS_WRITE !in capabilities) return false
        val current = matroskaAttachments(handle, limits)
        require(current.size < limits.maxAttachmentCount) {
            "Adding this attachment would exceed maxAttachmentCount."
        }
        val currentBytes = current.sumOf { it.sizeBytes }
        require(payload.size.toLong() <= limits.maxTotalAttachmentBytes - currentBytes) {
            "Adding this attachment would exceed maxTotalAttachmentBytes."
        }
        return translate {
            NativeBridge.nativeAddMatroskaAttachment(
                handle, attachment.fileName, attachment.mediaType,
                attachment.description, attachment.uid, payload
            )
        }
    }

    public fun replaceMatroskaAttachment(
        handle: Long,
        index: Int,
        attachment: MatroskaAttachmentInput,
        limits: ResourceLimits
    ): Boolean {
        require(index >= 0) { "Matroska attachment index must not be negative." }
        val payload = validateMatroskaAttachmentInput(attachment, limits)
        val capabilities = formatInfo(handle).capabilities
        if (AudioCapability.MATROSKA_ATTACHMENTS_WRITE !in capabilities) return false
        val current = matroskaAttachments(handle, limits)
        val previous = current.getOrNull(index) ?: return false
        val retainedBytes = current.sumOf { it.sizeBytes } - previous.sizeBytes
        require(payload.size.toLong() <= limits.maxTotalAttachmentBytes - retainedBytes) {
            "Replacing this attachment would exceed maxTotalAttachmentBytes."
        }
        return translate {
            NativeBridge.nativeReplaceMatroskaAttachment(
                handle, index, attachment.fileName, attachment.mediaType,
                attachment.description, attachment.uid, payload
            )
        }
    }

    public fun removeMatroskaAttachment(handle: Long, index: Int): Boolean {
        require(index >= 0) { "Matroska attachment index must not be negative." }
        if (AudioCapability.MATROSKA_ATTACHMENTS_REMOVE !in formatInfo(handle).capabilities) return false
        return translate { NativeBridge.nativeRemoveMatroskaAttachment(handle, index) }
    }

    public fun removeAllMatroskaAttachments(handle: Long): Boolean {
        if (AudioCapability.MATROSKA_ATTACHMENTS_REMOVE !in formatInfo(handle).capabilities) return false
        return translate { NativeBridge.nativeRemoveAllMatroskaAttachments(handle) }
    }

    internal fun validateMatroskaAttachmentInput(
        attachment: MatroskaAttachmentInput,
        limits: ResourceLimits
    ): ByteArray {
        fun validateText(value: String?, field: String, required: Boolean) {
            if (required) require(!value.isNullOrBlank()) { "Matroska attachment $field must not be blank." }
            if (value == null) return
            require('\u0000' !in value) { "Matroska attachment $field must not contain NUL." }
            require(value.toByteArray(Charsets.UTF_8).size <= limits.maxTextFieldBytes) {
                "Matroska attachment $field exceeds maxTextFieldBytes."
            }
        }
        validateText(attachment.fileName, "file name", true)
        validateText(attachment.mediaType, "MIME type", true)
        validateText(attachment.description, "description", false)
        val payload = attachment.copyData()
        val size = payload.size.toLong()
        require(size in 1L..limits.maxAttachmentBytes) {
            "Matroska attachment data must be non-empty and within maxAttachmentBytes."
        }
        return payload
    }

    public fun shortenAudioProperties(handle: Long): ShortenAudioProperties? = translate {
        NativeBridge.nativeGetShortenAudioProperties(handle)?.let { native ->
            require(native.sampleFrames >= -1L) {
                "The native Shorten sample-frame count is invalid."
            }
            ShortenAudioProperties(
                shortenVersion = native.shortenVersion,
                fileType = native.fileType,
                bitsPerSample = native.bitsPerSample,
                sampleFrames = native.sampleFrames.takeIf { it >= 0L }
            )
        }
    }

    public fun modAudioProperties(handle: Long): ModAudioProperties? = translate {
        NativeBridge.nativeGetModAudioProperties(handle)?.let { native ->
            ModAudioProperties(
                instrumentCount = native.instrumentCount,
                lengthInPatterns = native.lengthInPatterns
            )
        }
    }

    public fun itAudioProperties(handle: Long): ItAudioProperties? = translate {
        NativeBridge.nativeGetItAudioProperties(handle)?.let { native ->
            ItAudioProperties(
                lengthInPatterns = native.lengthInPatterns,
                stereo = native.stereo,
                instrumentCount = native.instrumentCount,
                sampleCount = native.sampleCount,
                patternCount = native.patternCount,
                version = native.version,
                compatibleVersion = native.compatibleVersion,
                flags = native.flags,
                special = native.special,
                globalVolume = native.globalVolume,
                mixVolume = native.mixVolume,
                tempo = native.tempo,
                bpmSpeed = native.bpmSpeed,
                panningSeparation = native.panningSeparation,
                pitchWheelDepth = native.pitchWheelDepth
            )
        }
    }

    public fun s3mAudioProperties(handle: Long): S3mAudioProperties? = translate {
        NativeBridge.nativeGetS3mAudioProperties(handle)?.let { native ->
            S3mAudioProperties(
                lengthInPatterns = native.lengthInPatterns,
                stereo = native.stereo,
                sampleCount = native.sampleCount,
                patternCount = native.patternCount,
                flags = native.flags,
                trackerVersion = native.trackerVersion,
                fileFormatVersion = native.fileFormatVersion,
                globalVolume = native.globalVolume,
                masterVolume = native.masterVolume,
                tempo = native.tempo,
                bpmSpeed = native.bpmSpeed
            )
        }
    }

    public fun xmAudioProperties(handle: Long): XmAudioProperties? = translate {
        NativeBridge.nativeGetXmAudioProperties(handle)?.let { native ->
            XmAudioProperties(
                lengthInPatterns = native.lengthInPatterns,
                version = native.version,
                restartPosition = native.restartPosition,
                patternCount = native.patternCount,
                instrumentCount = native.instrumentCount,
                sampleCount = native.sampleCount,
                flags = native.flags,
                tempo = native.tempo,
                bpmSpeed = native.bpmSpeed
            )
        }
    }

    public fun asfAudioProperties(handle: Long): AsfAudioProperties? = translate {
        NativeBridge.nativeGetAsfAudioProperties(handle)?.let { native ->
            val codec = AsfAudioCodec.values().getOrNull(native.codec)
                ?: AsfAudioCodec.UNKNOWN
            AsfAudioProperties(
                bitsPerSample = native.bitsPerSample.takeIf { it > 0 },
                codec = codec,
                codecName = native.codecName.takeIf { it.isNotEmpty() },
                codecDescription = native.codecDescription.takeIf { it.isNotEmpty() },
                isEncrypted = native.isEncrypted
            )
        }
    }

    public fun aiffAudioProperties(handle: Long): AiffAudioProperties? = translate {
        NativeBridge.nativeGetAiffAudioProperties(handle)?.let { native ->
            require(native.compressionType.isEmpty() || native.compressionType.size == 4) {
                "TagLib returned an invalid AIFF compression identifier."
            }
            AiffAudioProperties(
                bitsPerSample = native.bitsPerSample.takeIf { it > 0 },
                sampleFrames = native.sampleFrames.takeIf { it >= 0L },
                isAiffC = native.isAiffC,
                compressionType = native.compressionType,
                compressionName = native.compressionName
            )
        }
    }

    public fun wavAudioProperties(handle: Long): WavAudioProperties? = translate {
        NativeBridge.nativeGetWavAudioProperties(handle)?.let { native ->
            require(native.bitsPerSample == -1 || native.bitsPerSample > 0) {
                "The native WAVE bit depth is invalid."
            }
            require(native.sampleFrames >= 0L) {
                "The native WAVE sample-frame count is invalid."
            }
            WavAudioProperties(
                formatId = native.formatId,
                bitsPerSample = native.bitsPerSample.takeIf { it > 0 },
                sampleFrames = native.sampleFrames
            )
        }
    }

    public fun dsdiffAudioProperties(handle: Long): DsdiffAudioProperties? = translate {
        NativeBridge.nativeGetDsdiffAudioProperties(handle)?.let { native ->
            require(native.bitsPerSample >= -1 && native.sampleCount >= -1L) {
                "The native DSDIFF audio-properties snapshot contains invalid values."
            }
            DsdiffAudioProperties(
                bitsPerSample = native.bitsPerSample.takeIf { it > 0 },
                sampleCount = native.sampleCount.takeIf { it >= 0L }
            )
        }
    }

    public fun dsdiffChunkSnapshot(handle: Long, limits: ResourceLimits): DsdiffChunkSnapshot? = translate {
        val native = NativeBridge.nativeGetDsdiffChunkSnapshot(handle) ?: return@translate null
        val maximumTotal = limits.containerLimits.maxTotalContainerItems
        val maximumPerLevel = limits.containerLimits.maxContainerItemsPerLevel
        require(native.totalChunkCount == native.chunks.size
            && native.chunks.size <= maximumTotal) {
            "The native DSDIFF chunk snapshot exceeds the configured total-item budget or has an inconsistent count."
        }
        val countsByParent = HashMap<Int?, Int>()
        val chunks = native.chunks.mapIndexed { expectedIndex, chunk ->
            val parent = chunk.parentIndex.takeIf { it >= 0 }
            require(chunk.index == expectedIndex && chunk.id.length == 4
                && chunk.id.all { it.code in 32..126 }
                && chunk.dataSize >= 0L && chunk.offset >= 0L
                && chunk.dataSize <= Long.MAX_VALUE - chunk.offset
                && chunk.paddingSize in 0..1
                && chunk.parentIndex >= -1
                && (parent == null || parent < expectedIndex)) {
                "The native DSDIFF chunk snapshot contains invalid identifiers, indexes, offsets, or sizes."
            }
            if (parent != null) {
                val parentRecord = native.chunks[parent]
                require(parentRecord.container && parentRecord.parentIndex == -1) {
                    "The native DSDIFF chunk snapshot contains an invalid parent reference."
                }
            }
            val levelCount = (countsByParent[parent] ?: 0) + 1
            require(levelCount <= maximumPerLevel) {
                "The DSDIFF chunk snapshot exceeds the configured per-level item budget."
            }
            countsByParent[parent] = levelCount
            DsdiffChunkInfo(
                index = chunk.index,
                parentIndex = parent,
                id = chunk.id,
                dataSize = chunk.dataSize,
                offset = chunk.offset,
                paddingSize = chunk.paddingSize,
                isKnown = chunk.known,
                isContainer = chunk.container
            )
        }
        DsdiffChunkSnapshot(chunks, native.totalChunkCount)
    }

    public fun readDsdiffChunkData(handle: Long, index: Int, limits: ResourceLimits): ByteArray = translate {
        require(index >= 0) { "The DSDIFF chunk index must not be negative." }
        NativeBridge.nativeReadDsdiffChunkData(handle, index).also { bytes ->
            require(bytes.size.toLong() <= limits.maxMetadataBytes
                && bytes.size <= limits.maxSingleReadBytes) {
                "The DSDIFF chunk payload exceeds the configured metadata or single-read budget."
            }
        }
    }

    public fun dsfAudioProperties(handle: Long): DsfAudioProperties? = translate {
        NativeBridge.nativeGetDsfAudioProperties(handle)?.let { native ->
            DsfAudioProperties(
                formatVersion = native.formatVersion.takeIf { it >= 0 },
                formatId = native.formatId.takeIf { it >= 0 },
                channelType = native.channelType.takeIf { it >= 0 },
                bitsPerSample = native.bitsPerSample.takeIf { it >= 0 },
                sampleCount = native.sampleCount.takeIf { it >= 0L },
                blockSizePerChannel = native.blockSizePerChannel.takeIf { it >= 0 }
            )
        }
    }

    public fun decodeFlacPicture(payload: ByteArray): FlacMetadataBlock.Picture = translate {
        NativeBridge.ensureLoaded()
        val native = NativeBridge.nativeParseFlacPicture(payload)
        require(native.typeCode == FlacMetadataBlock.PICTURE_BLOCK_TYPE) {
            "TagLib returned an unexpected FLAC metadata block type."
        }
        FlacMetadataBlock.Picture(
            pictureType = native.pictureType,
            mimeType = native.mimeType,
            description = native.description,
            width = native.width,
            height = native.height,
            colorDepth = native.colorDepth,
            numberOfColors = native.numberOfColors,
            data = native.data,
            payloadLength = native.payloadLength
        )
    }

    public fun renderFlacPicture(
        pictureType: Int,
        mimeType: String,
        description: String,
        width: Int,
        height: Int,
        colorDepth: Int,
        numberOfColors: Int,
        data: ByteArray
    ): ByteArray = translate {
        NativeBridge.ensureLoaded()
        NativeBridge.nativeRenderFlacPicture(
            pictureType, mimeType, description, width, height, colorDepth,
            numberOfColors, data
        )
    }

    public fun renderFlacUnknown(typeCode: Int, payload: ByteArray): ByteArray = translate {
        NativeBridge.ensureLoaded()
        NativeBridge.nativeRenderFlacUnknown(typeCode, payload)
    }

    public fun oggContainerInfo(handle: Long): OggContainerInfo? =
        translate {
            val native = NativeBridge.nativeGetOggContainerInfo(handle)
                ?: return@translate null
            val pages = native.pages.map { page ->
                OggPageInfo(
                    fileOffset = page.fileOffset,
                    pageSizeBytes = page.pageSizeBytes,
                    headerSizeBytes = page.headerSizeBytes,
                    dataSizeBytes = page.dataSizeBytes,
                    streamSerialNumber = page.streamSerialNumber,
                    pageSequenceNumber = page.pageSequenceNumber,
                    absoluteGranularPosition = page.absoluteGranularPosition,
                    firstPacketContinued = page.firstPacketContinued,
                    lastPacketCompleted = page.lastPacketCompleted,
                    firstPageOfStream = page.firstPageOfStream,
                    lastPageOfStream = page.lastPageOfStream,
                    packetFragmentSizes = Collections.unmodifiableList(
                        page.packetFragmentSizes.toList()
                    )
                )
            }
            val streams = native.logicalStreams.map { stream ->
                OggLogicalStreamInfo(
                    serialNumber = stream.serialNumber,
                    pageCount = stream.pageCount,
                    firstPageSequenceNumber = stream.firstPageSequenceNumber,
                    lastPageSequenceNumber = stream.lastPageSequenceNumber,
                    firstGranulePosition = stream.firstGranulePosition,
                    lastGranulePosition = stream.lastGranulePosition,
                    hasBeginningOfStream = stream.hasBeginningOfStream,
                    hasEndOfStream = stream.hasEndOfStream
                )
            }
            OggContainerInfo(
                pages = Collections.unmodifiableList(pages),
                logicalStreams = Collections.unmodifiableList(streams)
            )
        }

    public fun readOggPage(handle: Long, index: Int): OggPageData? =
        translate {
            require(index >= 0) { "Ogg page index must not be negative." }
            val native = NativeBridge.nativeReadOggPage(handle, index)
                ?: return@translate null
            val page = native.info
            val info = OggPageInfo(
                fileOffset = page.fileOffset,
                pageSizeBytes = page.pageSizeBytes,
                headerSizeBytes = page.headerSizeBytes,
                dataSizeBytes = page.dataSizeBytes,
                streamSerialNumber = page.streamSerialNumber,
                pageSequenceNumber = page.pageSequenceNumber,
                absoluteGranularPosition = page.absoluteGranularPosition,
                firstPacketContinued = page.firstPacketContinued,
                lastPacketCompleted = page.lastPacketCompleted,
                firstPageOfStream = page.firstPageOfStream,
                lastPageOfStream = page.lastPageOfStream,
                packetFragmentSizes = Collections.unmodifiableList(
                    page.packetFragmentSizes.toList()
                )
            )
            OggPageData(info, native.data)
        }

    public fun flacAudioProperties(handle: Long): FlacAudioProperties? = translate {
        val native = NativeBridge.nativeGetFlacAudioProperties(handle) ?: return@translate null
        FlacAudioProperties(
            bitsPerSample = native.bitsPerSample,
            sampleFrames = native.sampleFrames,
            signature = native.signature
        )
    }

    public fun vorbisAudioProperties(handle: Long): VorbisAudioProperties? = translate {
        NativeBridge.nativeGetVorbisAudioProperties(handle)?.let { native ->
            VorbisAudioProperties(
                vorbisVersion = native.vorbisVersion,
                bitrateMaximum = native.bitrateMaximum,
                bitrateNominal = native.bitrateNominal,
                bitrateMinimum = native.bitrateMinimum
            )
        }
    }

    public fun opusAudioProperties(handle: Long): OpusAudioProperties? = translate {
        NativeBridge.nativeGetOpusAudioProperties(handle)?.let { native ->
            OpusAudioProperties(
                opusVersion = native.opusVersion,
                inputSampleRate = native.inputSampleRate,
                outputGain = native.outputGain
            )
        }
    }

    public fun speexAudioProperties(handle: Long): SpeexAudioProperties? = translate {
        NativeBridge.nativeGetSpeexAudioProperties(handle)?.let { native ->
            SpeexAudioProperties(
                speexVersion = native.speexVersion,
                bitrateNominal = native.bitrateNominal
            )
        }
    }

    public fun oggFlacAudioProperties(handle: Long): FlacAudioProperties? = translate {
        val native = NativeBridge.nativeGetOggFlacAudioProperties(handle)
            ?: return@translate null
        FlacAudioProperties(
            bitsPerSample = native.bitsPerSample,
            sampleFrames = native.sampleFrames,
            signature = native.signature
        )
    }

    public fun flacMetadataInfo(handle: Long): FlacMetadataInfo? = translate {
        NativeBridge.nativeGetFlacMetadataInfo(handle)?.let { native ->
            FlacMetadataInfo(
                hasID3v1Tag = native.hasID3v1Tag,
                hasID3v2Tag = native.hasID3v2Tag,
                hasXiphComment = native.hasXiphComment,
                hasIXMLData = native.hasIXMLData,
                hasBEXTData = native.hasBEXTData
            )
        }
    }

    public fun flacIXMLData(handle: Long): String? = translate {
        NativeBridge.nativeGetFlacIXMLData(handle)?.takeIf { it.isNotEmpty() }
    }

    internal fun validateFlacIXMLDataInput(value: String?, limits: ResourceLimits) {
        if (value == null) return
        val size = value.toByteArray(Charsets.UTF_8).size.toLong()
        require(size <= limits.maxTextFieldBytes.toLong()) {
            "FLAC iXML data exceeds maxTextFieldBytes."
        }
        require(size <= limits.maxMetadataBytes) {
            "FLAC iXML data exceeds maxMetadataBytes."
        }
    }

    internal fun validateFlacBextDataInput(value: ByteArray?, limits: ResourceLimits) {
        if (value == null) return
        require(value.size.toLong() <= limits.maxMetadataBytes) {
            "FLAC BEXT data exceeds maxMetadataBytes."
        }
        require(value.size.toLong() <= 0x00FF_FFFFL - 12L) {
            "FLAC BEXT data exceeds the FLAC APPLICATION block limit."
        }
    }

    public fun setFlacIXMLData(handle: Long, value: String?) {
        translate { NativeBridge.nativeSetFlacIXMLData(handle, value) }
    }

    public fun flacBextData(handle: Long): ByteArray? = translate {
        NativeBridge.nativeGetFlacBextData(handle)?.takeIf { it.isNotEmpty() }?.copyOf()
    }

    public fun setFlacBextData(handle: Long, value: ByteArray?) {
        translate { NativeBridge.nativeSetFlacBextData(handle, value) }
    }

    public fun mpegAudioProperties(handle: Long): MpegAudioProperties? = translate {
        val native = NativeBridge.nativeGetMpegAudioProperties(handle) ?: return@translate null
        val v = native.values
        fun optional(index: Int): Int? = v[index].takeIf { it >= 0L }?.toInt()
        val vbr = when (v[16].toInt()) {
            1 -> MpegVbrHeader.Type.XING
            2 -> MpegVbrHeader.Type.VBRI
            else -> null
        }?.let { type ->
            val frames = v[17].takeIf { it >= 0L }
            val size = v[18].takeIf { it >= 0L }
            if (frames != null && size != null) MpegVbrHeader(type, frames, size) else null
        }
        MpegAudioProperties(
            durationMillis = native.durationMillis.takeIf { it > 0L },
            bitrateKbps = optional(0),
            sampleRateHz = optional(1),
            channels = optional(2),
            version = when (v[3].toInt()) { 0 -> MpegVersion.MPEG_1; 1 -> MpegVersion.MPEG_2; 2 -> MpegVersion.MPEG_2_5; 3 -> MpegVersion.MPEG_4; else -> null },
            layer = optional(4),
            protectionEnabled = v[5].takeIf { it >= 0L }?.let { it != 0L },
            channelMode = when (v[6].toInt()) { 0 -> MpegChannelMode.STEREO; 1 -> MpegChannelMode.JOINT_STEREO; 2 -> MpegChannelMode.DUAL_CHANNEL; 3 -> MpegChannelMode.SINGLE_CHANNEL; else -> null },
            channelConfiguration = MpegChannelConfiguration.values().getOrNull(v[7].toInt()),
            isADTS = v[8].takeIf { it >= 0L }?.let { it != 0L },
            isCopyrighted = v[9].takeIf { it >= 0L }?.let { it != 0L },
            isOriginal = v[10].takeIf { it >= 0L }?.let { it != 0L },
            frameBitrateKbps = optional(11),
            frameSampleRateHz = optional(12),
            isPadded = v[13].takeIf { it >= 0L }?.let { it != 0L },
            frameLengthBytes = optional(14),
            samplesPerFrame = optional(15),
            vbrHeader = vbr
        )
    }

    public fun xiphCommentInfo(handle: Long): XiphCommentInfo? = translate {
        val native = NativeBridge.nativeGetXiphCommentInfo(handle)
            ?: return@translate null
        require(native.fieldCount >= 0L) {
            "The native XiphComment field count is invalid."
        }
        XiphCommentInfo(
            vendorId = native.vendorId,
            fieldCount = native.fieldCount
        )
    }

    public fun formatInfo(handle: Long): AudioFormatInfo {
        return translate {
            val native = NativeBridge.nativeGetFormatInfo(handle)
            AudioFormatInfo.fromNative(
                format = AudioFormat.valueOf(native.formatName),
                mimeType = native.mimeType,
                formatCapabilities = native.formatCapabilityNames
                    .mapTo(LinkedHashSet()) { AudioCapability.valueOf(it) },
                sessionCapabilities = native.sessionCapabilityNames
                    .mapTo(LinkedHashSet()) { AudioCapability.valueOf(it) },
                writerCapabilities = native.writerCapabilityNames
                    .mapTo(LinkedHashSet()) { AudioCapability.valueOf(it) },
                hasWritableSession = native.sessionWritable,
                presentTagTypes = native.presentTagTypeNames
                    .mapTo(LinkedHashSet()) { AudioTagType.valueOf(it) },
                availableTagTypes = native.availableTagTypeNames
                    .mapTo(LinkedHashSet()) { AudioTagType.valueOf(it) },
                strippableTagTypes = native.strippableTagTypeNames
                    .mapTo(LinkedHashSet()) { AudioTagType.valueOf(it) },
                presentStructures = native.presentStructureNames
                    .mapTo(LinkedHashSet()) { AudioFileStructure.valueOf(it) },
                limitations = native.limitationNames
                    .mapTo(LinkedHashSet()) { AudioFormatLimitation.valueOf(it) }
            )
        }
    }

    /** Reads selected common properties and optional closed-catalog snapshots in one JNI call. */
    public fun readBatch(
        handle: Long,
        propertyKeys: List<String>,
        includeAudioProperties: Boolean,
        includeArtworkInfo: Boolean,
        includeFormatInfo: Boolean
    ): BatchReadResult = translate {
        val native = NativeBridge.nativeReadBatch(
            handle,
            propertyKeys.toTypedArray(),
            includeAudioProperties,
            includeArtworkInfo,
            includeFormatInfo
        )

        val properties = LinkedHashMap<String, List<String>>(native.properties.propertyKeys.size)
        native.properties.propertyKeys.indices.forEach { index ->
            properties[native.properties.propertyKeys[index]] =
                native.properties.propertyValues[index].asList()
        }

        val audioProperties = native.audioProperties?.let { item ->
            AudioProperties(
                durationMillis = item.durationMillis.takeIf { it >= 0L },
                bitrateKbps = item.bitrateKbps.takeIf { it >= 0 },
                sampleRateHz = item.sampleRateHz.takeIf { it >= 0 },
                channels = item.channels.takeIf { it >= 0 }
            )
        }

        val artworkInfo = native.artworkInfo?.map { item ->
            ArtworkInfo(
                index = item.index,
                sizeBytes = item.sizeBytes,
                mimeType = item.mimeType,
                description = item.description,
                type = PictureType.fromNative(item.pictureType),
                nativeType = item.pictureType,
                width = item.width.takeIf { it > 0 },
                height = item.height.takeIf { it > 0 },
                colorDepth = item.colorDepth.takeIf { it > 0 },
                numberOfColors = item.numberOfColors.takeIf { it > 0 }
            )
        }

        val formatInfo = native.formatInfo?.let { item ->
            AudioFormatInfo.fromNative(
                format = AudioFormat.valueOf(item.formatName),
                mimeType = item.mimeType,
                formatCapabilities = item.formatCapabilityNames
                    .mapTo(LinkedHashSet()) { AudioCapability.valueOf(it) },
                sessionCapabilities = item.sessionCapabilityNames
                    .mapTo(LinkedHashSet()) { AudioCapability.valueOf(it) },
                writerCapabilities = item.writerCapabilityNames
                    .mapTo(LinkedHashSet()) { AudioCapability.valueOf(it) },
                hasWritableSession = item.sessionWritable,
                presentTagTypes = item.presentTagTypeNames
                    .mapTo(LinkedHashSet()) { AudioTagType.valueOf(it) },
                availableTagTypes = item.availableTagTypeNames
                    .mapTo(LinkedHashSet()) { AudioTagType.valueOf(it) },
                strippableTagTypes = item.strippableTagTypeNames
                    .mapTo(LinkedHashSet()) { AudioTagType.valueOf(it) },
                presentStructures = item.presentStructureNames
                    .mapTo(LinkedHashSet()) { AudioFileStructure.valueOf(it) },
                limitations = item.limitationNames
                    .mapTo(LinkedHashSet()) { AudioFormatLimitation.valueOf(it) }
            )
        }

        BatchReadResult(
            properties = properties,
            audioProperties = audioProperties,
            artworkInfo = artworkInfo,
            formatInfo = formatInfo
        )
    }

    public fun tagSnapshot(handle: Long): TagMetadataSnapshot {
        return translate {
            val native = NativeBridge.nativeGetTagSnapshot(handle)
            val properties = LinkedHashMap<String, List<String>>(
                native.propertyKeys.size
            )

            native.propertyKeys.indices.forEach { index ->
                properties[native.propertyKeys[index]] = Collections.unmodifiableList(
                    native.propertyValues[index].toList()
                )
            }

            TagMetadataSnapshot(
                properties = Collections.unmodifiableMap(properties),
                unsupportedData = Collections.unmodifiableList(
                    native.unsupportedData.toList()
                )
            )
        }
    }

    public fun tagSnapshots(handle: Long): List<AudioTagSnapshot> =
        translate {
            Collections.unmodifiableList(
                NativeBridge.nativeGetTagFamilySnapshots(handle).map { native ->
                    val properties = LinkedHashMap<String, List<String>>(native.propertyKeys.size)
                    native.propertyKeys.indices.forEach { index ->
                        properties[native.propertyKeys[index]] =
                            Collections.unmodifiableList(native.propertyValues[index].toList())
                    }
                    AudioTagSnapshot(
                        type = AudioTagType.valueOf(native.typeName),
                        properties = Collections.unmodifiableMap(properties),
                        unsupportedData = Collections.unmodifiableList(native.unsupportedData.toList()),
                        complexPropertyKeys = Collections.unmodifiableList(native.complexPropertyKeys.toList()),
                        presentInSource = native.presentInSource
                    )
                }
            )
        }

    public fun hasTag(handle: Long, type: AudioTagType): Boolean = translate {
        NativeBridge.nativeHasTag(handle, type.name)
    }

    public fun createTag(handle: Long, type: AudioTagType) {
        translate { NativeBridge.nativeCreateTag(handle, type.name) }
    }

    public fun stripTag(handle: Long, type: AudioTagType) {
        translate { NativeBridge.nativeStripTag(handle, type.name) }
    }

    public fun id3v1TagInfo(handle: Long): IntArray? = translate {
        NativeBridge.nativeGetId3v1TagInfo(handle)
    }

    public fun id3v2TagInfo(handle: Long): Id3v2TagInfo? = translate {
        NativeBridge.nativeGetId3v2TagInfo(handle)?.let { native ->
            Id3v2TagInfo(
                majorVersion = native.majorVersion,
                revisionNumber = native.revisionNumber,
                unsynchronisation = native.unsynchronisation,
                hasExtendedHeader = native.hasExtendedHeader,
                extendedHeaderSizeBytes = native.extendedHeaderSizeBytes
                    .takeIf { native.hasExtendedHeader && it >= 0 }
                    ?.toLong(),
                experimentalIndicator = native.experimentalIndicator,
                footerPresent = native.footerPresent,
                tagSizeBytes = native.tagSizeBytes,
                completeTagSizeBytes = native.completeTagSizeBytes,
                paddingBytes = native.paddingBytes.takeIf { it >= 0 },
                frameIds = native.frameIdsInOrder.toList()
            )
        }
    }

    public fun id3v2Frames(handle: Long): List<Id3v2FrameInfo> = translate {
        Collections.unmodifiableList(NativeBridge.nativeGetId3v2Frames(handle).map { native ->
            Id3v2FrameInfo(
                index = native.index,
                frameId = native.frameId,
                dataSizeBytes = native.dataSizeBytes,
                headerSizeBytes = native.headerSizeBytes,
                readOnly = native.readOnly,
                tagAlterPreservation = native.tagAlterPreservation,
                fileAlterPreservation = native.fileAlterPreservation,
                groupingIdentity = native.groupingIdentity,
                compression = native.compression,
                encryption = native.encryption,
                unsynchronisation = native.unsynchronisation,
                dataLengthIndicator = native.dataLengthIndicator,
                frameData = native.frameData
            )
        })
    }

    public fun apeItems(handle: Long, limits: ResourceLimits): List<ApeItem> = translate {
        val items = NativeBridge.nativeGetApeItems(handle).map(::fromNativeApeItem)
        validateApeSnapshot(items, limits)
        Collections.unmodifiableList(items)
    }

    public fun apeItem(handle: Long, key: String, limits: ResourceLimits): ApeItem? {
        validateApeKeyInput(key, limits)
        return translate {
            NativeBridge.nativeGetApeItem(handle, key)?.let(::fromNativeApeItem)?.also {
                validateApeSnapshot(listOf(it), limits)
            }
        }
    }

    public fun apeTagInfo(handle: Long): ApeTagInfo? = translate {
        NativeBridge.nativeGetApeTagInfo(handle)?.let { native ->
            ApeTagInfo(
                presentInSource = native.presentInSource,
                footerVersion = native.footerVersion.takeIf { it >= 0 },
                headerPresent = native.headerPresent.takeIf { it >= 0 }?.let { it != 0 },
                footerPresent = native.footerPresent.takeIf { it >= 0 }?.let { it != 0 },
                declaredItemCount = native.declaredItemCount.takeIf { it >= 0 },
                parsedItemCount = native.parsedItemCount,
                tagSizeBytes = native.tagSizeBytes.takeIf { it >= 0L },
                completeTagSizeBytes = native.completeTagSizeBytes.takeIf { it >= 0L }
            )
        }
    }

    public fun setApeItem(handle: Long, item: ApeItem, limits: ResourceLimits) {
        validateApeItemInput(item, limits)
        translate { NativeBridge.nativeSetApeItem(handle, toNativeApeItem(item)) }
    }

    public fun removeApeItem(handle: Long, key: String, limits: ResourceLimits) {
        validateApeKeyInput(key, limits)
        translate { NativeBridge.nativeRemoveApeItem(handle, key) }
    }

    public fun asfAttributes(handle: Long, limits: ResourceLimits): List<AsfAttribute> = translate {
        val attributes = NativeBridge.nativeGetAsfAttributes(handle).map(::fromNativeAsfAttribute)
        validateAsfSnapshot(attributes, limits)
        Collections.unmodifiableList(attributes)
    }

    public fun asfAttributes(handle: Long, name: String, limits: ResourceLimits): List<AsfAttribute> {
        validateAsfAttributeNameInput(name, limits)
        return translate {
            val attributes = NativeBridge.nativeGetAsfAttributesForName(handle, name)
                .map(::fromNativeAsfAttribute)
            validateAsfSnapshot(attributes, limits)
            Collections.unmodifiableList(attributes)
        }
    }

    public fun hasAsfAttribute(handle: Long, name: String, limits: ResourceLimits): Boolean {
        validateAsfAttributeNameInput(name, limits)
        return translate { NativeBridge.nativeHasAsfAttribute(handle, name) }
    }

    public fun setAsfAttribute(handle: Long, attribute: AsfAttribute, limits: ResourceLimits) {
        validateAsfAttributeInput(attribute, limits)
        translate { NativeBridge.nativeSetAsfAttribute(handle, toNativeAsfAttribute(attribute)) }
    }

    public fun setAsfAttributes(
        handle: Long, name: String, attributes: List<AsfAttribute>, limits: ResourceLimits
    ) {
        validateAsfAttributesInput(name, attributes, limits)
        val snapshot = attributes.map(::toNativeAsfAttribute).toTypedArray()
        translate { NativeBridge.nativeSetAsfAttributes(handle, name, snapshot) }
    }

    public fun addAsfAttribute(handle: Long, attribute: AsfAttribute, limits: ResourceLimits) {
        validateAsfAttributeInput(attribute, limits)
        translate { NativeBridge.nativeAddAsfAttribute(handle, toNativeAsfAttribute(attribute)) }
    }

    public fun removeAsfAttribute(handle: Long, name: String, limits: ResourceLimits) {
        validateAsfAttributeNameInput(name, limits)
        translate { NativeBridge.nativeRemoveAsfAttribute(handle, name) }
    }

    public fun wavInfoFields(handle: Long, limits: ResourceLimits): List<WavInfoField> = translate {
        val fields = NativeBridge.nativeGetWavInfoFields(handle).map { native ->
            WavInfoField(native.id, native.value)
        }
        validateWavInfoSnapshot(fields, limits)
        Collections.unmodifiableList(fields)
    }

    public fun wavInfoField(handle: Long, id: String, limits: ResourceLimits): WavInfoField? {
        validateWavInfoFieldIdInput(id, limits)
        return translate {
            NativeBridge.nativeGetWavInfoField(handle, id)?.let { native ->
                WavInfoField(native.id, native.value).also {
                    validateWavInfoSnapshot(listOf(it), limits)
                }
            }
        }
    }

    public fun setWavInfoField(handle: Long, id: String, value: String, limits: ResourceLimits) {
        validateWavInfoFieldInput(id, value, limits)
        translate { NativeBridge.nativeSetWavInfoField(handle, id, value) }
    }

    public fun removeWavInfoField(handle: Long, id: String, limits: ResourceLimits) {
        validateWavInfoFieldIdInput(id, limits)
        translate { NativeBridge.nativeRemoveWavInfoField(handle, id) }
    }

    public fun riffChunkSnapshot(handle: Long, limits: ResourceLimits): RiffChunkSnapshot? = translate {
        val native = NativeBridge.nativeGetRiffChunkSnapshot(handle) ?: return@translate null
        val maximumCount = minOf(
            limits.containerLimits.maxContainerItemsPerLevel,
            limits.containerLimits.maxTotalContainerItems
        )
        require(native.totalChunkCount == native.chunks.size
            && native.chunks.size <= maximumCount) {
            "The native RIFF chunk snapshot exceeds the configured item budget or has an inconsistent count."
        }
        val chunks = native.chunks.mapIndexed { expectedIndex, chunk ->
            require(chunk.index == expectedIndex && chunk.id.length == 4
                && chunk.id.all { it.code in 32..127 }
                && chunk.dataSize >= 0L && chunk.offset >= 0L
                && chunk.dataSize <= Long.MAX_VALUE - chunk.offset
                && chunk.paddingSize in 0..1) {
                "The native RIFF chunk snapshot contains invalid identifiers, indexes, offsets, or sizes."
            }
            RiffChunkInfo(
                index = chunk.index,
                id = chunk.id,
                dataSize = chunk.dataSize,
                offset = chunk.offset,
                paddingSize = chunk.paddingSize,
                isKnown = chunk.known
            )
        }
        RiffChunkSnapshot(chunks, native.totalChunkCount)
    }

    public fun readRiffChunkData(handle: Long, index: Int, limits: ResourceLimits): ByteArray = translate {
        require(index >= 0) { "The RIFF chunk index must not be negative." }
        NativeBridge.nativeReadRiffChunkData(handle, index).also { bytes ->
            require(bytes.size.toLong() <= limits.maxMetadataBytes
                && bytes.size <= limits.maxSingleReadBytes) {
                "The RIFF chunk payload exceeds the configured metadata or single-read budget."
            }
        }
    }

    public fun wavBroadcastInfo(handle: Long): WavBroadcastInfo? = translate {
        NativeBridge.nativeGetWavBroadcastInfo(handle)?.let { native ->
            WavBroadcastInfo(native.hasBextData, native.hasIXMLData)
        }
    }

    public fun wavBextData(handle: Long, limits: ResourceLimits): ByteArray? = translate {
        NativeBridge.nativeGetWavBextData(handle)?.also {
            validateWavBextDataInput(it, limits)
        }
    }

    public fun setWavBextData(handle: Long, value: ByteArray?, limits: ResourceLimits) {
        validateWavBextDataInput(value, limits)
        translate { NativeBridge.nativeSetWavBextData(handle, value) }
    }

    public fun wavIXMLData(handle: Long, limits: ResourceLimits): String? = translate {
        NativeBridge.nativeGetWavIXMLData(handle)?.also {
            validateWavIXMLDataInput(it, limits)
        }
    }

    public fun setWavIXMLData(handle: Long, value: String?, limits: ResourceLimits) {
        validateWavIXMLDataInput(value, limits)
        translate { NativeBridge.nativeSetWavIXMLData(handle, value) }
    }

    internal fun validateWavBextDataInput(data: ByteArray?, limits: ResourceLimits) {
        if (data == null) return
        require(data.size.toLong() <= limits.maxMetadataBytes) {
            "WAV BEXT data exceeds maxMetadataBytes."
        }
        require(data.size.toLong() <= 0xFFFF_FFFFL) {
            "WAV BEXT data exceeds the RIFF chunk-size limit."
        }
    }

    internal fun validateWavIXMLDataInput(data: String?, limits: ResourceLimits) {
        if (data == null) return
        validateWavInfoText(data, "WAV iXML data", limits)
        val bytes = data.toByteArray(Charsets.UTF_8).size.toLong()
        require(bytes <= limits.maxMetadataBytes) {
            "WAV iXML data exceeds maxMetadataBytes."
        }
        require(bytes <= 0xFFFF_FFFFL) {
            "WAV iXML data exceeds the RIFF chunk-size limit."
        }
    }

    internal fun validateWavInfoFieldIdInput(id: String, limits: ResourceLimits) {
        require(id.length == 4 && id.all { it.code in 32..127 }) {
            "A WAV INFO field ID must contain exactly four valid ASCII bytes."
        }
        require(id.toByteArray(Charsets.UTF_8).size <= limits.maxTextFieldBytes) {
            "A WAV INFO field ID exceeds maxTextFieldBytes."
        }
    }

    internal fun validateWavInfoFieldInput(id: String, value: String, limits: ResourceLimits) {
        validateWavInfoFieldIdInput(id, limits)
        validateWavInfoText(value, "A WAV INFO field value", limits)
        val idBytes = id.toByteArray(Charsets.UTF_8).size.toLong()
        val valueBytes = value.toByteArray(Charsets.UTF_8).size.toLong()
        require(idBytes <= limits.maxMetadataBytes
            && valueBytes <= limits.maxMetadataBytes - idBytes) {
            "The WAV INFO field exceeds maxMetadataBytes."
        }
    }

    private fun validateWavInfoSnapshot(fields: List<WavInfoField>, limits: ResourceLimits) {
        require(fields.size <= limits.maxTextFields) {
            "WAV INFO fields exceed maxTextFields."
        }
        require(fields.size <= limits.containerLimits.maxContainerItemsPerLevel
            && fields.size <= limits.containerLimits.maxTotalContainerItems) {
            "WAV INFO fields exceed the configured container item limits."
        }
        val ids = LinkedHashSet<String>()
        var metadataBytes = 0L
        fields.forEach { field ->
            validateWavInfoFieldIdInput(field.id, limits)
            validateWavInfoText(field.value, "A WAV INFO field value", limits)
            require(ids.add(field.id)) { "TagLib returned a duplicate WAV INFO field ID." }
            val idBytes = field.id.toByteArray(Charsets.UTF_8).size.toLong()
            val valueBytes = field.value.toByteArray(Charsets.UTF_8).size.toLong()
            require(idBytes <= limits.maxMetadataBytes - metadataBytes) {
                "WAV INFO fields exceed maxMetadataBytes."
            }
            metadataBytes += idBytes
            require(valueBytes <= limits.maxMetadataBytes - metadataBytes) {
                "WAV INFO fields exceed maxMetadataBytes."
            }
            metadataBytes += valueBytes
        }
    }

    private fun validateWavInfoText(value: String, description: String, limits: ResourceLimits) {
        require('\u0000' !in value) { "$description must not contain NUL characters." }
        var index = 0
        while (index < value.length) {
            when {
                value[index].isHighSurrogate() -> {
                    require(index + 1 < value.length && value[index + 1].isLowSurrogate()) {
                        "$description contains malformed Unicode."
                    }
                    index += 2
                }
                value[index].isLowSurrogate() ->
                    throw IllegalArgumentException("$description contains malformed Unicode.")
                else -> index++
            }
        }
        val bytes = value.toByteArray(Charsets.UTF_8).size
        require(bytes <= limits.maxTextFieldBytes) {
            "$description exceeds maxTextFieldBytes."
        }
    }

    internal fun validateAsfAttributeNameInput(name: String, limits: ResourceLimits) {
        validateAsfText(name, "An ASF attribute name", limits, allowEmpty = false)
    }

    internal fun validateAsfAttributeInput(attribute: AsfAttribute, limits: ResourceLimits) {
        validateAsfAttributesInput(attribute.name, listOf(attribute), limits)
    }

    internal fun validateAsfAttributesInput(
        name: String, attributes: List<AsfAttribute>, limits: ResourceLimits
    ) {
        validateAsfAttributeNameInput(name, limits)
        require(attributes.isNotEmpty()) {
            "ASF attribute collections must not be empty; use removeAsfAttribute instead."
        }
        require(attributes.size <= limits.maxTextFields) {
            "ASF attribute values exceed maxTextFields."
        }
        require(attributes.all { it.name == name }) {
            "Every ASF attribute in a collection must use the requested attribute name."
        }
        validateAsfSnapshot(attributes, limits, forWrite = true)
    }

    private fun validateAsfSnapshot(
        attributes: List<AsfAttribute>,
        limits: ResourceLimits,
        forWrite: Boolean = false
    ) {
        val names = LinkedHashSet<String>()
        var metadataBytes = 0L
        var textFields = 0L
        var pictureCount = 0L
        var totalPictureBytes = 0L

        fun addMetadata(bytes: Long) {
            require(bytes >= 0L && bytes <= limits.maxMetadataBytes - metadataBytes) {
                "ASF attributes exceed maxMetadataBytes."
            }
            metadataBytes += bytes
        }

        attributes.forEach { attribute ->
            validateAsfAttributeNameInput(attribute.name, limits)
            require(attribute.language in 0..0xFFFF && attribute.stream in 0..0xFFFF) {
                "ASF language and stream selectors must be within 0..65535."
            }
            if (names.add(attribute.name)) {
                addMetadata(attribute.name.toByteArray(Charsets.UTF_8).size.toLong())
            }
            textFields++
            require(textFields <= limits.maxTextFields.toLong()) {
                "ASF attribute values exceed maxTextFields."
            }
            when (val value = attribute.value) {
                is AsfAttributeValue.Text -> {
                    validateAsfText(value.value, "An ASF text value", limits)
                    addMetadata(value.value.toByteArray(Charsets.UTF_8).size.toLong())
                }
                is AsfAttributeValue.Binary -> {
                    val size = value.copyData().size.toLong()
                    addMetadata(size)
                }
                is AsfAttributeValue.BooleanValue -> addMetadata(4L)
                is AsfAttributeValue.Word -> addMetadata(2L)
                is AsfAttributeValue.DWord -> addMetadata(4L)
                is AsfAttributeValue.QWord -> addMetadata(8L)
                is AsfAttributeValue.Guid -> addMetadata(value.copyData().size.toLong())
                is AsfAttributeValue.Picture -> {
                    validateAsfText(value.mimeType, "An ASF picture MIME type", limits)
                    validateAsfText(value.description, "An ASF picture description", limits)
                    validateAsfText(value.pictureType, "An ASF picture type", limits)
                    val mimeBytes = value.mimeType.toByteArray(Charsets.UTF_8).size
                    val descriptionBytes = value.description.toByteArray(Charsets.UTF_8).size
                    require(mimeBytes <= limits.maxArtworkMimeBytes) {
                        "An ASF picture MIME type exceeds maxArtworkMimeBytes."
                    }
                    require(descriptionBytes <= limits.maxArtworkDescriptionBytes) {
                        "An ASF picture description exceeds maxArtworkDescriptionBytes."
                    }
                    if (forWrite) {
                        require(IMAGE_MIME_TYPE.matches(value.mimeType)) {
                            "ASF picture MIME types must use image/<subtype>."
                        }
                        require(value.pictureType in ASF_PICTURE_TYPES) {
                            "ASF picture types must use a canonical picture type supported by TagLib."
                        }
                    }
                    val dataSize = value.copyData().size.toLong()
                    require(!forWrite || dataSize > 0L) {
                        "ASF picture data must not be empty."
                    }
                    require(dataSize <= limits.maxArtworkBytes) {
                        "An ASF picture exceeds maxArtworkBytes."
                    }
                    pictureCount++
                    require(pictureCount <= limits.maxArtworkCount.toLong()) {
                        "ASF pictures exceed maxArtworkCount."
                    }
                    require(dataSize <= limits.maxTotalArtworkBytes - totalPictureBytes) {
                        "ASF pictures exceed maxTotalArtworkBytes."
                    }
                    totalPictureBytes += dataSize
                    addMetadata(mimeBytes.toLong())
                    addMetadata(descriptionBytes.toLong())
                    addMetadata(value.pictureType.toByteArray(Charsets.UTF_8).size.toLong())
                    addMetadata(dataSize)
                }
            }
        }
        require(names.size <= limits.containerLimits.maxContainerItemsPerLevel
            && names.size <= limits.containerLimits.maxTotalContainerItems) {
            "ASF attribute keys exceed the configured container limits."
        }
    }

    private fun validateAsfText(
        value: String,
        description: String,
        limits: ResourceLimits,
        allowEmpty: Boolean = true
    ) {
        require(allowEmpty || value.isNotEmpty()) { "$description must not be empty." }
        require('\u0000' !in value) { "$description must not contain NUL characters." }
        var index = 0
        while (index < value.length) {
            when {
                value[index].isHighSurrogate() -> {
                    require(index + 1 < value.length && value[index + 1].isLowSurrogate()) {
                        "$description contains malformed Unicode."
                    }
                    index += 2
                }
                value[index].isLowSurrogate() ->
                    throw IllegalArgumentException("$description contains malformed Unicode.")
                else -> index++
            }
        }
        val bytes = value.toByteArray(Charsets.UTF_8).size
        require(bytes <= limits.maxTextFieldBytes) { "$description exceeds maxTextFieldBytes." }
    }

    private fun toNativeAsfAttribute(attribute: AsfAttribute): NativeAsfAttribute {
        var textValue = ""
        var data = byteArrayOf()
        var numericValue = 0L
        var booleanValue = false
        var pictureType = ""
        var mimeType = ""
        var description = ""
        val kind = when (val value = attribute.value) {
            is AsfAttributeValue.Text -> {
                textValue = value.value
                0
            }
            is AsfAttributeValue.Binary -> {
                data = value.copyData()
                1
            }
            is AsfAttributeValue.BooleanValue -> {
                booleanValue = value.value
                2
            }
            is AsfAttributeValue.DWord -> {
                numericValue = value.value
                3
            }
            is AsfAttributeValue.QWord -> {
                numericValue = value.value
                4
            }
            is AsfAttributeValue.Word -> {
                numericValue = value.value.toLong()
                5
            }
            is AsfAttributeValue.Guid -> {
                data = value.copyData()
                6
            }
            is AsfAttributeValue.Picture -> {
                data = value.copyData()
                pictureType = value.pictureType
                mimeType = value.mimeType
                description = value.description
                7
            }
        }
        return NativeAsfAttribute(
            attribute.name, kind, attribute.language, attribute.stream, textValue, data,
            numericValue, booleanValue, pictureType, mimeType, description
        )
    }

    private fun fromNativeAsfAttribute(native: NativeAsfAttribute): AsfAttribute {
        val value = when (native.valueKind) {
            0 -> AsfAttributeValue.Text(native.textValue)
            1 -> AsfAttributeValue.Binary(native.data)
            2 -> AsfAttributeValue.BooleanValue(native.booleanValue)
            3 -> AsfAttributeValue.DWord(native.numericValue)
            4 -> AsfAttributeValue.QWord(native.numericValue)
            5 -> AsfAttributeValue.Word(native.numericValue.toInt())
            6 -> AsfAttributeValue.Guid(native.data)
            7 -> AsfAttributeValue.Picture(
                native.mimeType, native.description, native.pictureType, native.data
            )
            else -> throw IllegalStateException("TagLib returned an unsupported ASF attribute value kind.")
        }
        return AsfAttribute(native.name, value, native.language, native.stream)
    }

    internal fun validateApeKeyInput(key: String, limits: ResourceLimits) {
        require(key.length in 2..255 && key.all { it.code in 0x20..0x7E }) {
            "APE item keys must contain 2..255 printable ASCII characters."
        }
        require(!listOf("ID3", "TAG", "OGGS", "MP+").any { it.equals(key, ignoreCase = true) }) {
            "APE item keys must not use reserved names."
        }
        require(key.toByteArray(Charsets.UTF_8).size <= limits.maxTextFieldBytes) {
            "APE item key exceeds maxTextFieldBytes."
        }
    }

    internal fun validateApeItemInput(item: ApeItem, limits: ResourceLimits) {
        validateApeKeyInput(item.key, limits)
        var metadataBytes = item.key.toByteArray(Charsets.UTF_8).size.toLong()
        require(metadataBytes <= limits.maxMetadataBytes) {
            "APE item key exceeds maxMetadataBytes."
        }
        fun addMetadata(bytes: Long) {
            require(bytes >= 0L && bytes <= limits.maxMetadataBytes - metadataBytes) {
                "APE item data exceeds maxMetadataBytes."
            }
            metadataBytes += bytes
        }
        when (val value = item.value) {
            is ApeItemValue.Text -> {
                require(value.values.isNotEmpty()) {
                    "APE text items must contain at least one value."
                }
                require(!(value.values.size == 1 && value.values.single().isEmpty())) {
                    "A single empty APE text value cannot be serialized by TagLib."
                }
                require(value.values.size <= limits.maxTextFields) {
                    "APE text values exceed maxTextFields."
                }
                value.values.forEach { text ->
                    require('\u0000' !in text) {
                        "APE text values must not contain embedded NUL characters."
                    }
                    val size = text.toByteArray(Charsets.UTF_8).size.toLong()
                    require(size <= limits.maxTextFieldBytes.toLong()) {
                        "An APE text value exceeds maxTextFieldBytes."
                    }
                    addMetadata(size)
                }
                if (value.values.size > 1) {
                    addMetadata((value.values.size - 1).toLong())
                }
            }
            is ApeItemValue.Binary -> {
                val data = value.copyData()
                require(data.isNotEmpty()) { "APE binary items must not be empty." }
                addMetadata(data.size.toLong())
            }
            is ApeItemValue.Locator -> {
                val data = value.copyData()
                require(data.isNotEmpty()) { "APE locator items must not be empty." }
                addMetadata(data.size.toLong())
            }
            is ApeItemValue.Reserved -> addMetadata(value.copyData().size.toLong())
        }
    }

    private fun validateApeSnapshot(items: List<ApeItem>, limits: ResourceLimits) {
        require(items.size <= limits.containerLimits.maxContainerItemsPerLevel
            && items.size <= limits.containerLimits.maxTotalContainerItems) {
            "APE item snapshots exceed the configured item limits."
        }
        var metadataBytes = 0L
        var textFields = 0L
        items.forEach { item ->
            validateApeKeyInput(item.key, limits)
            val keyBytes = item.key.toByteArray(Charsets.UTF_8).size.toLong()
            require(keyBytes <= limits.maxMetadataBytes - metadataBytes) {
                "APE item snapshots exceed maxMetadataBytes."
            }
            metadataBytes += keyBytes
            when (val value = item.value) {
                is ApeItemValue.Text -> {
                    textFields += value.values.size.toLong()
                    value.values.forEach { text ->
                        val size = text.toByteArray(Charsets.UTF_8).size.toLong()
                        require('\u0000' !in text && size <= limits.maxTextFieldBytes.toLong()) {
                            "An APE text value contains NUL or exceeds maxTextFieldBytes."
                        }
                        require(size <= limits.maxMetadataBytes - metadataBytes) {
                            "APE item snapshots exceed maxMetadataBytes."
                        }
                        metadataBytes += size
                    }
                    if (value.values.size > 1) {
                        val separators = (value.values.size - 1).toLong()
                        require(separators <= limits.maxMetadataBytes - metadataBytes) {
                            "APE text separators exceed maxMetadataBytes."
                        }
                        metadataBytes += separators
                    }
                }
                is ApeItemValue.Binary -> {
                    textFields++
                    val size = value.copyData().size.toLong()
                    require(size <= limits.maxMetadataBytes - metadataBytes) {
                        "APE item snapshots exceed maxMetadataBytes."
                    }
                    metadataBytes += size
                }
                is ApeItemValue.Locator -> {
                    textFields++
                    val size = value.copyData().size.toLong()
                    require(size <= limits.maxMetadataBytes - metadataBytes) {
                        "APE item snapshots exceed maxMetadataBytes."
                    }
                    metadataBytes += size
                }
                is ApeItemValue.Reserved -> {
                    textFields++
                    val size = value.copyData().size.toLong()
                    require(size <= limits.maxMetadataBytes - metadataBytes) {
                        "APE item snapshots exceed maxMetadataBytes."
                    }
                    metadataBytes += size
                }
            }
        }
        require(textFields <= limits.maxTextFields.toLong()) {
            "APE item values exceed maxTextFields."
        }
        require(metadataBytes <= limits.maxMetadataBytes) {
            "APE item snapshots exceed maxMetadataBytes."
        }
    }

    internal fun validateMatroskaSimpleTagInput(
        tag: MatroskaSimpleTag,
        limits: ResourceLimits
    ) {
        require(tag.name.isNotEmpty() && '\u0000' !in tag.name) {
            "Matroska SimpleTag name must be non-empty and must not contain NUL."
        }
        require(tag.targetTypeValue in setOf(0, 10, 20, 30, 40, 50, 60, 70)) {
            "Matroska SimpleTag target type is not supported by TagLib 2.3.2."
        }
        val binary = tag.copyBinaryValue()
        require((tag.value == null) != (binary == null)) {
            "Exactly one of text value or binaryValue must be provided."
        }
        var metadataBytes = 0L
        var textFields = 0L
        fun addText(value: String, field: String) {
            require('\u0000' !in value) { "Matroska SimpleTag $field must not contain NUL." }
            val size = value.toByteArray(Charsets.UTF_8).size.toLong()
            require(size <= limits.maxTextFieldBytes.toLong()) {
                "Matroska SimpleTag $field exceeds maxTextFieldBytes."
            }
            require(size <= limits.maxMetadataBytes - metadataBytes) {
                "Matroska SimpleTag exceeds maxMetadataBytes."
            }
            metadataBytes += size
            textFields++
        }
        addText(tag.name, "name")
        addText(tag.language, "language")
        if (tag.value != null) {
            addText(tag.value, "value")
        } else {
            val size = binary!!.size.toLong()
            require(size <= limits.maxMetadataBytes - metadataBytes) {
                "Matroska SimpleTag binary value exceeds maxMetadataBytes."
            }
            metadataBytes += size
        }
        require(textFields <= limits.maxTextFields.toLong()) {
            "Matroska SimpleTag text fields exceed maxTextFields."
        }
    }

    private fun validateMatroskaSimpleTagSnapshot(
        tags: List<MatroskaSimpleTag>,
        limits: ResourceLimits
    ) {
        require(tags.size <= limits.containerLimits.maxContainerItemsPerLevel
            && tags.size <= limits.containerLimits.maxTotalContainerItems) {
            "Matroska SimpleTag snapshot exceeds the configured item limits."
        }
        if (tags.isNotEmpty()) {
            require(limits.containerLimits.maxContainerDepth >= 1) {
                "Matroska SimpleTag snapshot exceeds maxContainerDepth."
            }
        }
        var metadataBytes = 0L
        var textFields = 0L
        tags.forEach { tag ->
            require(tag.name.toByteArray(Charsets.UTF_8).size <= limits.maxTextFieldBytes) {
                "Matroska SimpleTag name exceeds maxTextFieldBytes."
            }
            require(tag.language.toByteArray(Charsets.UTF_8).size <= limits.maxTextFieldBytes) {
                "Matroska SimpleTag language exceeds maxTextFieldBytes."
            }
            val nameSize = tag.name.toByteArray(Charsets.UTF_8).size.toLong()
            val languageSize = tag.language.toByteArray(Charsets.UTF_8).size.toLong()
            require(nameSize <= limits.maxMetadataBytes - metadataBytes) {
                "Matroska SimpleTag snapshot exceeds maxMetadataBytes."
            }
            metadataBytes += nameSize
            require(languageSize <= limits.maxMetadataBytes - metadataBytes) {
                "Matroska SimpleTag snapshot exceeds maxMetadataBytes."
            }
            metadataBytes += languageSize
            textFields += 2L
            val binary = tag.copyBinaryValue()
            if (tag.value != null) {
                val valueSize = tag.value.toByteArray(Charsets.UTF_8).size.toLong()
                require(valueSize <= limits.maxTextFieldBytes.toLong()
                    && valueSize <= limits.maxMetadataBytes - metadataBytes) {
                    "Matroska SimpleTag value exceeds configured metadata limits."
                }
                metadataBytes += valueSize
                textFields++
            } else {
                val binarySize = binary?.size?.toLong() ?: 0L
                require(binarySize <= limits.maxMetadataBytes - metadataBytes) {
                    "Matroska SimpleTag binary value exceeds maxMetadataBytes."
                }
                metadataBytes += binarySize
            }
        }
        require(textFields <= limits.maxTextFields.toLong()) {
            "Matroska SimpleTag snapshot exceeds maxTextFields."
        }
    }

    internal fun validateMatroskaChapterEditionsInput(
        editions: List<MatroskaChapterEdition>,
        limits: ResourceLimits,
        forWrite: Boolean
    ) {
        val container = limits.containerLimits
        require(editions.size <= container.maxContainerItemsPerLevel
            && editions.size <= container.maxTotalContainerItems) {
            "Matroska chapter edition count exceeds the configured container item limits."
        }
        if (editions.isNotEmpty()) {
            require(container.maxContainerDepth >= 1) {
                "Matroska chapter editions exceed maxContainerDepth."
            }
        }
        var nodes = editions.size.toLong()
        var metadataBytes = 0L
        var textFields = 0L
        editions.forEach { edition ->
            require(!forWrite || edition.chapters.isNotEmpty()) {
                "Matroska chapter editions must contain at least one direct chapter."
            }
            require(edition.chapters.size <= container.maxContainerItemsPerLevel) {
                "Matroska chapter count exceeds maxContainerItemsPerLevel."
            }
            if (edition.chapters.isNotEmpty()) {
                require(container.maxContainerDepth >= 2) {
                    "Matroska chapters exceed maxContainerDepth."
                }
            }
            nodes += edition.chapters.size.toLong()
            require(nodes <= container.maxTotalContainerItems.toLong()) {
                "Matroska chapter nodes exceed maxTotalContainerItems."
            }
            edition.chapters.forEach { chapter ->
                require(chapter.timeStartNanoseconds >= 0L) {
                    "Matroska chapter start timestamps must be non-negative."
                }
                require(chapter.timeEndNanoseconds == null
                    || chapter.timeEndNanoseconds >= chapter.timeStartNanoseconds) {
                    "Matroska chapter end timestamps must not precede their start timestamps."
                }
                require(chapter.displays.size <= container.maxContainerItemsPerLevel) {
                    "Matroska chapter display count exceeds maxContainerItemsPerLevel."
                }
                if (chapter.displays.isNotEmpty()) {
                    require(container.maxContainerDepth >= 3) {
                        "Matroska chapter displays exceed maxContainerDepth."
                    }
                }
                nodes += chapter.displays.size.toLong()
                require(nodes <= container.maxTotalContainerItems.toLong()) {
                    "Matroska chapter nodes exceed maxTotalContainerItems."
                }
                chapter.displays.forEach { display ->
                    require(!forWrite || display.text.isNotEmpty()) {
                        "Matroska chapter display text must not be empty."
                    }
                    fun addText(value: String, field: String) {
                        require('\u0000' !in value) {
                            "Matroska chapter display $field must not contain NUL."
                        }
                        val size = value.toByteArray(Charsets.UTF_8).size.toLong()
                        require(size <= limits.maxTextFieldBytes.toLong()) {
                            "Matroska chapter display $field exceeds maxTextFieldBytes."
                        }
                        require(size <= limits.maxMetadataBytes - metadataBytes) {
                            "Matroska chapter display data exceeds maxMetadataBytes."
                        }
                        metadataBytes += size
                        textFields++
                    }
                    addText(display.text, "text")
                    addText(display.language, "language")
                }
            }
        }
        require(textFields <= limits.maxTextFields.toLong()) {
            "Matroska chapter displays exceed maxTextFields."
        }
    }

    private fun toNativeMatroskaChapterEdition(
        edition: MatroskaChapterEdition
    ): NativeMatroskaChapterEdition {
        val chapters = edition.chapters.map { chapter ->
            val displays = chapter.displays.map { display ->
                NativeMatroskaChapterDisplay(display.text, display.language)
            }.toTypedArray()
            NativeMatroskaChapter(
                chapter.timeStartNanoseconds,
                chapter.timeEndNanoseconds ?: 0L,
                chapter.uid,
                chapter.isHidden,
                displays
            )
        }.toTypedArray()
        return NativeMatroskaChapterEdition(
            edition.uid, edition.isDefault, edition.isOrdered, chapters
        )
    }

    private fun fromNativeMatroskaChapterEdition(
        native: NativeMatroskaChapterEdition
    ): MatroskaChapterEdition {
        val chapters = native.chapters.map { chapter ->
            MatroskaChapter(
                timeStartNanoseconds = chapter.timeStartNanoseconds,
                timeEndNanoseconds = chapter.timeEndNanoseconds.takeIf { it != 0L },
                uid = chapter.uid,
                isHidden = chapter.hidden,
                displays = chapter.displays.map { display ->
                    MatroskaChapterDisplay(display.text, display.language)
                }
            )
        }
        return MatroskaChapterEdition(
            uid = native.uid,
            isDefault = native.isDefault,
            isOrdered = native.isOrdered,
            chapters = chapters
        )
    }

    private fun toNativeMatroskaSimpleTag(tag: MatroskaSimpleTag): NativeMatroskaSimpleTag =
        NativeMatroskaSimpleTag(
            tag.name,
            tag.value,
            tag.copyBinaryValue(),
            tag.targetTypeValue,
            tag.language,
            tag.defaultLanguage,
            tag.trackUid,
            tag.editionUid,
            tag.chapterUid,
            tag.attachmentUid
        )

    private fun fromNativeMatroskaSimpleTag(
        native: NativeMatroskaSimpleTag
    ): MatroskaSimpleTag = MatroskaSimpleTag(
        name = native.name,
        value = native.value,
        binaryValue = native.binaryValue,
        targetTypeValue = native.targetTypeValue,
        language = native.language,
        defaultLanguage = native.defaultLanguage,
        trackUid = native.trackUid,
        editionUid = native.editionUid,
        chapterUid = native.chapterUid,
        attachmentUid = native.attachmentUid
    )

    private fun toNativeApeItem(item: ApeItem): NativeApeItem {
        val textValues: Array<String>
        val binaryData: ByteArray
        val typeCode = when (val value = item.value) {
            is ApeItemValue.Text -> {
                textValues = value.values.toTypedArray()
                binaryData = byteArrayOf()
                0
            }
            is ApeItemValue.Binary -> {
                textValues = emptyArray()
                binaryData = value.copyData()
                1
            }
            is ApeItemValue.Locator -> {
                textValues = emptyArray()
                binaryData = value.copyData()
                2
            }
            is ApeItemValue.Reserved -> {
                textValues = emptyArray()
                binaryData = value.copyData()
                3
            }
        }
        return NativeApeItem(item.key, typeCode, textValues, binaryData, item.isReadOnly)
    }

    private fun fromNativeApeItem(native: NativeApeItem): ApeItem {
        val value = when (native.typeCode) {
            0 -> ApeItemValue.Text(native.textValues.toList())
            1 -> ApeItemValue.Binary(native.binaryData)
            2 -> ApeItemValue.Locator(native.binaryData)
            3 -> ApeItemValue.Reserved(native.binaryData)
            else -> throw IllegalStateException("TagLib returned an unsupported APE item type.")
        }
        return ApeItem(native.key, value, native.readOnly)
    }

    public fun mp4Chapters(
        handle: Long,
        system: Mp4ChapterSystem,
        limits: ResourceLimits
    ): Mp4ChapterList = translate {
        val native = NativeBridge.nativeGetMp4Chapters(handle, system.ordinal)
        require(native.titles.size == native.startTimesMillis.size
            && native.titles.size == native.durationMillis.size) {
            "The native MP4 chapter snapshot contains mismatched arrays."
        }
        require(native.titles.size <= limits.maxTextFields) {
            "The native MP4 chapter snapshot exceeds maxTextFields."
        }
        val state = Mp4ChapterListState.entries.getOrNull(native.state)
            ?: throw IllegalStateException("The native MP4 chapter state is unknown.")
        require(state == Mp4ChapterListState.PRESENT || native.titles.isEmpty()) {
            "Absent or malformed MP4 chapter states must not contain entries."
        }
        var totalTitleBytes = 0L
        var previousStart = -1L
        val chapters = native.titles.indices.map { index ->
            val title = native.titles[index]
            val titleBytes = title.toByteArray(Charsets.UTF_8).size.toLong()
            require('\u0000' !in title && titleBytes <= limits.maxTextFieldBytes.toLong()) {
                "The native MP4 chapter title exceeds maxTextFieldBytes or contains NUL."
            }
            require(titleBytes <= limits.maxMetadataBytes
                && totalTitleBytes <= limits.maxMetadataBytes - titleBytes) {
                "The native MP4 chapter snapshot exceeds maxMetadataBytes."
            }
            totalTitleBytes += titleBytes
            val startTime = native.startTimesMillis[index]
            require(startTime >= 0L && startTime > previousStart) {
                "The native MP4 chapter snapshot contains unordered start times."
            }
            val duration = native.durationMillis[index]
            require(duration >= -1L) {
                "The native MP4 chapter snapshot contains an invalid derived duration."
            }
            previousStart = startTime
            Mp4Chapter(
                title = title,
                startTimeMillis = startTime,
                durationMillis = duration.takeIf { it >= 0L }
            )
        }
        Mp4ChapterList(system, state, Collections.unmodifiableList(chapters))
    }

    public fun setMp4Chapters(
        handle: Long,
        system: Mp4ChapterSystem,
        chapters: List<Mp4Chapter>,
        limits: ResourceLimits
    ): Boolean {
        validateMp4ChaptersInput(system, chapters, limits)
        val titles = Array(chapters.size) { chapters[it].title }
        val starts = LongArray(chapters.size) { chapters[it].startTimeMillis }
        translate { NativeBridge.nativeSetMp4Chapters(handle, system.ordinal, titles, starts) }
        return true
    }

    public fun removeMp4Chapters(handle: Long, system: Mp4ChapterSystem): Boolean {
        translate { NativeBridge.nativeRemoveMp4Chapters(handle, system.ordinal) }
        return true
    }

    internal fun validateMp4ChaptersInput(
        system: Mp4ChapterSystem,
        chapters: List<Mp4Chapter>,
        limits: ResourceLimits
    ) {
        require(chapters.size <= limits.maxTextFields) {
            "MP4 chapter count exceeds maxTextFields."
        }
        if (system == Mp4ChapterSystem.NERO) {
            require(chapters.size <= 255) { "Nero chapter lists cannot contain more than 255 chapters." }
        }
        var previousStart = -1L
        var totalBytes = 0L
        chapters.forEach { chapter ->
            require('\u0000' !in chapter.title) { "MP4 chapter titles must not contain NUL." }
            var charIndex = 0
            while (charIndex < chapter.title.length) {
                when {
                    chapter.title[charIndex].isHighSurrogate() -> {
                        require(charIndex + 1 < chapter.title.length
                            && chapter.title[charIndex + 1].isLowSurrogate()) {
                            "MP4 chapter title contains malformed Unicode."
                        }
                        charIndex += 2
                    }
                    chapter.title[charIndex].isLowSurrogate() ->
                        throw IllegalArgumentException("MP4 chapter title contains malformed Unicode.")
                    else -> charIndex++
                }
            }
            val byteCount = chapter.title.toByteArray(Charsets.UTF_8).size.toLong()
            val formatLimit = if (system == Mp4ChapterSystem.NERO) 255L else 65535L
            require(byteCount <= formatLimit && byteCount <= limits.maxTextFieldBytes.toLong()) {
                "MP4 chapter title exceeds the selected chapter system or maxTextFieldBytes limit."
            }
            require(chapter.startTimeMillis >= 0L && chapter.startTimeMillis > previousStart) {
                "MP4 chapter start times must be non-negative and strictly increasing."
            }
            if (system == Mp4ChapterSystem.NERO) {
                require(chapter.startTimeMillis <= Long.MAX_VALUE / 10_000L) {
                    "Nero chapter start time exceeds the supported timestamp range."
                }
            } else {
                require(chapter.startTimeMillis <= 0xFFFF_FFFFL) {
                    "QuickTime chapter start time exceeds its 32-bit millisecond time scale."
                }
            }
            val overhead = if (system == Mp4ChapterSystem.NERO) 9L else 14L
            val addition = byteCount + overhead
            require(addition <= limits.maxMetadataBytes && totalBytes <= limits.maxMetadataBytes - addition) {
                "MP4 chapter data exceeds maxMetadataBytes."
            }
            totalBytes += addition
            previousStart = chapter.startTimeMillis
        }
    }

    public fun mp4Atoms(
        handle: Long,
        limits: ResourceLimits,
        snapshotOwner: Any
    ): List<Mp4Atom> = translate {
        val nativeAtoms = NativeBridge.nativeGetMp4Atoms(handle)
        val maximumCount = minOf(
            limits.maxTextFields,
            limits.containerLimits.maxTotalContainerItems
        )
        require(nativeAtoms.size <= maximumCount) {
            "The native MP4 atom snapshot exceeds the configured atom-count budget."
        }
        val atoms = nativeAtoms.mapIndexed { index, native ->
            val path = native.path.toList()
            require(native.snapshotGeneration > 0L && native.snapshotIndex == index) {
                "The native MP4 atom snapshot contains an invalid reference token."
            }
            require(path.isNotEmpty() && path.all { it >= 0 }) {
                "The native MP4 atom snapshot contains an invalid hierarchy path."
            }
            require(native.depth == path.size - 1
                && native.depth <= limits.containerLimits.maxContainerDepth) {
                "The native MP4 atom snapshot contains an invalid depth."
            }
            require(native.offsetBytes >= 0L && native.sizeBytes >= native.headerSizeBytes.toLong()
                && native.sizeBytes <= Long.MAX_VALUE - native.offsetBytes
                && native.headerSizeBytes >= 8
                && native.payloadSizeBytes == native.sizeBytes - native.headerSizeBytes) {
                "The native MP4 atom snapshot contains invalid sizes or offsets."
            }
            Mp4Atom(
                path = path,
                type = native.type,
                offsetBytes = native.offsetBytes,
                sizeBytes = native.sizeBytes,
                headerSizeBytes = native.headerSizeBytes,
                payloadSizeBytes = native.payloadSizeBytes,
                depth = native.depth,
                isContainer = native.container,
                usesExtendedSize = native.extendedSize,
                userTypeHex = native.userTypeHex,
                snapshotGeneration = native.snapshotGeneration,
                snapshotIndex = native.snapshotIndex,
                snapshotOwner = snapshotOwner
            )
        }
        Collections.unmodifiableList(atoms)
    }

    public fun mp4AtomPayload(
        handle: Long,
        atom: Mp4Atom,
        limits: ResourceLimits,
        snapshotOwner: Any
    ): ByteArray = translate {
        require(atom.snapshotOwner === snapshotOwner) {
            "The MP4 atom belongs to a different TagSession."
        }
        require(!atom.isContainer && atom.type != "mdat") {
            "MP4 container atoms and mdat do not expose payload reads."
        }
        require(atom.payloadSizeBytes <= limits.maxMetadataBytes
            && atom.payloadSizeBytes <= Int.MAX_VALUE.toLong()) {
            "The MP4 atom payload exceeds maxMetadataBytes or the byte-array limit."
        }
        val payload = NativeBridge.nativeGetMp4AtomPayload(
            handle,
            atom.snapshotGeneration,
            atom.snapshotIndex
        )
        require(payload.size.toLong() == atom.payloadSizeBytes) {
            "The native MP4 atom payload size does not match its snapshot."
        }
        payload.clone()
    }

    public fun mp4Items(handle: Long): List<Mp4Item> = translate {
        Collections.unmodifiableList(NativeBridge.nativeGetMp4Items(handle).map(::fromNativeMp4Item))
    }

    public fun mp4Item(handle: Long, key: String, limits: ResourceLimits): Mp4Item? {
        validateMp4KeyInput(key, limits)
        return translate { NativeBridge.nativeGetMp4Item(handle, key)?.let(::fromNativeMp4Item) }
    }

    public fun mp4ItemHandler(handle: Long, key: String, limits: ResourceLimits): Mp4ItemHandler {
        validateMp4KeyInput(key, limits)
        return translate {
            NativeBridge.nativeGetMp4ItemHandler(handle, key)
                .let { name -> runCatching { Mp4ItemHandler.valueOf(name) }.getOrDefault(Mp4ItemHandler.UNKNOWN) }
        }
    }

    public fun setMp4Item(handle: Long, item: Mp4Item, limits: ResourceLimits) {
        val native = toNativeMp4Item(item, limits)
        translate { NativeBridge.nativeSetMp4Item(handle, native) }
    }

    public fun removeMp4Item(handle: Long, key: String, limits: ResourceLimits) {
        validateMp4KeyInput(key, limits)
        translate { NativeBridge.nativeRemoveMp4Item(handle, key) }
    }

    internal fun validateMp4KeyInput(key: String, limits: ResourceLimits) {
        require(key.isNotEmpty() && '\u0000' !in key) {
            "MP4 item keys must not be empty or contain NUL."
        }
        val bytes = key.toByteArray(Charsets.UTF_8)
        require(bytes.size <= limits.maxTextFieldBytes) {
            "MP4 item key exceeds maxTextFieldBytes."
        }
        if (key.startsWith("----:")) {
            val parts = key.split(":")
            require(parts.size == 3 && parts[1].isNotEmpty() && parts[2].isNotEmpty()) {
                "Free-form MP4 keys must use the form ----:mean:name."
            }
        } else {
            require(key != "----" && key.length == 4 && key.all { it.code <= 0xFF }) {
                "MP4 item keys must be four Latin-1 bytes or a valid free-form key."
            }
        }
    }

    internal fun validateMp4CoverArtInput(
        coverArts: List<Mp4CoverArt>,
        limits: ResourceLimits
    ) {
        if (coverArts.isEmpty()) return
        val keyBytes = "covr".toByteArray(Charsets.UTF_8).size.toLong()
        require(keyBytes <= limits.maxTextFieldBytes.toLong()) {
            "MP4 item key exceeds maxTextFieldBytes."
        }
        require(coverArts.size <= limits.maxArtworkCount) {
            "MP4 cover-art count exceeds maxArtworkCount."
        }
        require(coverArts.size.toLong() + 1L <= limits.maxTextFields.toLong()) {
            "MP4 cover-art entries exceed maxTextFields."
        }
        var metadataBytes = keyBytes
        var totalArtworkBytes = 0L
        coverArts.forEach { cover ->
            val size = cover.sizeBytes
            require(size > 0L && size <= limits.maxArtworkBytes) {
                "Each MP4 cover-art payload must be non-empty and fit maxArtworkBytes."
            }
            require(totalArtworkBytes <= limits.maxTotalArtworkBytes - size) {
                "MP4 cover art exceeds maxTotalArtworkBytes."
            }
            totalArtworkBytes += size
            require(metadataBytes <= limits.maxMetadataBytes - size) {
                "MP4 cover-art data exceeds maxMetadataBytes."
            }
            metadataBytes += size
        }
    }

    internal fun validateMp4ItemInput(item: Mp4Item, limits: ResourceLimits) {
        validateMp4KeyInput(item.key, limits)
        require((item.value is Mp4ItemValue.OpaqueValue && item.atomDataType == -1) ||
            (item.value !is Mp4ItemValue.OpaqueValue && item.atomDataType in 0..255)) {
            "atomDataType must be in 0..255, or -1 for opaque items."
        }
        require(item.value !is Mp4ItemValue.StemValue || item.atomDataType == 255) {
            "STEM values use the default atom data type."
        }
        require(item.value !is Mp4ItemValue.StemValue || item.key == "stem") {
            "STEM values must use the standalone stem item key."
        }
        var metadataBytes = item.key.toByteArray(Charsets.UTF_8).size.toLong()
        var textFields = 1
        var artworkCount = 0
        var artworkBytes = 0L

        fun addMetadata(bytes: Long) {
            require(bytes >= 0L && metadataBytes <= limits.maxMetadataBytes - bytes) {
                "MP4 item data exceeds maxMetadataBytes."
            }
            metadataBytes += bytes
        }

        fun validateText(value: String) {
            require('\u0000' !in value) { "MP4 item text values must not contain NUL." }
            val size = value.toByteArray(Charsets.UTF_8).size
            require(size <= limits.maxTextFieldBytes) {
                "MP4 item text value exceeds maxTextFieldBytes."
            }
            addMetadata(size.toLong())
        }

        when (val value = item.value) {
            is Mp4ItemValue.BooleanValue -> Unit
            is Mp4ItemValue.IntValue -> {
                require(value.value in Short.MIN_VALUE..Short.MAX_VALUE) {
                    "MP4 integer items must fit a signed 16-bit value."
                }
                if (item.key == "gnre") {
                    require(value.value in 1..192) {
                        "The gnre handler accepts TagLib 2.3.2 genre indices from 1 through 192."
                    }
                }
            }
            is Mp4ItemValue.IntPairValue -> {
                require(value.first in Short.MIN_VALUE..Short.MAX_VALUE &&
                    value.second in Short.MIN_VALUE..Short.MAX_VALUE) {
                    "MP4 integer pairs must contain signed 16-bit values."
                }
            }
            is Mp4ItemValue.ByteValue -> require(value.value in 0..255) {
                "MP4 byte values must be between 0 and 255."
            }
            is Mp4ItemValue.UIntValue -> require(value.value in 0L..0xFFFF_FFFFL) {
                "MP4 UInt values must be between 0 and 2^32-1."
            }
            is Mp4ItemValue.LongValue -> Unit
            is Mp4ItemValue.StringListValue -> {
                require(value.values.isNotEmpty()) { "MP4 string lists must not be empty." }
                if (item.key.startsWith("----:") && item.atomDataType !in setOf(1, 255)) {
                    throw IllegalArgumentException(
                        "Free-form MP4 string lists require UTF-8 or an undefined atom data type."
                    )
                }
                textFields += value.values.size
                value.values.forEach(::validateText)
            }
            is Mp4ItemValue.ByteVectorListValue -> {
                val values = value.copyValues()
                require(values.isNotEmpty()) { "MP4 binary lists must not be empty." }
                require(item.atomDataType != 1) {
                    "Free-form MP4 binary lists cannot use the UTF-8 atom data type."
                }
                textFields += values.size
                values.forEach { addMetadata(it.size.toLong()) }
            }
            is Mp4ItemValue.CoverArtListValue -> {
                require(value.values.isNotEmpty()) { "MP4 cover-art lists must not be empty." }
                artworkCount = value.values.size
                textFields += artworkCount
                value.values.forEach { cover ->
                    val size = cover.copyData().size.toLong()
                    require(size > 0L && size <= limits.maxArtworkBytes) {
                        "Each MP4 cover-art payload must be non-empty and fit maxArtworkBytes."
                    }
                    require(artworkBytes <= limits.maxTotalArtworkBytes - size) {
                        "MP4 cover art exceeds maxTotalArtworkBytes."
                    }
                    artworkBytes += size
                    addMetadata(size)
                }
            }
            is Mp4ItemValue.StemValue -> {
                val size = value.copyData().size
                textFields++
                addMetadata(size.toLong())
            }
            is Mp4ItemValue.OpaqueValue -> {
                val size = value.copyData().size
                textFields++
                addMetadata(size.toLong())
            }
        }
        require(textFields <= limits.maxTextFields) {
            "MP4 item fields exceed maxTextFields."
        }
        require(artworkCount <= limits.maxArtworkCount) {
            "MP4 cover-art count exceeds maxArtworkCount."
        }
    }

    private fun toNativeMp4Item(item: Mp4Item, limits: ResourceLimits): NativeMp4Item {
        validateMp4ItemInput(item, limits)
        var booleanValue = false
        var numericValues = longArrayOf()
        var stringValues = emptyArray<String>()
        var binaryValues = emptyArray<ByteArray>()
        var coverArts = emptyArray<NativeMp4CoverArt>()
        val typeCode = when (val value = item.value) {
            is Mp4ItemValue.BooleanValue -> {
                booleanValue = value.value
                0
            }
            is Mp4ItemValue.IntValue -> {
                numericValues = longArrayOf(value.value.toLong())
                1
            }
            is Mp4ItemValue.IntPairValue -> {
                numericValues = longArrayOf(value.first.toLong(), value.second.toLong())
                2
            }
            is Mp4ItemValue.ByteValue -> {
                numericValues = longArrayOf(value.value.toLong())
                3
            }
            is Mp4ItemValue.UIntValue -> {
                numericValues = longArrayOf(value.value)
                4
            }
            is Mp4ItemValue.LongValue -> {
                numericValues = longArrayOf(value.value)
                5
            }
            is Mp4ItemValue.StringListValue -> {
                stringValues = value.values.toTypedArray()
                6
            }
            is Mp4ItemValue.ByteVectorListValue -> {
                binaryValues = value.copyValues().toTypedArray()
                7
            }
            is Mp4ItemValue.CoverArtListValue -> {
                coverArts = value.values.map { cover ->
                    NativeMp4CoverArt(cover.format.nativeValue, cover.copyData())
                }.toTypedArray()
                8
            }
            is Mp4ItemValue.StemValue -> {
                binaryValues = arrayOf(value.copyData())
                9
            }
            is Mp4ItemValue.OpaqueValue -> {
                binaryValues = arrayOf(value.copyData())
                10
            }
        }
        return NativeMp4Item(
            item.key,
            typeCode,
            item.atomDataType,
            item.handler.name,
            booleanValue,
            numericValues,
            stringValues,
            binaryValues,
            coverArts
        )
    }

    private fun fromNativeMp4Item(native: NativeMp4Item): Mp4Item {
        val value = when (native.typeCode) {
            0 -> Mp4ItemValue.BooleanValue(native.booleanValue)
            1 -> Mp4ItemValue.IntValue(native.numericValues.single().toInt())
            2 -> Mp4ItemValue.IntPairValue(
                native.numericValues[0].toInt(), native.numericValues[1].toInt()
            )
            3 -> Mp4ItemValue.ByteValue(native.numericValues.single().toInt())
            4 -> Mp4ItemValue.UIntValue(native.numericValues.single())
            5 -> Mp4ItemValue.LongValue(native.numericValues.single())
            6 -> Mp4ItemValue.StringListValue(
                Collections.unmodifiableList(native.stringValues.toList())
            )
            7 -> Mp4ItemValue.ByteVectorListValue(native.binaryValues.map { it.clone() })
            8 -> Mp4ItemValue.CoverArtListValue(native.coverArts.map { cover ->
                Mp4CoverArtValue(Mp4CoverArtFormat.fromNative(cover.format), cover.data)
            })
            9 -> Mp4ItemValue.StemValue(native.binaryValues.single())
            10 -> Mp4ItemValue.OpaqueValue(native.binaryValues.single())
            else -> throw IllegalStateException("TagLib returned an unsupported MP4 item type.")
        }
        val handler = runCatching { Mp4ItemHandler.valueOf(native.handler) }
            .getOrDefault(Mp4ItemHandler.UNKNOWN)
        return Mp4Item(native.key, value, native.atomDataType, handler)
    }

    public fun addId3v2Frame(handle: Long, frameData: ByteArray, limits: ResourceLimits) {
        validateId3v2FrameDataInput(frameData, limits)
        translate { NativeBridge.nativeAddId3v2Frame(handle, frameData.clone()) }
    }

    public fun replaceId3v2Frame(
        handle: Long, index: Int, frameData: ByteArray, limits: ResourceLimits
    ) {
        require(index >= 0) { "Frame index must not be negative." }
        validateId3v2FrameDataInput(frameData, limits)
        translate { NativeBridge.nativeReplaceId3v2Frame(handle, index, frameData.clone()) }
    }

    public fun removeId3v2Frame(handle: Long, index: Int) {
        require(index >= 0) { "Frame index must not be negative." }
        translate { NativeBridge.nativeRemoveId3v2Frame(handle, index) }
    }

    public fun removeId3v2Frames(handle: Long, frameId: String) {
        validateId3v2FrameIdInput(frameId)
        translate { NativeBridge.nativeRemoveId3v2Frames(handle, frameId) }
    }

    internal fun validateId3v2FrameDataInput(data: ByteArray, limits: ResourceLimits) {
        require(data.isNotEmpty()) { "ID3v2 frame data must not be empty." }
        require(data.size.toLong() <= limits.maxMetadataBytes) {
            "ID3v2 frame data exceeds maxMetadataBytes."
        }
    }

    internal fun validateId3v2FrameIdInput(frameId: String) {
        require(frameId.length == 4 && frameId.all { it in 'A'..'Z' || it in '0'..'9' }) {
            "ID3v2 frame ID must contain exactly four uppercase ASCII letters or digits."
        }
    }

    public fun setId3v1GenreNumber(handle: Long, genreNumber: Int) {
        translate { NativeBridge.nativeSetId3v1GenreNumber(handle, genreNumber) }
    }

    public fun id3v1Genres(): List<String> = translate {
        NativeBridge.ensureLoaded()
        Collections.unmodifiableList(NativeBridge.nativeGetId3v1Genres().toList())
    }

    public fun tagProperties(handle: Long, type: AudioTagType): Map<String, List<String>> =
        translate {
            val native = NativeBridge.nativeGetTagProperties(handle, type.name)
            val properties = LinkedHashMap<String, List<String>>(native.propertyKeys.size)
            native.propertyKeys.indices.forEach { index ->
                properties[native.propertyKeys[index]] =
                    Collections.unmodifiableList(native.propertyValues[index].toList())
            }
            Collections.unmodifiableMap(properties)
        }

    public fun setTagProperties(
        handle: Long, type: AudioTagType, properties: Map<String, List<String>>, limits: ResourceLimits
    ): TagWriteResult = applyTagProperties(handle, type, properties, limits,
        { session, tag, keys, values -> NativeBridge.nativeSetTagProperties(session, tag, keys, values) })

    public fun updateTagProperties(
        handle: Long, type: AudioTagType, properties: Map<String, List<String>>, limits: ResourceLimits
    ): TagWriteResult = applyTagProperties(handle, type, properties, limits,
        { session, tag, keys, values -> NativeBridge.nativeUpdateTagProperties(session, tag, keys, values) })

    public fun mergeTagProperties(
        handle: Long, type: AudioTagType, properties: Map<String, List<String>>, limits: ResourceLimits
    ): TagWriteResult = applyTagProperties(handle, type, properties, limits,
        { session, tag, keys, values -> NativeBridge.nativeMergeTagProperties(session, tag, keys, values) })

    public fun removeTagProperties(
        handle: Long, type: AudioTagType, keys: Set<String>, limits: ResourceLimits
    ): TagWriteResult {
        require(keys.size <= limits.maxTextFields) { "The property keys exceed maxTextFields." }
        val snapshot = LinkedHashSet<String>(keys.size).apply { keys.forEach {
            add(requireNotNull(it) { "Property keys must not be null." })
        } }
        validateProperties(snapshot.associateWith { emptyList() }, limits)
        return translate {
            toTagWriteResult(NativeBridge.nativeRemoveTagProperties(handle, type.name, snapshot.toTypedArray()))
        }
    }

    private fun applyTagProperties(
        handle: Long,
        type: AudioTagType,
        properties: Map<String, List<String>>,
        limits: ResourceLimits,
        operation: (Long, String, Array<String>, Array<Array<String>>) -> NativeWriteResult
    ): TagWriteResult {
        require(properties.size <= limits.maxTextFields) { "The metadata input exceeds maxTextFields." }
        val snapshot = LinkedHashMap<String, List<String>>(properties.size)
        properties.forEach { (key, values) ->
            snapshot[requireNotNull(key)] = requireNotNull(values).map { requireNotNull(it) }
        }
        validateProperties(snapshot, limits)
        validateTagPropertiesInput(type, snapshot)
        return translate {
            val entries = snapshot.entries.toList()
            val keys = Array(entries.size) { entries[it].key }
            val values = Array(entries.size) { entries[it].value.toTypedArray() }
            toTagWriteResult(operation(handle, type.name, keys, values))
        }
    }

    public fun removeTagUnsupportedProperties(
        handle: Long, type: AudioTagType, keys: Set<String>, limits: ResourceLimits
    ) {
        require(keys.size <= limits.maxTextFields) {
            "The unsupported property identifiers exceed maxTextFields."
        }
        val snapshot = LinkedHashSet<String>(keys.size).apply { keys.forEach {
            add(requireNotNull(it) { "Unsupported property identifiers must not be null." })
        } }
        validateTextEntries(snapshot, limits)
        if (snapshot.isNotEmpty()) translate {
            NativeBridge.nativeRemoveTagUnsupportedProperties(handle, type.name, snapshot.toTypedArray())
        }
    }

    public fun setProperties(
        handle: Long,
        properties: Map<String, List<String>>,
        limits: ResourceLimits
    ): TagWriteResult = applyProperties(
        handle, properties, limits,
        { session, keys, values -> NativeBridge.nativeSetProperties(session, keys, values) }
    )

    public fun updateProperties(
        handle: Long,
        properties: Map<String, List<String>>,
        limits: ResourceLimits
    ): TagWriteResult = applyProperties(
        handle, properties, limits,
        { session, keys, values -> NativeBridge.nativeUpdateProperties(session, keys, values) }
    )

    public fun mergeProperties(
        handle: Long,
        properties: Map<String, List<String>>,
        limits: ResourceLimits
    ): TagWriteResult = applyProperties(
        handle, properties, limits,
        { session, keys, values -> NativeBridge.nativeMergeProperties(session, keys, values) }
    )

    public fun removeProperties(
        handle: Long,
        keys: Set<String>,
        limits: ResourceLimits
    ): TagWriteResult {
        require(keys.size <= limits.maxTextFields) {
            "The property keys exceed maxTextFields."
        }
        val snapshot = LinkedHashSet<String>(keys.size)
        keys.forEach { key ->
            snapshot.add(requireNotNull(key) { "Property keys must not be null." })
        }
        validateProperties(snapshot.associateWith { emptyList() }, limits)
        return translate {
            val native = NativeBridge.nativeRemoveProperties(handle, snapshot.toTypedArray())
            toTagWriteResult(native)
        }
    }

    private fun applyProperties(
        handle: Long,
        properties: Map<String, List<String>>,
        limits: ResourceLimits,
        operation: (Long, Array<String>, Array<Array<String>>) -> NativeWriteResult
    ): TagWriteResult {
        require(properties.size <= limits.maxTextFields) {
            "The metadata input exceeds maxTextFields."
        }
        val snapshot = LinkedHashMap<String, List<String>>(properties.size)
        var entryCount = 0L
        properties.forEach { (key, values) ->
            val safeKey = requireNotNull(key) { "Property keys must not be null." }
            val safeValues = requireNotNull(values) { "Property value lists must not be null." }
            entryCount++
            require(entryCount <= limits.maxTextFields.toLong()) {
                "The metadata input exceeds maxTextFields."
            }
            require(safeValues.size.toLong() <= limits.maxTextFields.toLong() - entryCount) {
                "The metadata input exceeds maxTextFields."
            }
            entryCount += safeValues.size.toLong()
            snapshot[safeKey] = safeValues.map { value ->
                requireNotNull(value) { "Property values must not be null." }
            }
        }
        validateProperties(snapshot, limits)
        return translate {
            val entries = snapshot.entries.toList()
            val keys = Array(entries.size) { index -> entries[index].key }
            val values = Array(entries.size) { index -> entries[index].value.toTypedArray() }
            toTagWriteResult(operation(handle, keys, values))
        }
    }

    private fun toTagWriteResult(native: NativeWriteResult): TagWriteResult {
        val unhandled = LinkedHashMap<String, List<String>>(native.unhandledPropertyKeys.size)
        native.unhandledPropertyKeys.indices.forEach { index ->
            unhandled[native.unhandledPropertyKeys[index]] =
                Collections.unmodifiableList(native.unhandledPropertyValues[index].toList())
        }
        return TagWriteResult(unhandled, emptyList())
    }

    public fun removeUnsupportedProperties(handle: Long, keys: Set<String>, limits: ResourceLimits) {
        require(keys.size <= limits.maxTextFields) {
            "The unsupported property identifiers exceed maxTextFields."
        }
        val snapshot = LinkedHashSet<String>(keys.size)
        keys.forEach { key ->
            snapshot.add(requireNotNull(key) { "Unsupported property identifiers must not be null." })
        }
        validateTextEntries(snapshot, limits)
        if (snapshot.isEmpty()) return
        translate {
            NativeBridge.nativeRemoveUnsupportedProperties(handle, snapshot.toTypedArray())
        }
    }

    public fun complexPropertyKeys(handle: Long): List<String> = translate {
        Collections.unmodifiableList(NativeBridge.nativeGetComplexPropertyKeys(handle).toList())
    }

    public fun complexProperties(
        handle: Long,
        key: String,
        limits: ResourceLimits
    ): List<Map<String, ComplexValue>> {
        validateComplexKey(key, limits)
        return translate {
            val native = NativeBridge.nativeGetComplexProperties(handle, key)
            val budget = ComplexValidationBudget(limits)
            budget.addItems(native.size, 1)
            val snapshot = native.map { property ->
                val values = LinkedHashMap<String, ComplexValue>(property.keys.size)
                budget.addItems(property.keys.size, 2)
                property.keys.indices.forEach { index ->
                    val mapKey = property.keys[index]
                    budget.validateText(mapKey, "A complex-property map key")
                    require(!values.containsKey(mapKey)) {
                        "TagLib returned duplicate complex-property map keys."
                    }
                    values[mapKey] = fromNativeComplexValue(property.values[index], budget, 3)
                }
                Collections.unmodifiableMap(values)
            }
            if (key.equals("PICTURE", ignoreCase = true)) {
                validateArtworkRecords(snapshot, limits)
            }
            Collections.unmodifiableList(snapshot)
        }
    }

    internal fun validateTagPropertiesInput(
        type: AudioTagType,
        properties: Map<String, List<String>>,
        limits: ResourceLimits
    ) {
        validatePropertiesInput(properties, limits)
        validateTagPropertiesInput(type, properties)
    }

    private fun validateTagPropertiesInput(
        type: AudioTagType,
        properties: Map<String, List<String>>
    ) {
        if (type != AudioTagType.ID3V1) return

        properties.forEach { (key, values) ->
            val value = values.firstOrNull { it.isNotEmpty() } ?: return@forEach
            val normalizedKey = key.uppercase(java.util.Locale.ROOT)
            val maximumBytes = when (normalizedKey) {
                "TITLE", "ARTIST", "ALBUM" -> 30
                "COMMENT" -> 28
                "DATE" -> 4
                "TRACKNUMBER" -> 3
                "GENRE" -> 1
                else -> return@forEach
            }

            when (normalizedKey) {
                "DATE" -> {
                    require(value.length <= maximumBytes && value.all { it in '0'..'9' }) {
                        "ID3v1 DATE must contain at most four ASCII digits."
                    }
                    val year = value.toIntOrNull()
                    require(year != null && year in 0..9999) {
                        "ID3v1 DATE must be between 0 and 9999."
                    }
                }
                "TRACKNUMBER" -> {
                    require(value.all { it in '0'..'9' }) {
                        "ID3v1 TRACKNUMBER must be an unsigned decimal number."
                    }
                    val track = value.toIntOrNull()
                    require(track != null && track in 1..255) {
                        "ID3v1 TRACKNUMBER must be between 1 and 255."
                    }
                }
                "GENRE" -> {
                    require(Id3v1Genres.indexOf(value) != null) {
                        "ID3v1 GENRE must use a canonical TagLib ID3v1 genre name; use setId3v1GenreNumber for numeric values."
                    }
                }
                else -> {
                    val encoder = Charsets.ISO_8859_1.newEncoder()
                    require(encoder.canEncode(value)) {
                        "ID3v1 $normalizedKey must be representable in ISO-8859-1."
                    }
                    val byteCount = value.toByteArray(Charsets.ISO_8859_1).size
                    require(byteCount <= maximumBytes) {
                        "ID3v1 $normalizedKey exceeds its $maximumBytes-byte limit."
                    }
                }
            }
        }
    }

    internal fun validatePropertiesInput(
        properties: Map<String, List<String>>,
        limits: ResourceLimits
    ) {
        require(properties.size <= limits.maxTextFields) {
            "The metadata input exceeds maxTextFields."
        }
        validateProperties(properties, limits)
    }

    internal fun validatePropertyKeysInput(keys: Set<String>, limits: ResourceLimits) {
        require(keys.size <= limits.maxTextFields) { "The property keys exceed maxTextFields." }
        validateProperties(keys.associateWith { emptyList() }, limits)
    }

    internal fun validateUnsupportedKeysInput(keys: Set<String>, limits: ResourceLimits) {
        require(keys.size <= limits.maxTextFields) {
            "The unsupported property identifiers exceed maxTextFields."
        }
        validateTextEntries(keys, limits)
    }

    internal fun validateArtworkInput(input: ArtworkInput, limits: ResourceLimits) {
        require(input.sizeBytes > 0L) { "Artwork data must not be empty." }
        require(input.sizeBytes <= limits.maxArtworkBytes) {
            "Artwork data exceeds maxArtworkBytes."
        }
        require(input.sizeBytes <= limits.maxTotalArtworkBytes) {
            "Artwork data exceeds maxTotalArtworkBytes."
        }

        val budget = ComplexValidationBudget(limits)
        budget.addItems(1, 1)
        budget.addItems(8, 2)
        val nativePictureType = input.nativeType ?: input.type.toNativePictureType()
        listOf(
            "data", "mimeType", "description", "pictureType",
            "width", "height", "colorDepth", "numColors"
        ).forEach { budget.validateText(it, "A PICTURE field name") }
        validateArtworkMime(input.mimeType, limits, budget)
        validateArtworkDescription(input.description.orEmpty(), limits, budget)
        budget.validateText(nativePictureType, "A picture type")
        budget.addBytes(input.sizeBytes.toInt(), "Artwork data")
    }

    internal fun validateComplexPropertiesInput(
        key: String,
        values: List<Map<String, ComplexValue>>,
        limits: ResourceLimits
    ) {
        validateComplexKey(key, limits)
        if (key.equals("PICTURE", ignoreCase = true)) {
            validateArtworkRecords(values, limits, validateForWrite = true)
        }
        val budget = ComplexValidationBudget(limits)
        budget.addItems(values.size, 1)
        values.forEach { property ->
            require(property.size <= limits.containerLimits.maxContainerItemsPerLevel) {
                "A complex-property map exceeds maxContainerItemsPerLevel."
            }
            budget.addItems(property.size, 2)
            property.forEach { (mapKey, value) ->
                budget.validateText(mapKey, "A complex-property map key")
                toNativeComplexValue(value, budget, 3)
            }
        }
    }

    private fun validateArtworkRecords(
        values: List<Map<String, ComplexValue>>,
        limits: ResourceLimits,
        validateForWrite: Boolean = false
    ) {
        require(values.size <= limits.maxArtworkCount) {
            "Artwork records exceed maxArtworkCount."
        }
        var totalArtworkBytes = 0L
        values.forEach { record ->
            val data = record["data"] as? ComplexValue.BytesValue
                ?: throw IllegalArgumentException("Every PICTURE record must contain binary data.")
            val size = data.sizeBytes.toLong()
            if (validateForWrite) {
                require(size > 0L) { "Artwork data must not be empty." }
                val mimeType = when (val value = record["mimeType"]) {
                    null -> ""
                    is ComplexValue.StringValue -> value.value
                    else -> throw IllegalArgumentException("A PICTURE MIME type must be a string.")
                }
                require(mimeType.length <= limits.maxArtworkMimeBytes
                        && mimeType.toByteArray(Charsets.UTF_8).size <= limits.maxArtworkMimeBytes) {
                    "An artwork MIME type exceeds maxArtworkMimeBytes."
                }
                val description = when (val value = record["description"]) {
                    null -> ""
                    is ComplexValue.StringValue -> value.value
                    else -> throw IllegalArgumentException("A PICTURE description must be a string.")
                }
                validateArtworkDescription(description, limits)
            }
            require(size <= limits.maxArtworkBytes) {
                "An artwork record exceeds maxArtworkBytes."
            }
            require(size <= limits.maxTotalArtworkBytes - totalArtworkBytes) {
                "Artwork records exceed maxTotalArtworkBytes."
            }
            totalArtworkBytes += size
        }
    }

    private fun validateArtworkMime(
        value: String,
        limits: ResourceLimits,
        budget: ComplexValidationBudget? = null
    ) {
        require(value.length <= limits.maxArtworkMimeBytes) {
            "mimeType exceeds maxArtworkMimeBytes."
        }
        require(IMAGE_MIME_TYPE.matches(value)) {
            "mimeType must be a valid image media type."
        }
        val byteCount = value.toByteArray(Charsets.UTF_8).size
        require(byteCount <= limits.maxArtworkMimeBytes) {
            "mimeType exceeds maxArtworkMimeBytes."
        }
        budget?.validateText(value, "An artwork MIME type")
    }

    private fun validateArtworkDescription(
        value: String,
        limits: ResourceLimits,
        budget: ComplexValidationBudget? = null
    ) {
        require(value.length <= limits.maxArtworkDescriptionBytes) {
            "Artwork description exceeds maxArtworkDescriptionBytes."
        }
        val byteCount = value.toByteArray(Charsets.UTF_8).size
        require(byteCount <= limits.maxArtworkDescriptionBytes) {
            "Artwork description exceeds maxArtworkDescriptionBytes."
        }
        budget?.validateText(value, "An artwork description")
    }

    public fun setComplexProperties(
        handle: Long,
        key: String,
        values: List<Map<String, ComplexValue>>,
        limits: ResourceLimits
    ): Boolean {
        validateComplexPropertiesInput(key, values, limits)
        val budget = ComplexValidationBudget(limits)
        budget.addItems(values.size, 1)
        val snapshot = values.map { property ->
            require(property.size <= limits.containerLimits.maxContainerItemsPerLevel) {
                "A complex-property map exceeds maxContainerItemsPerLevel."
            }
            budget.addItems(property.size, 2)
            val keys = ArrayList<String>(property.size)
            val nativeValues = ArrayList<NativeComplexValue>(property.size)
            property.forEach { (mapKey, value) ->
                budget.validateText(mapKey, "A complex-property map key")
                keys.add(mapKey)
                nativeValues.add(toNativeComplexValue(value, budget, 3))
            }
            NativeComplexProperty(keys.toTypedArray(), nativeValues.toTypedArray())
        }
        return translate {
            NativeBridge.nativeSetComplexProperties(handle, key, snapshot.toTypedArray())
        }
    }

    public fun tagComplexPropertyKeys(handle: Long, type: AudioTagType): List<String> =
        translate {
            Collections.unmodifiableList(
                NativeBridge.nativeGetTagComplexPropertyKeys(handle, type.name).toList()
            )
        }

    public fun tagComplexProperties(
        handle: Long, type: AudioTagType, key: String, limits: ResourceLimits
    ): List<Map<String, ComplexValue>> {
        validateComplexKey(key, limits)
        return translate {
            val native = NativeBridge.nativeGetTagComplexProperties(handle, type.name, key)
            val budget = ComplexValidationBudget(limits)
            budget.addItems(native.size, 1)
            val snapshot = native.map { property ->
                val values = LinkedHashMap<String, ComplexValue>(property.keys.size)
                budget.addItems(property.keys.size, 2)
                property.keys.indices.forEach { index ->
                    val mapKey = property.keys[index]
                    budget.validateText(mapKey, "A complex-property map key")
                    require(!values.containsKey(mapKey)) {
                        "TagLib returned duplicate complex-property map keys."
                    }
                    values[mapKey] = fromNativeComplexValue(property.values[index], budget, 3)
                }
                Collections.unmodifiableMap(values)
            }
            if (key.equals("PICTURE", ignoreCase = true)) {
                validateArtworkRecords(snapshot, limits)
            }
            Collections.unmodifiableList(snapshot)
        }
    }

    public fun setTagComplexProperties(
        handle: Long, type: AudioTagType, key: String,
        values: List<Map<String, ComplexValue>>, limits: ResourceLimits
    ): Boolean {
        validateComplexPropertiesInput(key, values, limits)
        val budget = ComplexValidationBudget(limits)
        budget.addItems(values.size, 1)
        val snapshot = values.map { property ->
            require(property.size <= limits.containerLimits.maxContainerItemsPerLevel) {
                "A complex-property map exceeds maxContainerItemsPerLevel."
            }
            budget.addItems(property.size, 2)
            val keys = ArrayList<String>(property.size)
            val nativeValues = ArrayList<NativeComplexValue>(property.size)
            property.forEach { (mapKey, value) ->
                budget.validateText(mapKey, "A complex-property map key")
                keys.add(mapKey)
                nativeValues.add(toNativeComplexValue(value, budget, 3))
            }
            NativeComplexProperty(keys.toTypedArray(), nativeValues.toTypedArray())
        }
        return translate {
            NativeBridge.nativeSetTagComplexProperties(
                handle, type.name, key, snapshot.toTypedArray()
            )
        }
    }

    private fun validateComplexKey(key: String, limits: ResourceLimits) {
        require(key.isNotEmpty()) { "Complex-property keys must not be empty." }
        ComplexValidationBudget(limits).validateText(key, "A complex-property key")
    }

    private class ComplexValidationBudget(private val limits: ResourceLimits) {
        private var totalBytes = 0L
        private var textFields = 0L
        private var totalItems = 0L

        public fun validateText(value: String, description: String) {
            require('\u0000' !in value) { "$description must not contain a NUL character." }
            var index = 0
            while (index < value.length) {
                when {
                    value[index].isHighSurrogate() -> {
                        require(index + 1 < value.length && value[index + 1].isLowSurrogate()) {
                            "$description contains malformed Unicode."
                        }
                        index += 2
                    }
                    value[index].isLowSurrogate() ->
                        throw IllegalArgumentException("$description contains malformed Unicode.")
                    else -> index++
                }
            }
            val bytes = value.toByteArray(Charsets.UTF_8).size.toLong()
            require(bytes <= limits.maxTextFieldBytes.toLong()) {
                "$description exceeds maxTextFieldBytes."
            }
            require(bytes <= limits.maxMetadataBytes - totalBytes) {
                "Complex-property data exceeds maxMetadataBytes."
            }
            totalBytes += bytes
            textFields++
            require(textFields <= limits.maxTextFields.toLong()) {
                "Complex-property data exceeds maxTextFields."
            }
        }

        public fun addBytes(size: Int, description: String) {
            val bytes = size.toLong()
            require(bytes <= limits.maxMetadataBytes - totalBytes) {
                "$description exceeds maxMetadataBytes."
            }
            totalBytes += bytes
        }

        public fun addItems(count: Int, depth: Int) {
            require(depth <= limits.containerLimits.maxContainerDepth) {
                "Complex-property data exceeds maxContainerDepth."
            }
            require(count <= limits.containerLimits.maxContainerItemsPerLevel) {
                "A complex-property container exceeds maxContainerItemsPerLevel."
            }
            totalItems += count.toLong()
            require(totalItems <= limits.containerLimits.maxTotalContainerItems.toLong()) {
                "Complex-property data exceeds maxTotalContainerItems."
            }
        }
    }

    private fun toNativeComplexValue(
        value: ComplexValue,
        budget: ComplexValidationBudget,
        depth: Int
    ): NativeComplexValue {
        require(depth <= 256) { "Complex-property nesting is too deep." }
        return when (value) {
            ComplexValue.VoidValue -> NativeComplexValue(
                NativeComplexValue.VOID, false, 0L, 0.0, null, null, null, null, null, null, null
            )
            is ComplexValue.BooleanValue -> NativeComplexValue(
                NativeComplexValue.BOOLEAN, value.value, 0L, 0.0, null, null, null, null, null, null, null
            )
            is ComplexValue.IntValue -> NativeComplexValue(
                NativeComplexValue.INT, false, value.value.toLong(), 0.0, null, null, null, null, null, null, null
            )
            is ComplexValue.UIntValue -> NativeComplexValue(
                NativeComplexValue.UINT, false, value.value.toLong(), 0.0, null, null, null, null, null, null, null
            )
            is ComplexValue.LongValue -> NativeComplexValue(
                NativeComplexValue.LONG, false, value.value, 0.0, null, null, null, null, null, null, null
            )
            is ComplexValue.ULongValue -> NativeComplexValue(
                NativeComplexValue.ULONG, false, value.value.toLong(), 0.0, null, null, null, null, null, null, null
            )
            is ComplexValue.DoubleValue -> NativeComplexValue(
                NativeComplexValue.DOUBLE, false, 0L, value.value, null, null, null, null, null, null, null
            )
            is ComplexValue.StringValue -> {
                budget.validateText(value.value, "A complex-property string")
                NativeComplexValue(
                    NativeComplexValue.STRING, false, 0L, 0.0, value.value,
                    null, null, null, null, null, null
                )
            }
            is ComplexValue.StringListValue -> {
                budget.addItems(value.values.size, depth + 1)
                value.values.forEach { budget.validateText(it, "A complex-property string") }
                NativeComplexValue(
                    NativeComplexValue.STRING_LIST, false, 0L, 0.0, null,
                    value.values.toTypedArray(), null, null, null, null, null
                )
            }
            is ComplexValue.BytesValue -> {
                val bytes = value.transportBytes
                budget.addBytes(bytes.size, "A complex-property binary value")
                NativeComplexValue(
                    NativeComplexValue.BYTES, false, 0L, 0.0, null,
                    null, bytes, null, null, null, null
                )
            }
            is ComplexValue.BytesListValue -> {
                val bytes = value.values
                budget.addItems(bytes.size, depth + 1)
                bytes.forEach { budget.addBytes(it.size, "A complex-property binary value") }
                NativeComplexValue(
                    NativeComplexValue.BYTES_LIST, false, 0L, 0.0, null,
                    null, null, bytes.toTypedArray(), null, null, null
                )
            }
            is ComplexValue.ListValue -> {
                budget.addItems(value.values.size, depth + 1)
                NativeComplexValue(
                    NativeComplexValue.LIST, false, 0L, 0.0, null,
                    null, null, null,
                    value.values.map { toNativeComplexValue(it, budget, depth + 1) }.toTypedArray(),
                    null, null
                )
            }
            is ComplexValue.MapValue -> {
                budget.addItems(value.values.size, depth + 1)
                val keys = ArrayList<String>(value.values.size)
                val mapped = ArrayList<NativeComplexValue>(value.values.size)
                value.values.forEach { (mapKey, mapValue) ->
                    budget.validateText(mapKey, "A complex-property map key")
                    keys.add(mapKey)
                    mapped.add(toNativeComplexValue(mapValue, budget, depth + 1))
                }
                NativeComplexValue(
                    NativeComplexValue.MAP, false, 0L, 0.0, null,
                    null, null, null, null, keys.toTypedArray(), mapped.toTypedArray()
                )
            }
        }
    }

    private fun fromNativeComplexValue(
        native: NativeComplexValue,
        budget: ComplexValidationBudget,
        depth: Int
    ): ComplexValue {
        require(depth <= 256) { "TagLib returned excessively nested complex-property data." }
        return when (native.type) {
            NativeComplexValue.VOID -> ComplexValue.VoidValue
            NativeComplexValue.BOOLEAN -> ComplexValue.BooleanValue(native.booleanValue)
            NativeComplexValue.INT -> ComplexValue.IntValue(native.integerValue.toInt())
            NativeComplexValue.UINT -> ComplexValue.UIntValue(native.integerValue.toUInt())
            NativeComplexValue.LONG -> ComplexValue.LongValue(native.integerValue)
            NativeComplexValue.ULONG -> ComplexValue.ULongValue(native.integerValue.toULong())
            NativeComplexValue.DOUBLE -> ComplexValue.DoubleValue(native.decimalValue)
            NativeComplexValue.STRING -> {
                val value = requireNotNull(native.stringValue)
                budget.validateText(value, "A complex-property string")
                ComplexValue.StringValue(value)
            }
            NativeComplexValue.STRING_LIST -> {
                val values = requireNotNull(native.stringValues).toList()
                budget.addItems(values.size, depth + 1)
                values.forEach { budget.validateText(it, "A complex-property string") }
                ComplexValue.StringListValue(values)
            }
            NativeComplexValue.BYTES -> {
                val bytes = requireNotNull(native.bytesValue)
                budget.addBytes(bytes.size, "A complex-property binary value")
                ComplexValue.BytesValue(bytes)
            }
            NativeComplexValue.BYTES_LIST -> {
                val values = requireNotNull(native.bytesValues).toList()
                budget.addItems(values.size, depth + 1)
                values.forEach { budget.addBytes(it.size, "A complex-property binary value") }
                ComplexValue.BytesListValue(values)
            }
            NativeComplexValue.LIST -> {
                val values = requireNotNull(native.listValues).toList()
                budget.addItems(values.size, depth + 1)
                ComplexValue.ListValue(values.map { fromNativeComplexValue(it, budget, depth + 1) })
            }
            NativeComplexValue.MAP -> {
                val keys = requireNotNull(native.mapKeys)
                val values = requireNotNull(native.mapValues)
                require(keys.size == values.size) { "TagLib returned an invalid complex-property map." }
                budget.addItems(keys.size, depth + 1)
                val result = LinkedHashMap<String, ComplexValue>(keys.size)
                keys.indices.forEach { index ->
                    budget.validateText(keys[index], "A complex-property map key")
                    require(!result.containsKey(keys[index])) {
                        "TagLib returned duplicate complex-property map keys."
                    }
                    result[keys[index]] = fromNativeComplexValue(values[index], budget, depth + 1)
                }
                ComplexValue.MapValue(result)
            }
            else -> throw IllegalStateException("TagLib returned an unknown Variant type ${native.type}.")
        }
    }

    public fun artworkInfo(handle: Long): List<ArtworkInfo> {
        return translate {
            val nativeItems = NativeBridge.nativeGetArtworkInfo(handle)
            Collections.unmodifiableList(nativeItems.map { native ->
                ArtworkInfo(
                    index = native.index,
                    sizeBytes = native.sizeBytes,
                    mimeType = native.mimeType,
                    description = native.description,
                    type = PictureType.fromNative(native.pictureType),
                    nativeType = native.pictureType,
                    width = native.width.takeIf { it > 0 },
                    height = native.height.takeIf { it > 0 },
                    colorDepth = native.colorDepth.takeIf { it > 0 },
                    numberOfColors = native.numberOfColors.takeIf { it > 0 }
                )
            })
        }
    }

    public fun artwork(handle: Long, index: Int): EmbeddedPicture {
        require(index >= 0) { "Artwork index must not be negative." }
        return translate {
            val native = NativeBridge.nativeGetArtwork(handle, index)
                ?: throw IndexOutOfBoundsException("No embedded picture exists at index $index.")
            val info = ArtworkInfo(
                index = native.index,
                sizeBytes = native.data.size.toLong(),
                mimeType = native.mimeType,
                description = native.description,
                type = PictureType.fromNative(native.pictureType),
                nativeType = native.pictureType,
                width = native.width.takeIf { it > 0 },
                height = native.height.takeIf { it > 0 },
                colorDepth = native.colorDepth.takeIf { it > 0 },
                numberOfColors = native.numberOfColors.takeIf { it > 0 }
            )
            EmbeddedPicture.fromNativeData(info, native.data)
        }
    }

    public fun ioMetrics(handle: Long): TagSessionMetrics {
        return translate {
            val native = NativeBridge.nativeGetIoMetrics(handle)
            TagSessionMetrics(
                bytesRead = native.bytesRead,
                readCalls = native.readCalls,
                seekCalls = native.seekCalls,
                containerElements = native.containerElements,
                maxContainerDepthReached = native.maxContainerDepthReached,
                decompressionOperations = native.decompressionOperations,
                compressedInputBytes = native.compressedInputBytes,
                expandedOutputBytes = native.expandedOutputBytes,
                artworkCount = native.artworkCount,
                artworkBytesTransferred = native.artworkBytesTransferred
            )
        }
    }

    public fun save(handle: Long): Boolean = translate {
        NativeBridge.nativeSave(handle, 0, 0)
    }

    public fun save(handle: Long, style: MatroskaWriteStyle): Boolean {
        val nativeStyle = style.ordinal + 1
        return translate { NativeBridge.nativeSave(handle, 0, nativeStyle) }
    }

    public fun save(handle: Long, version: Id3v2WriteVersion): Boolean {
        val nativeVersion = when (version) {
            Id3v2WriteVersion.V2_3 -> 3
            Id3v2WriteVersion.V2_4 -> 4
        }
        return translate { NativeBridge.nativeSave(handle, nativeVersion, 0) }
    }

    public fun invalidateWriteState(handle: Long) {
        translate { NativeBridge.nativeInvalidateWriteState(handle) }
    }

    public fun isWriteFailed(handle: Long): Boolean = translate {
        NativeBridge.nativeIsWriteFailed(handle)
    }

    /** Returns 0 OPEN, 1 DIRTY, 2 SAVED, 3 WRITE_FAILED_REQUIRES_REOPEN. */
    public fun lifecycleState(handle: Long): Int = translate {
        NativeBridge.nativeGetLifecycleState(handle)
    }

    public fun publish(
        handle: Long,
        directoryFileDescriptor: Int,
        destinationName: String,
        temporaryName: String
    ): Int {
        require(directoryFileDescriptor >= 0) { "The publication directory descriptor must be valid." }
        require(destinationName.isNotEmpty() && '/' !in destinationName) {
            "The local destination name is invalid."
        }
        require(temporaryName.isNotEmpty() && '/' !in temporaryName) {
            "The publication temporary name is invalid."
        }
        return translate {
            NativeBridge.nativePublish(
                handle, directoryFileDescriptor, destinationName, temporaryName
            )
        }
    }

    public fun publishContentUri(handle: Long, destinationFileDescriptor: Int): Int {
        require(destinationFileDescriptor >= 0) {
            "The content destination descriptor must be valid."
        }
        return translate {
            NativeBridge.nativePublishContentUri(handle, destinationFileDescriptor)
        }
    }

    public fun close(handle: Long) {
        translate {
            NativeBridge.nativeClose(handle)
        }
    }

    private inline fun <T> translate(operation: () -> T): T {
        return try {
            operation()
        } catch (cause: NativeTagLibException) {
            throw NativeExceptionMapper.toPublic(cause)
        }
    }

    private fun validateProperties(
        properties: Map<String, List<String>>,
        limits: ResourceLimits
    ) {
        val canonicalKeys = HashSet<String>(properties.size)
        var fieldCount = 0L
        var totalBytes = 0L

        fun validateText(value: String, description: String) {
            require(value.length <= limits.maxTextFieldBytes) {
                "$description exceeds maxTextFieldBytes."
            }
            require('\u0000' !in value) { "$description must not contain a NUL character." }
            var index = 0
            while (index < value.length) {
                val character = value[index]
                when {
                    character.isHighSurrogate() -> {
                        require(index + 1 < value.length && value[index + 1].isLowSurrogate()) {
                            "$description contains malformed Unicode."
                        }
                        index += 2
                    }
                    character.isLowSurrogate() ->
                        throw IllegalArgumentException("$description contains malformed Unicode.")
                    else -> index++
                }
            }

            val byteCount = value.toByteArray(Charsets.UTF_8).size.toLong()
            require(byteCount <= limits.maxTextFieldBytes.toLong()) {
                "$description exceeds maxTextFieldBytes."
            }
            require(totalBytes <= limits.maxMetadataBytes - byteCount) {
                "The metadata input exceeds maxMetadataBytes."
            }
            totalBytes += byteCount
            fieldCount++
            require(fieldCount <= limits.maxTextFields.toLong()) {
                "The metadata input exceeds maxTextFields."
            }
        }

        properties.forEach { (key, values) ->
            require(key.isNotEmpty()) { "Property keys must not be empty." }
            validateText(key, "A property key")
            require(canonicalKeys.add(key.uppercase(java.util.Locale.ROOT))) {
                "Property keys must be unique without regard to case."
            }
            values.forEach { value -> validateText(value, "A property value") }
        }
    }

    private fun validateTextEntries(values: Set<String>, limits: ResourceLimits) {
        var fieldCount = 0L
        var totalBytes = 0L
        values.forEach { value ->
            require(value.isNotEmpty()) { "Unsupported property identifiers must not be empty." }
            require(value.length <= limits.maxTextFieldBytes) {
                "An unsupported property identifier exceeds maxTextFieldBytes."
            }
            require('\u0000' !in value) { "Unsupported property identifiers must not contain a NUL character." }
            var index = 0
            while (index < value.length) {
                val character = value[index]
                when {
                    character.isHighSurrogate() -> {
                        require(index + 1 < value.length && value[index + 1].isLowSurrogate()) {
                            "An unsupported property identifier contains malformed Unicode."
                        }
                        index += 2
                    }
                    character.isLowSurrogate() ->
                        throw IllegalArgumentException(
                            "An unsupported property identifier contains malformed Unicode."
                        )
                    else -> index++
                }
            }
            val byteCount = value.toByteArray(Charsets.UTF_8).size.toLong()
            require(byteCount <= limits.maxTextFieldBytes.toLong()) {
                "An unsupported property identifier exceeds maxTextFieldBytes."
            }
            require(totalBytes <= limits.maxMetadataBytes - byteCount) {
                "The unsupported property identifiers exceed maxMetadataBytes."
            }
            totalBytes += byteCount
            fieldCount++
            require(fieldCount <= limits.maxTextFields.toLong()) {
                "The unsupported property identifiers exceed maxTextFields."
            }
        }
    }
}

internal data class TagMetadataSnapshot(
    val properties: Map<String, List<String>>,
    val unsupportedData: List<String>
)
