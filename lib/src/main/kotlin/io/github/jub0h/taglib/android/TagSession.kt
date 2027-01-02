package io.github.jub0h.taglib.android

import android.os.ParcelFileDescriptor
import android.system.ErrnoException
import android.system.Os
import android.system.OsConstants
import android.util.Log
import io.github.jub0h.taglib.android.ape.ApeAudioProperties
import io.github.jub0h.taglib.android.ape.ApeFileInfo
import io.github.jub0h.taglib.android.ape.ApeItem
import io.github.jub0h.taglib.android.ape.ApeItemValue
import io.github.jub0h.taglib.android.ape.ApeTagInfo
import io.github.jub0h.taglib.android.artwork.ArtworkFormatDetails
import io.github.jub0h.taglib.android.artwork.ArtworkInfo
import io.github.jub0h.taglib.android.artwork.ArtworkInput
import io.github.jub0h.taglib.android.artwork.EmbeddedPicture
import io.github.jub0h.taglib.android.artwork.toComplexProperty
import io.github.jub0h.taglib.android.asf.AsfAttribute
import io.github.jub0h.taglib.android.asf.AsfAttributeValue
import io.github.jub0h.taglib.android.asf.AsfAudioProperties
import io.github.jub0h.taglib.android.core.BatchReadResult
import io.github.jub0h.taglib.android.core.AudioCapability
import io.github.jub0h.taglib.android.core.AudioFormat
import io.github.jub0h.taglib.android.core.AudioFormatInfo
import io.github.jub0h.taglib.android.core.AudioProperties
import io.github.jub0h.taglib.android.core.AudioTag
import io.github.jub0h.taglib.android.core.AudioTagSnapshot
import io.github.jub0h.taglib.android.core.AudioTagType
import io.github.jub0h.taglib.android.core.ComplexValue
import io.github.jub0h.taglib.android.capability.AudioFileReader
import io.github.jub0h.taglib.android.capability.MetadataEditor
import io.github.jub0h.taglib.android.capability.PublicationSession
import io.github.jub0h.taglib.android.diagnostics.TagSessionMetrics
import io.github.jub0h.taglib.android.flac.FlacAudioProperties
import io.github.jub0h.taglib.android.flac.FlacMetadataInfo
import io.github.jub0h.taglib.android.id3.v1.Id3v1TagInfo
import io.github.jub0h.taglib.android.id3.v1.Id3v1Version
import io.github.jub0h.taglib.android.id3.v2.Id3v2FrameInfo
import io.github.jub0h.taglib.android.id3.v2.Id3v2TagInfo
import io.github.jub0h.taglib.android.id3.v2.Id3v2TypedFrame
import io.github.jub0h.taglib.android.id3.v2.Id3v2WriteVersion
import io.github.jub0h.taglib.android.internal.jni.Id3v2TypedFrameCodec
import io.github.jub0h.taglib.android.internal.NativeSessionAdapter
import io.github.jub0h.taglib.android.internal.publication.ContentUriPublicationTarget
import io.github.jub0h.taglib.android.internal.publication.LocalPublicationTarget
import io.github.jub0h.taglib.android.internal.publication.WorkingCopy
import io.github.jub0h.taglib.android.matroska.MatroskaAttachment
import io.github.jub0h.taglib.android.matroska.MatroskaAttachmentInput
import io.github.jub0h.taglib.android.matroska.MatroskaAudioProperties
import io.github.jub0h.taglib.android.matroska.MatroskaChapterEdition
import io.github.jub0h.taglib.android.matroska.MatroskaCuePoint
import io.github.jub0h.taglib.android.matroska.MatroskaEbmlSnapshot
import io.github.jub0h.taglib.android.matroska.MatroskaReadStyle
import io.github.jub0h.taglib.android.matroska.MatroskaSeekHeadEntry
import io.github.jub0h.taglib.android.matroska.MatroskaSimpleTag
import io.github.jub0h.taglib.android.matroska.MatroskaTrack
import io.github.jub0h.taglib.android.matroska.MatroskaWriteStyle
import io.github.jub0h.taglib.android.mp4.Mp4Atom
import io.github.jub0h.taglib.android.mp4.Mp4AudioProperties
import io.github.jub0h.taglib.android.mp4.Mp4Chapter
import io.github.jub0h.taglib.android.mp4.Mp4ChapterList
import io.github.jub0h.taglib.android.mp4.Mp4ChapterSystem
import io.github.jub0h.taglib.android.mp4.Mp4CoverArt
import io.github.jub0h.taglib.android.mp4.Mp4CoverArtValue
import io.github.jub0h.taglib.android.mp4.Mp4Item
import io.github.jub0h.taglib.android.mp4.Mp4ItemHandler
import io.github.jub0h.taglib.android.mp4.Mp4ItemValue
import io.github.jub0h.taglib.android.preservation.MetadataPreservationEntry
import io.github.jub0h.taglib.android.preservation.MetadataPreservationKind
import io.github.jub0h.taglib.android.preservation.MetadataPreservationLimitation
import io.github.jub0h.taglib.android.preservation.MetadataPreservationReport
import io.github.jub0h.taglib.android.preservation.MetadataPreservationState
import io.github.jub0h.taglib.android.mpeg.MpegAudioProperties
import io.github.jub0h.taglib.android.ogg.OggContainerInfo
import io.github.jub0h.taglib.android.ogg.OggPageData
import io.github.jub0h.taglib.android.publication.PublishMode
import io.github.jub0h.taglib.android.publication.TagPublicationResult
import io.github.jub0h.taglib.android.publication.SavePlan
import io.github.jub0h.taglib.android.publication.TagSessionState
import io.github.jub0h.taglib.android.publication.TagWriteOperationResult
import io.github.jub0h.taglib.android.publication.TagWriteOperationStatus
import io.github.jub0h.taglib.android.publication.TagWriteResult
import io.github.jub0h.taglib.android.publication.TagWriteTransaction
import io.github.jub0h.taglib.android.publication.TagWriteTransactionResult
import io.github.jub0h.taglib.android.riff.AiffAudioProperties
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
import java.io.Closeable
import java.io.IOException
import java.lang.ref.PhantomReference
import java.lang.ref.ReferenceQueue
import java.security.MessageDigest
import java.util.Collections
import java.util.UUID
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.atomic.AtomicBoolean

/**
 * Represents an opened audio source, its native TagLib parser, an optional
 * private working copy created for Context-based openings, and the publication
 * strategy associated with the original source.
 *
 * Every operation is serialized with close(). Native code additionally
 * protects the opaque handle against calls that race with handle removal.
 * Metadata access, mutation, saving, and publication are synchronous and must
 * not run on the Android main thread. Mutations and save affect only a private
 * Working Copy; publish explicitly writes that copy to the original destination.
 */
public class TagSession internal constructor(
    private val parcelFileDescriptor: ParcelFileDescriptor,
    options: OpenOptions,
    internal val workingCopy: WorkingCopy?,
    private val publicationTarget: LocalPublicationTarget?,
    private val contentUriPublicationTarget: ContentUriPublicationTarget?
) : Closeable, AudioTag, AudioFileReader, MetadataEditor, PublicationSession {

    private val lock = Any()
    private val mp4AtomSnapshotOwner = Any()
    private val resourceLimits = options.resourceLimits
    private var closed = false
    private var publishFailureRetryable = false
    private val nativeHandle: Long
    private val cleanupSession: () -> Throwable?

    init {
        var openedNativeHandle = 0L
        var cleanupAction: TagSessionCleanupAction? = null

        try {
            openedNativeHandle = NativeSessionAdapter.open(
                sourceFileDescriptor = parcelFileDescriptor.fd,
                workingCopyFileDescriptor = workingCopy?.parcelFileDescriptor?.fd ?: -1,
                expectedSourceVersion = workingCopy?.sourceVersion,
                options = options
            )
            check(openedNativeHandle != 0L) {
                "The native backend returned an invalid session handle."
            }
            nativeHandle = openedNativeHandle

            val action = TagSessionCleanupAction(
                nativeHandle = openedNativeHandle,
                sourceDescriptor = parcelFileDescriptor,
                workingCopy = workingCopy,
                publicationTarget = publicationTarget,
                contentUriPublicationTarget = contentUriPublicationTarget
            )
            cleanupAction = action
            cleanupSession = TagSessionCleanupRegistry.register(this, action)
        } catch (failure: Throwable) {
            val action = cleanupAction ?: TagSessionCleanupAction(
                nativeHandle = openedNativeHandle,
                sourceDescriptor = parcelFileDescriptor,
                workingCopy = workingCopy,
                publicationTarget = publicationTarget,
                contentUriPublicationTarget = contentUriPublicationTarget
            )
            action.cleanup()?.let(failure::addSuppressed)
            throw failure
        }
    }

    /**
     * Indicates whether this session has been closed.
     */
    public val isClosed: Boolean
        get() = synchronized(lock) { closed }

    /** Current lifecycle state of this session and its private Working Copy. */
    override public val state: TagSessionState
        get() = synchronized(lock) {
            if (closed) {
                return@synchronized TagSessionState.CLOSED
            }
            if (publishFailureRetryable) {
                return@synchronized TagSessionState.PUBLISH_FAILED_RETRYABLE
            }
            when (NativeSessionAdapter.lifecycleState(nativeHandle)) {
                0 -> TagSessionState.OPEN
                1 -> TagSessionState.DIRTY
                2 -> TagSessionState.SAVED
                3 -> TagSessionState.WRITE_FAILED_REQUIRES_REOPEN
                else -> TagSessionState.CLOSED
            }
        }

    /**
     * Returns a conservative preflight for the next save/publication cycle.
     * The native save and validation pass remains authoritative.
     */
    @Throws(TagLibException::class)
    override public fun prepareSave(): SavePlan = synchronized(lock) {
        val currentState = if (closed) TagSessionState.CLOSED else state
        val blockers = ArrayList<String>()
        if (currentState == TagSessionState.CLOSED) {
            blockers += "The TagLib session is closed."
        }
        if (currentState == TagSessionState.WRITE_FAILED_REQUIRES_REOPEN) {
            blockers += "The Working Copy is untrusted; reopen the original source."
        }
        val formatInfo = if (closed) null else NativeSessionAdapter.formatInfo(nativeHandle)
        if (formatInfo != null && !formatInfo.hasWritableSession) {
            blockers += "The session does not have a writable Working Copy."
        }
        val canSave = currentState == TagSessionState.OPEN ||
            currentState == TagSessionState.DIRTY ||
            currentState == TagSessionState.PUBLISH_FAILED_RETRYABLE
        SavePlan(
            state = currentState,
            requiresSave = currentState == TagSessionState.DIRTY,
            canSave = canSave && blockers.isEmpty(),
            mayRewriteContainer = formatInfo?.writerCapabilities?.isNotEmpty() == true,
            publicationAvailable = workingCopy != null &&
                (publicationTarget != null || contentUriPublicationTarget != null),
            publicationIsAtomic = publicationTarget != null,
            blockers = blockers
        )
    }

    /**
     * Returns a detached snapshot of common technical audio properties.
     */
    @get:Throws(TagLibException::class)
    override public val audioProperties: AudioProperties
        get() = withNativeSession(NativeSessionAdapter::audioProperties)

    /**
     * Returns cumulative I/O and resource-budget counters observed by this session.
     *
     * The snapshot is detached and does not measure TagLib's total heap usage or
     * work performed outside the binding's instrumented stream and budget helpers.
     */
    @get:Throws(TagLibException::class)
    public val ioMetrics: TagSessionMetrics
        get() = withNativeSession(NativeSessionAdapter::ioMetrics)

    /** Returns DSDIFF-specific bit depth and sample-count properties, or null for other formats. */
    @get:Throws(TagLibException::class)
    public val dsdiffAudioProperties: DsdiffAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::dsdiffAudioProperties)

    /**
     * Returns a detached, depth-first DSDIFF root/child chunk layout, or null for other formats.
     * Child records refer to their root container through [DsdiffChunkInfo.parentIndex].
     */
    @get:Throws(TagLibException::class)
    public val dsdiffChunkSnapshot: DsdiffChunkSnapshot?
        get() = withNativeSession { handle ->
            NativeSessionAdapter.dsdiffChunkSnapshot(handle, resourceLimits)
        }

    /**
     * Reads one DSDIFF chunk payload by its index in the current flattened chunk layout.
     * Obtain a fresh [dsdiffChunkSnapshot] after any metadata mutation that may rewrite chunks.
     */
    @Throws(TagLibException::class)
    public fun readDsdiffChunkData(index: Int): ByteArray {
        require(index >= 0) { "The DSDIFF chunk index must not be negative." }
        return withNativeSession { handle ->
            NativeSessionAdapter.readDsdiffChunkData(handle, index, resourceLimits)
        }
    }

    /** Returns AIFF/AIFF-C technical properties, or null for other formats. */
    @get:Throws(TagLibException::class)
    public val aiffAudioProperties: AiffAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::aiffAudioProperties)

    /** Returns detached WAVE format ID, bit depth, and sample-frame properties, or null when unavailable. */
    @get:Throws(TagLibException::class)
    public val wavAudioProperties: WavAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::wavAudioProperties)

    /** Returns a detached DSF-specific audio-properties snapshot for DSF sessions. */
    @get:Throws(TagLibException::class)
    public val dsfAudioProperties: DsfAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::dsfAudioProperties)

    /** Returns MP4-specific technical properties, or null for non-MP4 sessions. */
    @get:Throws(TagLibException::class)
    public val mp4AudioProperties: Mp4AudioProperties?
        get() = withNativeSession(NativeSessionAdapter::mp4AudioProperties)

    /** Returns MPEG-specific properties, or null for non-MPEG sessions. */
    @get:Throws(TagLibException::class)
    public val mpegProperties: MpegAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::mpegAudioProperties)

    /** Returns FLAC-specific technical properties, or null for non-FLAC sessions. */
    @get:Throws(TagLibException::class)
    public val flacAudioProperties: FlacAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::flacAudioProperties)

    /** Returns FLAC metadata-presence flags, or null for non-FLAC sessions. */
    @get:Throws(TagLibException::class)
    public val flacMetadataInfo: FlacMetadataInfo?
        get() = withNativeSession(NativeSessionAdapter::flacMetadataInfo)

    /** Returns Vorbis identification-header properties, or null for other formats. */
    @get:Throws(TagLibException::class)
    public val vorbisAudioProperties: VorbisAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::vorbisAudioProperties)

    /** Returns Opus identification-header properties, or null for other formats. */
    @get:Throws(TagLibException::class)
    public val opusAudioProperties: OpusAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::opusAudioProperties)

    /** Returns Speex identification-header properties, or null for other formats. */
    @get:Throws(TagLibException::class)
    public val speexAudioProperties: SpeexAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::speexAudioProperties)

    /** Returns Ogg FLAC STREAMINFO properties using the shared FLAC model, or null for other formats. */
    @get:Throws(TagLibException::class)
    public val oggFlacAudioProperties: FlacAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::oggFlacAudioProperties)

    /** Returns the physical pages and logical streams of an Ogg container, or null for non-Ogg files. */
    @get:Throws(TagLibException::class)
    public val oggContainerInfo: OggContainerInfo?
        get() = withNativeSession(NativeSessionAdapter::oggContainerInfo)

    /**
     * Reads one complete Ogg page without reconstructing it, preserving its original checksum.
     * Returns null for non-Ogg sessions and rejects indexes outside the page list.
     */
    @Throws(TagLibException::class)
    public fun readOggPage(index: Int): OggPageData? {
        require(index >= 0) { "Ogg page index must not be negative." }
        return withNativeSession { handle -> NativeSessionAdapter.readOggPage(handle, index) }
    }

    /**
     * Reads the iXML payload from a native FLAC file. Returns null for an
     * unsupported format or when TagLib reports no iXML payload. Assigning
     * null or an empty string removes iXML when the Working Copy is saved.
     */
    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    public var flacIXMLData: String?
        get() = withNativeSession(NativeSessionAdapter::flacIXMLData)
        set(value) {
            NativeSessionAdapter.validateFlacIXMLDataInput(value, resourceLimits)
            withNativeSession { handle -> NativeSessionAdapter.setFlacIXMLData(handle, value) }
        }

    /**
     * Reads the raw BEXT payload from a native FLAC file. Returns null for an
     * unsupported format or an empty payload. Assigning null or an empty array
     * removes BEXT when the Working Copy is saved.
     */
    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    public var flacBextData: ByteArray?
        get() = withNativeSession(NativeSessionAdapter::flacBextData)?.copyOf()
        set(value) {
            NativeSessionAdapter.validateFlacBextDataInput(value, resourceLimits)
            withNativeSession { handle ->
                NativeSessionAdapter.setFlacBextData(handle, value?.copyOf())
            }
        }

    /** Returns a detached XiphComment snapshot when the parser exposes one. */
    @get:Throws(TagLibException::class)
    public val xiphCommentInfo: XiphCommentInfo?
        get() = withNativeSession(NativeSessionAdapter::xiphCommentInfo)

    /**
     * Returns the detected format and the capabilities currently implemented
     * for this session. Context-backed sessions parse their private working
     * copy while retaining the original source descriptor for change checks.
     * Sessions opened without Context remain read-only and parse the original.
     */
    @get:Throws(TagLibException::class)
    override public val formatInfo: AudioFormatInfo
        get() = withNativeSession(NativeSessionAdapter::formatInfo)

    /**
     * Returns one detached snapshot for every tag family addressable by the
     * active parser. Families absent from the original source are represented
     * by empty snapshots with [AudioTagSnapshot.presentInSource] set to false.
     */
    @Throws(TagLibException::class)
    override public fun tagSnapshots(): List<AudioTagSnapshot> = withNativeSession { handle ->
        NativeSessionAdapter.tagSnapshots(handle)
    }

    /**
     * Inspects opaque metadata records and reports the preservation behavior
     * established by the active TagLib writer and binding safety checks.
     *
     * The report is read-only. Common-property update/merge operations retain
     * omitted keys; removal requires naming the key with an empty update or a
     * dedicated removal operation. A preserved state describes the writer's structural behavior,
     * not byte-for-byte identity of the serialized file. Format-specific APIs
     * remain the source of raw payload data.
     */
    @Throws(TagLibException::class)
    override public fun metadataPreservationReport(): MetadataPreservationReport = withNativeSession { handle ->
        val format = NativeSessionAdapter.formatInfo(handle).format
        val entries = ArrayList<MetadataPreservationEntry>()
        val limitations = ArrayList<MetadataPreservationLimitation>()

        val tagSnapshots = NativeSessionAdapter.tagSnapshots(handle)
        val unsupportedByType = tagSnapshots.associate { snapshot ->
            snapshot.type to snapshot.unsupportedData.toSet()
        }

        tagSnapshots.forEach { snapshot ->
            val hasDedicatedInspector = snapshot.type in setOf(
                AudioTagType.ID3V2,
                AudioTagType.APE_V2,
                AudioTagType.ASF_TAG,
                AudioTagType.MP4_ITEM_LIST
            )
            if (!hasDedicatedInspector) {
                snapshot.unsupportedData.forEach { identifier ->
                    entries += MetadataPreservationEntry(
                        kind = MetadataPreservationKind.UNSUPPORTED_TAG_PROPERTY,
                        identifier = identifier,
                        payloadReadable = false,
                        state = MetadataPreservationState.PRESERVATION_NOT_VERIFIED,
                        detail = "TagLib exposes this unsupported property identifier without its original payload bytes."
                    )
                }
            }
        }

        if (format in setOf(
                AudioFormat.MPEG, AudioFormat.FLAC, AudioFormat.WAV, AudioFormat.AIFF,
                AudioFormat.DSF, AudioFormat.DSDIFF, AudioFormat.TRUEAUDIO
            )) {
            val id3Info = NativeSessionAdapter.id3v2TagInfo(handle)
            if (id3Info != null) {
                val hasUnsupportedHeaderFlags = id3Info.unsynchronisation ||
                    id3Info.hasExtendedHeader || id3Info.footerPresent || id3Info.revisionNumber != 0
                val emptyTagRemovalDropsHeader =
                    format in setOf(AudioFormat.AIFF, AudioFormat.DSF) && id3Info.frameCount == 0
                val tagHeaderCannotBePreserved = hasUnsupportedHeaderFlags &&
                    !emptyTagRemovalDropsHeader
                if (tagHeaderCannotBePreserved) {
                    val flags = buildList {
                        if (id3Info.unsynchronisation) add("unsynchronisation")
                        if (id3Info.hasExtendedHeader) add("extended header")
                        if (id3Info.footerPresent) add("footer")
                        if (id3Info.revisionNumber != 0) add("revision ${id3Info.revisionNumber}")
                    }.joinToString()
                    entries += MetadataPreservationEntry(
                        kind = MetadataPreservationKind.ID3V2_HEADER,
                        identifier = "ID3v2",
                        sizeBytes = id3Info.tagSizeBytes,
                        payloadReadable = false,
                        state = MetadataPreservationState.SAVE_REJECTED_TO_PREVENT_DATA_LOSS,
                        detail = "Saving is rejected because TagLib 2.3.2 cannot preserve these ID3v2 header properties: $flags."
                    )
                }

                val rawFrames = NativeSessionAdapter.id3v2Frames(handle)
                val typedFrames = decodeTypedId3v2Frames(id3Info, rawFrames)
                rawFrames.forEachIndexed { index, frame ->
                    val opaque = typedFrames.getOrNull(index) is Id3v2TypedFrame.Opaque
                    val unsupportedFrameFlags = buildList {
                        if (frame.fileAlterPreservation) add("file-alter preservation")
                        if (frame.readOnly) add("read-only")
                        if (frame.groupingIdentity) add("grouping identity")
                        if (frame.compression) add("compression")
                        if (frame.encryption) add("encryption")
                        if (frame.unsynchronisation) add("frame unsynchronisation")
                        if (frame.dataLengthIndicator) add("data-length indicator")
                    }
                    val frameCannotBePreserved = frame.frameId.length != 4 ||
                        frame.tagAlterPreservation || unsupportedFrameFlags.isNotEmpty()
                    if (opaque || frameCannotBePreserved) {
                        val blocked = tagHeaderCannotBePreserved || frameCannotBePreserved
                        entries += MetadataPreservationEntry(
                            kind = MetadataPreservationKind.ID3V2_FRAME,
                            identifier = frame.frameId,
                            index = index,
                            sizeBytes = frame.dataSizeBytes.toLong(),
                            payloadReadable = true,
                            state = if (blocked) {
                                MetadataPreservationState.SAVE_REJECTED_TO_PREVENT_DATA_LOSS
                            } else {
                                MetadataPreservationState.PRESERVED_BY_TAGLIB
                            },
                            detail = when {
                                frame.frameId.length != 4 ->
                                    "Saving is rejected because TagLib would discard this frame's non-standard identifier."
                                frame.tagAlterPreservation ->
                                    "Saving is rejected because this frame is marked for removal when the tag is altered."
                                unsupportedFrameFlags.isNotEmpty() ->
                                    "Saving is rejected because TagLib 2.3.2 clears these frame header flags when rendering: ${unsupportedFrameFlags.joinToString()}."
                                tagHeaderCannotBePreserved ->
                                    "The frame is retained by TagLib, but saving the containing tag is rejected because its header flags cannot be preserved."
                                else ->
                                    "The opaque frame remains in TagLib's frame list during unrelated property edits; frameData is a TagLib-rendered representation, not guaranteed source-identical bytes."
                            }
                        )
                    }
                }
            }
        }

        if (format in setOf(AudioFormat.MPEG, AudioFormat.APE, AudioFormat.MPC, AudioFormat.WAVPACK)) {
            NativeSessionAdapter.apeItems(handle, resourceLimits).forEachIndexed { index, item ->
                val size = when (val value = item.value) {
                    is ApeItemValue.Binary -> value.data.size.toLong()
                    is ApeItemValue.Locator -> value.data.size.toLong()
                    is ApeItemValue.Reserved -> value.data.size.toLong()
                    is ApeItemValue.Text -> null
                }
                if (size != null || item.key in unsupportedByType[AudioTagType.APE_V2].orEmpty()) {
                    entries += MetadataPreservationEntry(
                        kind = MetadataPreservationKind.APE_ITEM,
                        identifier = item.key,
                        index = index,
                        sizeBytes = size,
                        payloadReadable = true,
                        state = MetadataPreservationState.PRESERVED_BY_TAGLIB,
                        detail = "The APE writer leaves non-text and unsupported-key items intact during common-property edits; use removeApeItem() for explicit deletion."
                    )
                }
            }
        }

        if (format == AudioFormat.ASF) {
            val unsupportedNames = unsupportedByType[AudioTagType.ASF_TAG].orEmpty()
            NativeSessionAdapter.asfAttributes(handle, resourceLimits).forEachIndexed { index, attribute ->
                val opaqueSize = when (val value = attribute.value) {
                    is AsfAttributeValue.Binary -> value.data.size.toLong()
                    is AsfAttributeValue.Guid -> value.data.size.toLong()
                    else -> null
                }
                if (attribute.name in unsupportedNames || opaqueSize != null) {
                    entries += MetadataPreservationEntry(
                        kind = MetadataPreservationKind.ASF_ATTRIBUTE,
                        identifier = attribute.name,
                        index = index,
                        sizeBytes = opaqueSize,
                        payloadReadable = true,
                        state = MetadataPreservationState.PRESERVED_BY_TAGLIB,
                        detail = "The ASF writer edits translated attributes selectively and retains unrelated attribute records; the typed attribute value remains available, and removeAsfAttribute() performs explicit deletion."
                    )
                }
            }
        }

        if (format == AudioFormat.FLAC) {
            limitations += MetadataPreservationLimitation(
                kind = MetadataPreservationKind.FLAC_UNKNOWN_BLOCKS,
                detail = "TagLib retains unrecognized metadata blocks in its internal block list when saving, but its public FLAC::File API cannot enumerate their source instances; this report cannot establish whether a particular file contains one."
            )
        }

        if (format == AudioFormat.AIFF) {
            limitations += MetadataPreservationLimitation(
                kind = MetadataPreservationKind.AIFF_CHUNK,
                detail = "TagLib's AIFF writer replaces only the ID3 chunk and retains other FORM chunks, but this binding does not expose an AIFF chunk inventory or payload reader."
            )
        }

        if (format == AudioFormat.MP4) {
            val unsupportedItems = unsupportedByType[AudioTagType.MP4_ITEM_LIST].orEmpty()
            NativeSessionAdapter.mp4Items(handle).forEachIndexed { index, item ->
                val size = when (val value = item.value) {
                    is Mp4ItemValue.OpaqueValue -> value.data.size.toLong()
                    is Mp4ItemValue.StemValue -> value.data.size.toLong()
                    is Mp4ItemValue.ByteVectorListValue -> value.values.sumOf { it.size.toLong() }
                    else -> null
                }
                if (size != null || item.key in unsupportedItems) {
                    entries += MetadataPreservationEntry(
                        kind = MetadataPreservationKind.MP4_ITEM,
                        identifier = item.key,
                        index = index,
                        sizeBytes = size,
                        payloadReadable = true,
                        state = MetadataPreservationState.PRESERVED_BY_TAGLIB,
                        detail = "Opaque and unsupported item-map entries are retained when TagLib updates recognized properties; use removeMp4Item() for explicit deletion."
                    )
                }
            }
            limitations += MetadataPreservationLimitation(
                kind = MetadataPreservationKind.MP4_ATOM,
                detail = "The public MP4 atom snapshot exposes the complete bounded hierarchy and eligible payload reader, but TagLib does not classify known versus unknown atom types. Inspect atoms with mp4Atoms() and mp4AtomPayload(); no per-atom preservation guarantee is reported."
            )
        }

        if (format == AudioFormat.WAV) {
            NativeSessionAdapter.riffChunkSnapshot(handle, resourceLimits)?.chunks
                ?.filterNot { it.isKnown }
                ?.forEach { chunk ->
                    entries += MetadataPreservationEntry(
                        kind = MetadataPreservationKind.RIFF_CHUNK,
                        identifier = chunk.id,
                        index = chunk.index,
                        offsetBytes = chunk.offset,
                        sizeBytes = chunk.dataSize,
                        payloadReadable = true,
                        state = MetadataPreservationState.PRESERVED_BY_TAGLIB,
                        detail = "The WAV writer replaces only its recognized metadata chunks and retains unrelated RIFF chunks; use the chunk-specific mutation APIs for explicit changes."
                    )
                }

            val broadcast = NativeSessionAdapter.wavBroadcastInfo(handle)
            if (broadcast?.hasBextData == true && NativeSessionAdapter.wavBextData(handle, resourceLimits)?.isEmpty() == true) {
                entries += MetadataPreservationEntry(
                    kind = MetadataPreservationKind.RIFF_CHUNK,
                    identifier = "bext",
                    payloadReadable = true,
                    state = MetadataPreservationState.SAVE_REJECTED_TO_PREVENT_DATA_LOSS,
                    detail = "The present-empty BEXT chunk cannot be preserved by TagLib 2.3.2; replace or explicitly remove it before saving."
                )
            }
            if (broadcast?.hasIXMLData == true && NativeSessionAdapter.wavIXMLData(handle, resourceLimits)?.isEmpty() == true) {
                entries += MetadataPreservationEntry(
                    kind = MetadataPreservationKind.RIFF_CHUNK,
                    identifier = "iXML",
                    payloadReadable = true,
                    state = MetadataPreservationState.SAVE_REJECTED_TO_PREVENT_DATA_LOSS,
                    detail = "The present-empty iXML chunk cannot be preserved by TagLib 2.3.2; replace or explicitly remove it before saving."
                )
            }
        }

        if (format == AudioFormat.DSDIFF) {
            NativeSessionAdapter.dsdiffChunkSnapshot(handle, resourceLimits)?.chunks
                ?.filterNot { it.isKnown }
                ?.forEach { chunk ->
                    entries += MetadataPreservationEntry(
                        kind = MetadataPreservationKind.DSDIFF_CHUNK,
                        identifier = chunk.id,
                        index = chunk.index,
                        offsetBytes = chunk.offset,
                        sizeBytes = chunk.dataSize,
                        payloadReadable = true,
                        state = MetadataPreservationState.PRESERVED_BY_TAGLIB,
                        detail = "The DSDIFF writer updates only the supported ID3/DIIN chunks and retains unrelated chunks; use readDsdiffChunkData() to inspect this payload."
                    )
                }
            limitations += MetadataPreservationLimitation(
                kind = MetadataPreservationKind.DSDIFF_CHUNK,
                detail = "The current DSDIFF snapshot enumerates root chunks and immediate children of supported containers; deeper nested descendants are not included in the report."
            )
        }

        if (format == AudioFormat.MATROSKA) {
            val snapshot = NativeSessionAdapter.matroskaEbmlSnapshot(handle, resourceLimits)
            snapshot.elements.forEachIndexed { index, element ->
                if (element.payloadKind == io.github.jub0h.taglib.android.matroska.MatroskaEbmlElementKind.OPAQUE) {
                    entries += MetadataPreservationEntry(
                        kind = MetadataPreservationKind.MATROSKA_EBML_ELEMENT,
                        identifier = "0x${element.elementId.toString(16).uppercase()}",
                        index = index,
                        offsetBytes = element.offset,
                        sizeBytes = element.dataSize,
                        payloadReadable = false,
                        state = MetadataPreservationState.PRESERVATION_NOT_VERIFIED,
                        detail = "The element is structurally visible but its opaque payload is not eligible for the public EBML binary reader."
                    )
                }
            }
            if (!snapshot.isComplete) {
                limitations += MetadataPreservationLimitation(
                    kind = MetadataPreservationKind.MATROSKA_EBML_ELEMENT,
                    detail = "The EBML scan is incomplete; elements outside the scanned region are not represented in this report."
                )
            }
        }

        MetadataPreservationReport(format, entries, limitations)
    }

    /**
     * Checks whether [type] was present in the source when this session opened.
     */
    @Throws(TagLibException::class)
    public fun hasTag(type: AudioTagType): Boolean = withNativeSession { handle ->
        NativeSessionAdapter.hasTag(handle, type)
    }

    /** Returns whether the current MP4 atom tree contains `moov/udta/meta/ilst`. */
    @Throws(TagLibException::class)
    public fun hasMp4Tag(): Boolean = withNativeSession(NativeSessionAdapter::hasMp4Tag)

    /**
     * Creates the in-memory tag object for [type] when the format exposes it.
     * Empty tags are not guaranteed to be serialized until metadata is added
     * and [save] is called.
     */
    @Throws(TagLibException::class)
    public fun createTag(type: AudioTagType): Unit {
        withNativeSession { handle -> NativeSessionAdapter.createTag(handle, type) }
    }

    /**
     * Removes only [type] when the concrete TagLib file implementation
     * exposes a selective strip operation for that family. On native FLAC,
     * stripping XiphComment also clears its embedded picture collection. For
     * MP4_ITEM_LIST, TagLib 2.3.2 removes both `ilst` metadata and the standalone
     * `stem` atom; the operation rejects `meta` containers with unrecognized
     * direct children because TagLib removes that complete container.
     */
    @Throws(TagLibException::class)
    public fun stripTag(type: AudioTagType): Unit {
        withNativeSession { handle -> NativeSessionAdapter.stripTag(handle, type) }
    }

    /**
     * Reads one MP4 chapter representation without merging it with the other
     * representation. Chapter durations are derived from the next start time
     * or the movie duration and are not stored as independent fields.
     */
    @Throws(TagLibException::class)
    public fun mp4Chapters(system: Mp4ChapterSystem): Mp4ChapterList = withNativeSession { handle ->
        NativeSessionAdapter.mp4Chapters(handle, system, resourceLimits)
    }

    /**
     * Creates or replaces one MP4 chapter representation in the Working Copy.
     * Passing an empty list removes only the selected representation. Chapter
     * durations are derived metadata and are ignored by this write operation.
     */
    @Throws(TagLibException::class)
    public fun setMp4Chapters(system: Mp4ChapterSystem, chapters: List<Mp4Chapter>): Boolean {
        val snapshot = chapters.toList()
        NativeSessionAdapter.validateMp4ChaptersInput(system, snapshot, resourceLimits)
        return withNativeSession { handle ->
            NativeSessionAdapter.setMp4Chapters(handle, system, snapshot, resourceLimits)
        }
    }

    /** Removes only the selected MP4 chapter representation from the Working Copy. */
    @Throws(TagLibException::class)
    public fun removeMp4Chapters(system: Mp4ChapterSystem): Boolean = withNativeSession { handle ->
        NativeSessionAdapter.removeMp4Chapters(handle, system)
    }

    /**
     * Returns a bounded, detached preorder snapshot of the MP4 atom hierarchy.
     * Paths are snapshot-relative and become stale after a Working Copy
     * mutation. Atom payload bytes are read separately through [mp4AtomPayload].
     */
    @Throws(TagLibException::class)
    public fun mp4Atoms(): List<Mp4Atom> = withNativeSession { handle ->
        NativeSessionAdapter.mp4Atoms(handle, resourceLimits, mp4AtomSnapshotOwner)
    }

    /**
     * Reads the payload of a non-container MP4 atom from the latest atom
     * snapshot. Containers and `mdat` are rejected, and the payload is bounded
     * by maxMetadataBytes. The returned byte array is detached from the source.
     */
    @Throws(TagLibException::class)
    public fun mp4AtomPayload(atom: Mp4Atom): ByteArray = withNativeSession { handle ->
        NativeSessionAdapter.mp4AtomPayload(handle, atom, resourceLimits, mp4AtomSnapshotOwner)
    }

    /** Returns a detached snapshot of APE items in TagLib map-key order. */
    @Throws(TagLibException::class)
    public fun apeItems(): List<ApeItem> = withNativeSession { handle ->
        NativeSessionAdapter.apeItems(handle, resourceLimits)
    }

    /** Returns one APE item using APE's case-insensitive key lookup, or null. */
    @Throws(TagLibException::class)
    public fun apeItem(key: String): ApeItem? = withNativeSession { handle ->
        NativeSessionAdapter.apeItem(handle, key, resourceLimits)
    }

    /** Returns detached ASF attributes in TagLib map-key and per-key value order. */
    @Throws(TagLibException::class)
    public fun asfAttributes(): List<AsfAttribute> = withNativeSession { handle ->
        NativeSessionAdapter.asfAttributes(handle, resourceLimits)
    }

    /** Returns all values for one exact ASF attribute name, or an empty list. */
    @Throws(TagLibException::class)
    public fun asfAttributes(name: String): List<AsfAttribute> = withNativeSession { handle ->
        NativeSessionAdapter.asfAttributes(handle, name, resourceLimits)
    }

    /** Returns whether the exact ASF attribute name is present. */
    @Throws(TagLibException::class)
    public fun hasAsfAttribute(name: String): Boolean = withNativeSession { handle ->
        NativeSessionAdapter.hasAsfAttribute(handle, name, resourceLimits)
    }

    /** Replaces every value for [attribute.name] with this one attribute value. */
    @Throws(TagLibException::class)
    public fun setAsfAttribute(attribute: AsfAttribute): Unit {
        NativeSessionAdapter.validateAsfAttributeInput(attribute, resourceLimits)
        withNativeSession { handle ->
            NativeSessionAdapter.setAsfAttribute(handle, attribute, resourceLimits)
        }
    }

    /** Replaces the complete multivalue collection for [name]. */
    @Throws(TagLibException::class)
    public fun setAsfAttributes(name: String, attributes: List<AsfAttribute>): Unit {
        val snapshot = attributes.toList()
        NativeSessionAdapter.validateAsfAttributesInput(name, snapshot, resourceLimits)
        withNativeSession { handle ->
            NativeSessionAdapter.setAsfAttributes(handle, name, snapshot, resourceLimits)
        }
    }

    /** Appends one value without replacing the existing ASF attribute values. */
    @Throws(TagLibException::class)
    public fun addAsfAttribute(attribute: AsfAttribute): Unit {
        NativeSessionAdapter.validateAsfAttributeInput(attribute, resourceLimits)
        withNativeSession { handle ->
            NativeSessionAdapter.addAsfAttribute(handle, attribute, resourceLimits)
        }
    }

    /** Removes every value for the exact ASF attribute [name]. */
    @Throws(TagLibException::class)
    public fun removeAsfAttribute(name: String): Unit {
        NativeSessionAdapter.validateAsfAttributeNameInput(name, resourceLimits)
        withNativeSession { handle ->
            NativeSessionAdapter.removeAsfAttribute(handle, name, resourceLimits)
        }
    }

    /** Returns APE source/footer information, or null for formats without APE_V2. */
    @get:Throws(TagLibException::class)
    public val apeTagInfo: ApeTagInfo?
        get() = withNativeSession(NativeSessionAdapter::apeTagInfo)

    /** Returns original APE and ID3v1 tag presence for Monkey's Audio files, or null for other formats. */
    @get:Throws(TagLibException::class)
    public val apeFileInfo: ApeFileInfo?
        get() = withNativeSession(NativeSessionAdapter::apeFileInfo)

    /** Returns Monkey's Audio-specific technical properties, or null for other formats. */
    @get:Throws(TagLibException::class)
    public val apeAudioProperties: ApeAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::apeAudioProperties)

    /** Returns Musepack-specific technical properties, or null for other formats. */
    @get:Throws(TagLibException::class)
    public val mpcAudioProperties: MpcAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::mpcAudioProperties)

    /** Returns TrueAudio-specific technical properties, or null for other formats. */
    @get:Throws(TagLibException::class)
    public val ttaAudioProperties: TtaAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::ttaAudioProperties)

    /** Returns WavPack-specific technical properties, or null for other formats or an unparsed stream header. */
    @get:Throws(TagLibException::class)
    public val wavPackAudioProperties: WavPackAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::wavPackAudioProperties)

    /** Returns Matroska-specific technical properties, or null for non-Matroska sessions. */
    @get:Throws(TagLibException::class)
    public val matroskaAudioProperties: MatroskaAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::matroskaAudioProperties)


    /**
     * Returns a detached flat snapshot of the direct-child Matroska SimpleTags
     * detected by the session's [MatroskaReadStyle]. A FAST scan of a large
     * file may not reach a Tags element located beyond TagLib's 512 KiB scan
     * window; use AVERAGE or ACCURATE when a complete Segment scan is required.
     */
    @Throws(TagLibException::class)
    public fun matroskaSimpleTags(): List<MatroskaSimpleTag> = withNativeSession { handle ->
        NativeSessionAdapter.matroskaSimpleTags(handle, resourceLimits)
    }

    /** Adds a Matroska SimpleTag when the source can be safely rewritten; otherwise returns false. */
    @Throws(TagLibException::class)
    public fun addMatroskaSimpleTag(tag: MatroskaSimpleTag): Boolean = withNativeSession { handle ->
        NativeSessionAdapter.addMatroskaSimpleTag(handle, tag, resourceLimits)
    }

    /** Replaces the SimpleTag at [index] when the source can be safely rewritten. */
    @Throws(TagLibException::class)
    public fun replaceMatroskaSimpleTag(index: Int, tag: MatroskaSimpleTag): Boolean =
        withNativeSession { handle ->
            NativeSessionAdapter.replaceMatroskaSimpleTag(handle, index, tag, resourceLimits)
        }

    /** Removes the SimpleTag at [index]; returns false when unsupported or absent. */
    @Throws(TagLibException::class)
    public fun removeMatroskaSimpleTag(index: Int): Boolean = withNativeSession { handle ->
        NativeSessionAdapter.removeMatroskaSimpleTag(handle, index)
    }

    /** Removes all direct-child SimpleTags; returns false when unsupported or already empty. */
    @Throws(TagLibException::class)
    public fun removeAllMatroskaSimpleTags(): Boolean = withNativeSession { handle ->
        NativeSessionAdapter.removeAllMatroskaSimpleTags(handle)
    }


    /**
     * Returns detached Matroska chapter editions, direct chapters, and localized displays.
     * Nested ChapterAtom elements and EBML references not exposed by TagLib 2.3.2 are omitted.
     */
    @Throws(TagLibException::class)
    public fun matroskaChapterEditions(): List<MatroskaChapterEdition> = withNativeSession { handle ->
        NativeSessionAdapter.matroskaChapterEditions(handle, resourceLimits)
    }

    /**
     * Replaces all Matroska chapter editions in the Working Copy. An empty list removes
     * the Chapters element. Returns false when the source is not eligible for safe mutation.
     */
    @Throws(TagLibException::class)
    public fun setMatroskaChapterEditions(editions: List<MatroskaChapterEdition>): Boolean =
        withNativeSession { handle ->
            NativeSessionAdapter.setMatroskaChapterEditions(handle, editions, resourceLimits)
        }


    /** Returns detached per-track Matroska properties, including audio and video tracks. */
    @Throws(TagLibException::class)
    public fun matroskaTracks(): List<MatroskaTrack> = withNativeSession { handle ->
        NativeSessionAdapter.matroskaTracks(handle, resourceLimits)
    }

    /** Returns detached Matroska cue points and their track positions. */
    @Throws(TagLibException::class)
    public fun matroskaCuePoints(): List<MatroskaCuePoint> = withNativeSession { handle ->
        NativeSessionAdapter.matroskaCuePoints(handle, resourceLimits)
    }

    /** Returns detached SeekHead entries with Segment-relative and resolved file offsets. */
    @Throws(TagLibException::class)
    public fun matroskaSeekHeadEntries(): List<MatroskaSeekHeadEntry> = withNativeSession { handle ->
        NativeSessionAdapter.matroskaSeekHeadEntries(handle, resourceLimits)
    }

    /** Returns a bounded structural EBML snapshot without exposing element payload bytes. */
    @Throws(TagLibException::class)
    public fun matroskaEbmlSnapshot(): MatroskaEbmlSnapshot = withNativeSession { handle ->
        NativeSessionAdapter.matroskaEbmlSnapshot(handle, resourceLimits)
    }

    /** Reads one selected EBML binary payload under per-element and cumulative session budgets. */
    @Throws(TagLibException::class)
    public fun readMatroskaEbmlBinaryElement(index: Int): ByteArray {
        require(index >= 0) { "Matroska EBML element index must not be negative." }
        return withNativeSession { handle ->
            NativeSessionAdapter.readMatroskaEbmlBinaryElement(handle, index, resourceLimits)
        }
    }

    /** Returns ordered Matroska attachment metadata without transferring payload bytes. */
    @Throws(TagLibException::class)
    public fun matroskaAttachments(): List<MatroskaAttachment> = withNativeSession { handle ->
        NativeSessionAdapter.matroskaAttachments(handle, resourceLimits)
    }

    /** Reads only the selected attachment payload, subject to the configured attachment limits. */
    @Throws(TagLibException::class)
    public fun readMatroskaAttachment(index: Int): ByteArray {
        require(index >= 0) { "Matroska attachment index must not be negative." }
        return withNativeSession { handle ->
            NativeSessionAdapter.readMatroskaAttachment(handle, index, resourceLimits)
        }
    }

    /** Adds an attachment when the source can be safely rewritten; otherwise returns false. */
    @Throws(TagLibException::class)
    public fun addMatroskaAttachment(attachment: MatroskaAttachmentInput): Boolean =
        withNativeSession { handle ->
            NativeSessionAdapter.addMatroskaAttachment(handle, attachment, resourceLimits)
        }

    /** Replaces one attachment at its current snapshot index. */
    @Throws(TagLibException::class)
    public fun replaceMatroskaAttachment(index: Int, attachment: MatroskaAttachmentInput): Boolean {
        require(index >= 0) { "Matroska attachment index must not be negative." }
        return withNativeSession { handle ->
            NativeSessionAdapter.replaceMatroskaAttachment(handle, index, attachment, resourceLimits)
        }
    }

    /** Removes one attachment at its current snapshot index. */
    @Throws(TagLibException::class)
    public fun removeMatroskaAttachment(index: Int): Boolean {
        require(index >= 0) { "Matroska attachment index must not be negative." }
        return withNativeSession { handle ->
            NativeSessionAdapter.removeMatroskaAttachment(handle, index)
        }
    }

    /** Removes all attachments when the source is eligible for safe mutation. */
    @Throws(TagLibException::class)
    public fun removeAllMatroskaAttachments(): Boolean = withNativeSession { handle ->
        NativeSessionAdapter.removeAllMatroskaAttachments(handle)
    }

    /** Returns Shorten-specific technical properties, or null for other formats or an unavailable properties object. */
    @get:Throws(TagLibException::class)
    public val shortenAudioProperties: ShortenAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::shortenAudioProperties)

    /** Returns MOD-specific module properties, or null for non-MOD sessions. */
    @get:Throws(TagLibException::class)
    public val modAudioProperties: ModAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::modAudioProperties)

    /** Returns Impulse Tracker-specific module properties, or null for non-IT sessions. */
    @get:Throws(TagLibException::class)
    public val itAudioProperties: ItAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::itAudioProperties)

    /** Returns Scream Tracker 3-specific module properties, or null for non-S3M sessions. */
    @get:Throws(TagLibException::class)
    public val s3mAudioProperties: S3mAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::s3mAudioProperties)

    /** Returns Extended Module-specific properties, or null for non-XM sessions. */
    @get:Throws(TagLibException::class)
    public val xmAudioProperties: XmAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::xmAudioProperties)

    /** Returns ASF-specific technical audio properties, or null for other formats. */
    @get:Throws(TagLibException::class)
    public val asfAudioProperties: AsfAudioProperties?
        get() = withNativeSession(NativeSessionAdapter::asfAudioProperties)

    /** Returns every RIFF INFO field in TagLib map-key order for WAV sessions. */
    @Throws(TagLibException::class)
    public fun wavInfoFields(): List<WavInfoField> = withNativeSession { handle ->
        NativeSessionAdapter.wavInfoFields(handle, resourceLimits)
    }

    /** Returns one exact four-byte RIFF INFO field, or null when it is absent. */
    @Throws(TagLibException::class)
    public fun wavInfoField(id: String): WavInfoField? = withNativeSession { handle ->
        NativeSessionAdapter.wavInfoField(handle, id, resourceLimits)
    }

    /** Creates or replaces a RIFF INFO field; an empty value removes that field. */
    @Throws(TagLibException::class)
    public fun setWavInfoField(id: String, value: String): Unit {
        NativeSessionAdapter.validateWavInfoFieldInput(id, value, resourceLimits)
        withNativeSession { handle ->
            NativeSessionAdapter.setWavInfoField(handle, id, value, resourceLimits)
        }
    }

    /** Removes one RIFF INFO field. Removing an absent field is a no-op. */
    @Throws(TagLibException::class)
    public fun removeWavInfoField(id: String): Unit {
        NativeSessionAdapter.validateWavInfoFieldIdInput(id, resourceLimits)
        withNativeSession { handle ->
            NativeSessionAdapter.removeWavInfoField(handle, id, resourceLimits)
        }
    }

    /** Returns BEXT/iXML chunk presence for WAV, or null for other formats. */
    @get:Throws(TagLibException::class)
    public val wavBroadcastInfo: WavBroadcastInfo?
        get() = withNativeSession(NativeSessionAdapter::wavBroadcastInfo)

    /** Returns the detached top-level RIFF chunk layout for WAV, or null for other formats. */
    @get:Throws(TagLibException::class)
    public val riffChunkSnapshot: RiffChunkSnapshot?
        get() = withNativeSession { handle ->
            NativeSessionAdapter.riffChunkSnapshot(handle, resourceLimits)
        }

    /**
     * Reads the payload bytes of the current RIFF chunk at [index]. The index
     * follows [riffChunkSnapshot] order and must be refreshed after Working
     * Copy mutations or saves that can change the chunk layout.
     */
    @Throws(TagLibException::class)
    public fun readRiffChunkData(index: Int): ByteArray {
        require(index >= 0) { "The RIFF chunk index must not be negative." }
        return withNativeSession { handle ->
            NativeSessionAdapter.readRiffChunkData(handle, index, resourceLimits)
        }
    }

    /**
     * Reads the raw WAV BEXT payload. Null means the chunk is absent; an empty
     * array means a present-empty chunk. Assigning null or an empty array
     * removes BEXT when the Working Copy is saved.
     */
    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    public var wavBextData: ByteArray?
        get() = withNativeSession { handle ->
            NativeSessionAdapter.wavBextData(handle, resourceLimits)?.copyOf()
        }
        set(value) {
            NativeSessionAdapter.validateWavBextDataInput(value, resourceLimits)
            val snapshot = value?.copyOf()
            withNativeSession { handle ->
                NativeSessionAdapter.setWavBextData(handle, snapshot, resourceLimits)
            }
        }

    /**
     * Reads WAV iXML as TagLib-decoded UTF-8 text. Null means absent; an empty
     * string means a present-empty chunk. Assigning null or empty removes iXML
     * when the Working Copy is saved.
     */
    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    public var wavIXMLData: String?
        get() = withNativeSession { handle ->
            NativeSessionAdapter.wavIXMLData(handle, resourceLimits)
        }
        set(value) {
            NativeSessionAdapter.validateWavIXMLDataInput(value, resourceLimits)
            withNativeSession { handle ->
                NativeSessionAdapter.setWavIXMLData(handle, value, resourceLimits)
            }
        }

    /** Creates or replaces one APE item in the Working Copy. */
    @Throws(TagLibException::class)
    public fun setApeItem(item: ApeItem): Unit {
        NativeSessionAdapter.validateApeItemInput(item, resourceLimits)
        withNativeSession { handle ->
            NativeSessionAdapter.setApeItem(handle, item, resourceLimits)
        }
    }

    /** Removes one non-read-only APE item from the Working Copy. */
    @Throws(TagLibException::class)
    public fun removeApeItem(key: String): Unit {
        NativeSessionAdapter.validateApeKeyInput(key, resourceLimits)
        withNativeSession { handle ->
            NativeSessionAdapter.removeApeItem(handle, key, resourceLimits)
        }
    }

    /**
     * Returns detached snapshots from TagLib's MP4 item map in key order.
     * This includes the standalone `stem` item when present. TagLib normalizes
     * the `gnre` atom to its canonical `©gen` key. Opaque values preserve
     * uninterpreted item payload bytes; duplicate keys are collapsed by
     * TagLib's ItemMap model.
     */
    @Throws(TagLibException::class)
    public fun mp4Items(): List<Mp4Item> = withNativeSession { handle ->
        NativeSessionAdapter.mp4Items(handle)
    }

    /** Returns one detached MP4 item snapshot, or null when [key] is absent. */
    @Throws(TagLibException::class)
    public fun mp4Item(key: String): Mp4Item? = withNativeSession { handle ->
        NativeSessionAdapter.mp4Item(handle, key, resourceLimits)
    }

    /** Returns the ItemFactory handler TagLib selects for [key]. */
    @Throws(TagLibException::class)
    public fun mp4ItemHandler(key: String): Mp4ItemHandler = withNativeSession { handle ->
        NativeSessionAdapter.mp4ItemHandler(handle, key, resourceLimits)
    }

    /**
     * Creates or replaces one MP4 item-map entry in the Working Copy. The
     * change remains pending until [save] is called. The `stem` key is stored
     * in TagLib's standalone STEM atom rather than inside `ilst`.
     */
    @Throws(TagLibException::class)
    public fun setMp4Item(item: Mp4Item): Unit {
        withNativeSession { handle ->
            NativeSessionAdapter.setMp4Item(handle, item, resourceLimits)
        }
    }

    /** Removes one MP4 item-map entry from the Working Copy, including `stem`. */
    @Throws(TagLibException::class)
    public fun removeMp4Item(key: String): Unit {
        withNativeSession { handle ->
            NativeSessionAdapter.removeMp4Item(handle, key, resourceLimits)
        }
    }

    /**
     * Returns detached MP4 cover-art records in their original `covr` order.
     * The MIME type is derived from TagLib's native image-format enum and is
     * null for unknown formats. An uninterpretable `covr` item remains
     * available through [mp4Item] as an opaque item and is not coerced here.
     */
    @Throws(TagLibException::class)
    public fun mp4CoverArt(): List<Mp4CoverArt> = withNativeSession { handle ->
        val state = readMp4CoverArtState(handle)
        val coverArts = state.coverArts ?: throw IllegalStateException(
            "The MP4 covr item is preserved but cannot be interpreted as a CoverArtList. " +
                "Inspect mp4Item(\"covr\") for its opaque payload."
        )
        Collections.unmodifiableList(coverArts)
    }

    /**
     * Replaces the complete MP4 `covr` collection. Passing an empty list
     * explicitly removes the item. Returns false rather than overwriting an
     * existing `covr` item that TagLib preserved without a typed CoverArtList.
     */
    @Throws(TagLibException::class)
    public fun setMp4CoverArt(coverArts: List<Mp4CoverArt>): Boolean {
        NativeSessionAdapter.validateMp4CoverArtInput(coverArts, resourceLimits)
        val snapshot = coverArts.map { Mp4CoverArt(it.format, it.copyData()) }
        return withNativeSession { handle ->
            if (snapshot.isEmpty()) {
                // Explicit clearing must not require reading a potentially opaque or over-budget item.
                NativeSessionAdapter.removeMp4Item(handle, "covr", resourceLimits)
                true
            } else {
                val state = readMp4CoverArtState(handle)
                storeMp4CoverArt(handle, state.item, snapshot)
            }
        }
    }

    /** Adds one image to the end of the MP4 `covr` collection. Returns false when the current item is opaque. */
    @Throws(TagLibException::class)
    public fun addMp4CoverArt(coverArt: Mp4CoverArt): Boolean {
        NativeSessionAdapter.validateMp4CoverArtInput(listOf(coverArt), resourceLimits)
        val snapshot = Mp4CoverArt(coverArt.format, coverArt.copyData())
        return withNativeSession { handle ->
            val state = readMp4CoverArtState(handle)
            val current = state.coverArts ?: return@withNativeSession false
            storeMp4CoverArt(handle, state.item, current + snapshot)
        }
    }

    /** Replaces one image at its current MP4 `covr` index. Returns false when the current item is opaque. */
    @Throws(TagLibException::class)
    public fun replaceMp4CoverArt(index: Int, coverArt: Mp4CoverArt): Boolean {
        require(index >= 0) { "MP4 cover-art index must not be negative." }
        NativeSessionAdapter.validateMp4CoverArtInput(listOf(coverArt), resourceLimits)
        val snapshot = Mp4CoverArt(coverArt.format, coverArt.copyData())
        return withNativeSession { handle ->
            val state = readMp4CoverArtState(handle)
            val current = state.coverArts ?: return@withNativeSession false
            require(index < current.size) { "No MP4 cover-art image exists at index $index." }
            val updated = current.toMutableList()
            updated[index] = snapshot
            storeMp4CoverArt(handle, state.item, updated)
        }
    }

    /** Removes one image at its current MP4 `covr` index. Returns false when the current item is opaque. */
    @Throws(TagLibException::class)
    public fun removeMp4CoverArt(index: Int): Boolean {
        require(index >= 0) { "MP4 cover-art index must not be negative." }
        return withNativeSession { handle ->
            val state = readMp4CoverArtState(handle)
            val current = state.coverArts ?: return@withNativeSession false
            require(index < current.size) { "No MP4 cover-art image exists at index $index." }
            val updated = current.toMutableList()
            updated.removeAt(index)
            storeMp4CoverArt(handle, state.item, updated)
        }
    }

    /** Explicitly removes the complete MP4 `covr` item, including opaque data. */
    @Throws(TagLibException::class)
    public fun removeAllMp4CoverArt(): Boolean = withNativeSession { handle ->
        // Removal is explicit and does not need to deserialize the existing item.
        NativeSessionAdapter.removeMp4Item(handle, "covr", resourceLimits)
        true
    }

    private fun readMp4CoverArtState(handle: Long): Mp4CoverArtState {
        val item = NativeSessionAdapter.mp4Item(handle, "covr", resourceLimits)
        val coverArts = when (val value = item?.value) {
            null -> emptyList()
            is Mp4ItemValue.CoverArtListValue -> value.values.map { cover ->
                Mp4CoverArt(cover.format, cover.copyData())
            }
            else -> null
        }
        return Mp4CoverArtState(item, coverArts)
    }

    private fun storeMp4CoverArt(
        handle: Long,
        currentItem: Mp4Item?,
        coverArts: List<Mp4CoverArt>
    ): Boolean {
        if (coverArts.isEmpty()) {
            if (currentItem != null) {
                NativeSessionAdapter.removeMp4Item(handle, "covr", resourceLimits)
            }
            return true
        }
        if (currentItem != null && currentItem.value !is Mp4ItemValue.CoverArtListValue) {
            return false
        }
        NativeSessionAdapter.validateMp4CoverArtInput(coverArts, resourceLimits)
        val atomDataType = currentItem?.atomDataType ?: 255
        NativeSessionAdapter.setMp4Item(
            handle,
            Mp4Item(
                key = "covr",
                value = Mp4ItemValue.CoverArtListValue(coverArts.map { cover ->
                    Mp4CoverArtValue(cover.format, cover.copyData())
                }),
                atomDataType = atomDataType,
                handler = Mp4ItemHandler.COVER_ART
            ),
            resourceLimits
        )
        return true
    }

    private data class Mp4CoverArtState(
        val item: Mp4Item?,
        val coverArts: List<Mp4CoverArt>?
    )

    /**
     * Returns the current ID3v1 tag details, or null when this format/session
     * does not currently contain an ID3v1 tag. ID3v1.1 is identified using
     * TagLib's parser rule: the reserved comment byte is zero and track is non-zero.
     */
    @Throws(TagLibException::class)
    public fun id3v1TagInfo(): Id3v1TagInfo? = withNativeSession { handle ->
        NativeSessionAdapter.id3v1TagInfo(handle)?.let { values ->
            require(values.size == 3) { "The native ID3v1 information is incomplete." }
            Id3v1TagInfo(
                version = if (values[0] == 1) Id3v1Version.ID3V1_1 else Id3v1Version.ID3V1_0,
                genreNumber = values[1],
                trackNumber = values[2]
            )
        }
    }

    /**
     * Returns a detached ID3v2 structural snapshot, or null when no ID3v2 tag
     * is present. Frame identifiers retain TagLib's parsed order and duplicates.
     */
    @Throws(TagLibException::class)
    public fun id3v2TagInfo(): Id3v2TagInfo? = withNativeSession { handle ->
        NativeSessionAdapter.id3v2TagInfo(handle)
    }

    /**
     * Returns detached ID3v2 frame snapshots in parsed order, including duplicate IDs.
     * Each frame's binary representation is a TagLib-rendered copy.
     */
    @Throws(TagLibException::class)
    public fun id3v2Frames(): List<Id3v2FrameInfo> = withNativeSession { handle ->
        NativeSessionAdapter.id3v2Frames(handle)
    }

    /**
     * Returns detached semantic snapshots for supported ID3v2 frame types.
     *
     * All public ID3v2 frame families implemented by TagLib 2.3.2 are decoded
     * into typed models where their binary structure is recognized. Malformed
     * or unrecognized frames remain available as [Id3v2TypedFrame.Opaque].
     */
    @Throws(TagLibException::class)
    public fun id3v2TypedFrames(): List<Id3v2TypedFrame> = withNativeSession { handle ->
        val info = NativeSessionAdapter.id3v2TagInfo(handle)
            ?: return@withNativeSession emptyList()
        decodeTypedId3v2Frames(info, NativeSessionAdapter.id3v2Frames(handle))
    }

    /**
     * Appends a typed ID3v2 frame. The typed model is encoded using the
     * current tag version and then passed through the generic native mutation
     * path, which performs TagLib parsing and resource-budget checks.
     */
    @Throws(TagLibException::class)
    public fun addId3v2TypedFrame(frame: Id3v2TypedFrame): Unit {
        withNativeSession { handle ->
            val info = NativeSessionAdapter.id3v2TagInfo(handle)
                ?: throw IllegalStateException("An existing ID3v2 tag is required.")
            validateTypedFrameLimits(frame)
            validateTypedArtworkBudget(
                frame, NativeSessionAdapter.id3v2Frames(handle), info.majorVersion,
                replacingIndex = null
            )
            val codec = Id3v2TypedFrameCodec
            require(codec.estimatedFrameSize(frame, info.majorVersion) <= resourceLimits.maxMetadataBytes) {
                "The encoded ID3v2 frame exceeds maxMetadataBytes."
            }
            val bytes = codec.encode(frame, info.majorVersion)
            require(bytes.size.toLong() <= resourceLimits.maxMetadataBytes) {
                "The encoded ID3v2 frame exceeds maxMetadataBytes."
            }
            NativeSessionAdapter.addId3v2Frame(handle, bytes, resourceLimits)
        }
    }

    /**
     * Replaces the frame at [index] with a typed frame while retaining its
     * position. Encoding support matches [addId3v2TypedFrame].
     */
    @Throws(TagLibException::class)
    public fun replaceId3v2TypedFrame(index: Int, frame: Id3v2TypedFrame): Unit {
        require(index >= 0) { "Frame index must not be negative." }
        withNativeSession { handle ->
            val info = NativeSessionAdapter.id3v2TagInfo(handle)
                ?: throw IllegalStateException("An existing ID3v2 tag is required.")
            validateTypedFrameLimits(frame)
            validateTypedArtworkBudget(
                frame, NativeSessionAdapter.id3v2Frames(handle), info.majorVersion,
                replacingIndex = index
            )
            val codec = Id3v2TypedFrameCodec
            require(codec.estimatedFrameSize(frame, info.majorVersion) <= resourceLimits.maxMetadataBytes) {
                "The encoded ID3v2 frame exceeds maxMetadataBytes."
            }
            val bytes = codec.encode(frame, info.majorVersion)
            require(bytes.size.toLong() <= resourceLimits.maxMetadataBytes) {
                "The encoded ID3v2 frame exceeds maxMetadataBytes."
            }
            NativeSessionAdapter.replaceId3v2Frame(handle, index, bytes, resourceLimits)
        }
    }

    private fun validateTypedArtworkBudget(
        frame: Id3v2TypedFrame,
        existingFrames: List<Id3v2FrameInfo>,
        majorVersion: Int,
        replacingIndex: Int?
    ) {
        val incomingSizes = collectTypedArtworkSizes(frame, 0)
        if (incomingSizes.isEmpty()) return
        val retainedSizes = ArrayList<Long>()
        existingFrames.filter { it.index != replacingIndex }.forEach { item ->
            val decoded = Id3v2TypedFrameCodec
                .decode(item, majorVersion, resourceLimits)
            retainedSizes += collectTypedArtworkSizes(decoded, 0)
        }
        require(retainedSizes.size + incomingSizes.size <= resourceLimits.maxArtworkCount) {
            "The ID3v2 artwork count exceeds maxArtworkCount."
        }
        require((retainedSizes + incomingSizes).all { it <= resourceLimits.maxArtworkBytes }) {
            "An ID3v2 picture exceeds maxArtworkBytes."
        }
        val retainedBytes = retainedSizes.fold(0L) { total, size ->
            require(size <= resourceLimits.maxTotalArtworkBytes -
                minOf(total, resourceLimits.maxTotalArtworkBytes)) {
                "The existing ID3v2 artwork exceeds maxTotalArtworkBytes."
            }
            total + size
        }
        val incomingBytes = incomingSizes.fold(0L) { total, size ->
            require(size <= resourceLimits.maxTotalArtworkBytes -
                minOf(total, resourceLimits.maxTotalArtworkBytes)) {
                "The new ID3v2 artwork exceeds maxTotalArtworkBytes."
            }
            total + size
        }
        require(incomingBytes <= resourceLimits.maxTotalArtworkBytes - retainedBytes) {
            "The ID3v2 artwork exceeds maxTotalArtworkBytes."
        }
    }

    private fun decodeTypedId3v2Frames(
        info: Id3v2TagInfo,
        rawFrames: List<Id3v2FrameInfo>
    ): List<Id3v2TypedFrame> {
        val typedFrames = rawFrames.map { frame ->
            Id3v2TypedFrameCodec.decode(frame, info.majorVersion, resourceLimits)
        }
        val totalCounter = intArrayOf(0)
        typedFrames.forEach { validateTypedFrameLimits(it, totalCounter = totalCounter) }
        val artworkSizes = typedFrames.flatMap { collectTypedArtworkSizes(it, 0) }
        require(artworkSizes.size <= resourceLimits.maxArtworkCount) {
            "The ID3v2 artwork count exceeds maxArtworkCount."
        }
        var artworkBytes = 0L
        artworkSizes.forEach { size ->
            require(size <= resourceLimits.maxArtworkBytes) {
                "An ID3v2 picture exceeds maxArtworkBytes."
            }
            require(size <= resourceLimits.maxTotalArtworkBytes -
                minOf(artworkBytes, resourceLimits.maxTotalArtworkBytes)) {
                "The ID3v2 artwork exceeds maxTotalArtworkBytes."
            }
            artworkBytes += size
        }
        return Collections.unmodifiableList(typedFrames)
    }

    private fun collectTypedArtworkSizes(frame: Id3v2TypedFrame, depth: Int): List<Long> {
        require(depth <= resourceLimits.containerLimits.maxContainerDepth) {
            "The embedded frame tree exceeds maxContainerDepth."
        }
        return when (frame) {
            is Id3v2TypedFrame.Picture -> listOf(frame.imageData.size.toLong())
            is Id3v2TypedFrame.Opaque ->
                if (frame.frameId == "APIC") listOf(frame.frameData.size.toLong()) else emptyList()
            is Id3v2TypedFrame.Chapter ->
                frame.embeddedFrames.flatMap { collectTypedArtworkSizes(it, depth + 1) }
            is Id3v2TypedFrame.TableOfContents ->
                frame.embeddedFrames.flatMap { collectTypedArtworkSizes(it, depth + 1) }
            else -> emptyList()
        }
    }

    private fun validateTypedFrameLimits(
        frame: Id3v2TypedFrame,
        depth: Int = 0,
        totalCounter: IntArray = intArrayOf(0)
    ) {
        totalCounter[0]++
        require(totalCounter[0] <= resourceLimits.containerLimits.maxTotalContainerItems) {
            "The typed ID3v2 frame tree exceeds maxTotalContainerItems."
        }
        require(depth <= resourceLimits.containerLimits.maxContainerDepth) {
            "The typed ID3v2 frame nesting exceeds maxContainerDepth."
        }
        when (frame) {
            is Id3v2TypedFrame.Text -> {
                require(frame.values.size <= resourceLimits.maxTextFields) {
                    "The text frame exceeds maxTextFields."
                }
                frame.values.forEach { value ->
                    require(value.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes) {
                        "A text value exceeds maxTextFieldBytes."
                    }
                }
                require((frame.description?.toByteArray(Charsets.UTF_8)?.size ?: 0)
                    <= resourceLimits.maxTextFieldBytes) {
                    "The text frame description exceeds maxTextFieldBytes."
                }
            }
            is Id3v2TypedFrame.Url -> {
                require(frame.url.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes &&
                    (frame.description?.toByteArray(Charsets.UTF_8)?.size ?: 0) <= resourceLimits.maxTextFieldBytes) {
                    "The URL frame exceeds maxTextFieldBytes."
                }
            }
            is Id3v2TypedFrame.Comment -> {
                require(frame.description.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes &&
                    frame.text.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes) {
                    "The comment exceeds maxTextFieldBytes."
                }
            }
            is Id3v2TypedFrame.Lyrics -> {
                require(frame.description.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes &&
                    frame.text.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes) {
                    "The lyrics frame exceeds maxTextFieldBytes."
                }
            }
            is Id3v2TypedFrame.Picture -> {
                require(frame.imageData.size.toLong() <= resourceLimits.maxArtworkBytes) {
                    "The picture exceeds maxArtworkBytes."
                }
                require(frame.mimeType.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxArtworkMimeBytes) {
                    "The picture MIME type exceeds maxArtworkMimeBytes."
                }
                require(frame.description.toByteArray(Charsets.UTF_8).size <=
                    resourceLimits.maxArtworkDescriptionBytes) {
                    "The picture description exceeds maxArtworkDescriptionBytes."
                }
            }
            is Id3v2TypedFrame.SynchronizedLyrics -> {
                require(frame.segments.size <= resourceLimits.maxTextFields) {
                    "The synchronized lyrics exceed maxTextFields."
                }
                require(frame.description.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes &&
                    frame.segments.all { it.text.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes }) {
                    "The synchronized lyrics exceed maxTextFieldBytes."
                }
            }
            is Id3v2TypedFrame.Identifier -> {
                require(frame.owner.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes &&
                    frame.identifier.size.toLong() <= resourceLimits.maxMetadataBytes) {
                    "The unique identifier exceeds the configured metadata budget."
                }
            }
            is Id3v2TypedFrame.Popularimeter -> {
                require(frame.email.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes &&
                    frame.counter.size.toLong() <= resourceLimits.maxMetadataBytes) {
                    "The popularimeter exceeds the configured metadata budget."
                }
            }
            is Id3v2TypedFrame.Private -> {
                require(frame.owner.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes &&
                    frame.data.size.toLong() <= resourceLimits.maxMetadataBytes) {
                    "The private frame exceeds the configured metadata budget."
                }
            }
            is Id3v2TypedFrame.EncapsulatedObject -> {
                require(frame.mimeType.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxArtworkMimeBytes &&
                    frame.fileName.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes &&
                    frame.description.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes &&
                    frame.objectData.size.toLong() <= resourceLimits.maxMetadataBytes) {
                    "The encapsulated object exceeds the configured metadata budget."
                }
            }
            is Id3v2TypedFrame.Ownership -> {
                require(frame.price.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes &&
                    frame.seller.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes) {
                    "The ownership frame exceeds maxTextFieldBytes."
                }
            }
            is Id3v2TypedFrame.RelativeVolume -> {
                require(frame.identification.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes &&
                    frame.channels.size <= resourceLimits.maxTextFields) {
                    "The relative-volume frame exceeds the configured metadata budget."
                }
            }
            is Id3v2TypedFrame.EventTiming -> {
                require(frame.events.size <= resourceLimits.maxTextFields) {
                    "The event-timing frame exceeds maxTextFields."
                }
            }
            is Id3v2TypedFrame.Chapter -> {
                require(frame.elementId.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes &&
                    frame.embeddedFrames.size <= resourceLimits.containerLimits.maxContainerItemsPerLevel) {
                    "The chapter frame exceeds the configured container budget."
                }
                require(frame.embeddedFrames.size <= resourceLimits.containerLimits.maxTotalContainerItems) {
                    "The chapter frame exceeds maxTotalContainerItems."
                }
                frame.embeddedFrames.forEach { validateTypedFrameLimits(it, depth + 1, totalCounter) }
            }
            is Id3v2TypedFrame.TableOfContents -> {
                require(frame.elementId.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes &&
                    frame.childElementIds.size <= resourceLimits.containerLimits.maxContainerItemsPerLevel &&
                    frame.embeddedFrames.size <= resourceLimits.containerLimits.maxContainerItemsPerLevel) {
                    "The table-of-contents frame exceeds the configured container budget."
                }
                require(frame.childElementIds.size <=
                    resourceLimits.containerLimits.maxTotalContainerItems - totalCounter[0]) {
                    "The table-of-contents child list exceeds maxTotalContainerItems."
                }
                totalCounter[0] += frame.childElementIds.size
                frame.childElementIds.forEach { child ->
                    require(child.toByteArray(Charsets.UTF_8).size <= resourceLimits.maxTextFieldBytes) {
                        "A table-of-contents child ID exceeds maxTextFieldBytes."
                    }
                }
                frame.embeddedFrames.forEach { validateTypedFrameLimits(it, depth + 1, totalCounter) }
            }
            is Id3v2TypedFrame.Podcast -> {
                require(frame.data.size.toLong() <= resourceLimits.maxMetadataBytes) {
                    "The podcast frame exceeds maxMetadataBytes."
                }
            }
            is Id3v2TypedFrame.Opaque -> {
                require(frame.frameData.size.toLong() <= resourceLimits.maxMetadataBytes) {
                    "The opaque frame exceeds maxMetadataBytes."
                }
            }
        }
    }

    /** Returns every frame with [frameId], preserving their relative order. */
    @Throws(TagLibException::class)
    public fun id3v2Frames(frameId: String): List<Id3v2FrameInfo> {
        require(frameId.length in 3..4 && frameId.all { it in 'A'..'Z' || it in '0'..'9' }) {
            "ID3v2 frame ID must contain three or four uppercase ASCII letters or digits."
        }
        return Collections.unmodifiableList(id3v2Frames().filter { it.frameId == frameId })
    }

    /** Returns the frame at [index], or null when the index is outside the frame list. */
    @Throws(TagLibException::class)
    public fun id3v2Frame(index: Int): Id3v2FrameInfo? {
        require(index >= 0) { "Frame index must not be negative." }
        return id3v2Frames().firstOrNull { it.index == index }
    }

    /** Adds a frame from its complete ID3v2 frame representation (header and payload). */
    @Throws(TagLibException::class)
    public fun addId3v2Frame(frameData: ByteArray): Unit {
        withNativeSession { handle ->
            NativeSessionAdapter.addId3v2Frame(handle, frameData, resourceLimits)
        }
    }

    /**
     * Replaces the frame at [index] while retaining its position in the frame sequence.
     * TagLib has no positional insertion API, so the native adapter rebuilds the pointer
     * sequence without copying or deleting the unaffected frames.
     */
    @Throws(TagLibException::class)
    public fun replaceId3v2Frame(index: Int, frameData: ByteArray): Unit {
        withNativeSession { handle ->
            NativeSessionAdapter.replaceId3v2Frame(handle, index, frameData, resourceLimits)
        }
    }

    /** Removes the frame at [index]. */
    @Throws(TagLibException::class)
    public fun removeId3v2Frame(index: Int): Unit {
        withNativeSession { handle -> NativeSessionAdapter.removeId3v2Frame(handle, index) }
    }

    /** Removes every frame whose four-character ID matches [frameId]. */
    @Throws(TagLibException::class)
    public fun removeId3v2Frames(frameId: String): Unit {
        withNativeSession { handle -> NativeSessionAdapter.removeId3v2Frames(handle, frameId) }
    }

    /** Returns the raw unsigned ID3v1 genre byte, or null when no ID3v1 tag exists. */
    @Throws(TagLibException::class)
    public fun id3v1GenreNumber(): Int? = id3v1TagInfo()?.genreNumber

    /**
     * Sets the raw ID3v1 genre byte without converting it through the canonical
     * genre-name table. Values from 0 through 255 are preserved.
     * An ID3v1 tag must already exist; call [createTag] explicitly otherwise.
     * The change remains in the Working Copy until [save] is called.
     */
    @Throws(TagLibException::class)
    public fun setId3v1GenreNumber(genreNumber: Int): Unit {
        require(genreNumber in 0..255) { "ID3v1 genre number must be between 0 and 255." }
        withNativeSession { handle ->
            NativeSessionAdapter.setId3v1GenreNumber(handle, genreNumber)
        }
    }

    /**
     * Reads common textual properties from one tag family without consulting
     * the TagUnion's preferred family.
     */
    @Throws(TagLibException::class)
    public fun properties(type: AudioTagType): Map<String, List<String>> =
        withNativeSession { handle -> NativeSessionAdapter.tagProperties(handle, type) }

    @Throws(TagLibException::class)
    public fun setProperties(
        type: AudioTagType,
        properties: Map<String, List<String>>
    ): TagWriteResult = withNativeSession { handle ->
        NativeSessionAdapter.setTagProperties(handle, type, properties, resourceLimits)
    }

    @Throws(TagLibException::class)
    public fun updateProperties(
        type: AudioTagType,
        properties: Map<String, List<String>>
    ): TagWriteResult = withNativeSession { handle ->
        NativeSessionAdapter.updateTagProperties(handle, type, properties, resourceLimits)
    }

    @Throws(TagLibException::class)
    public fun mergeProperties(
        type: AudioTagType,
        properties: Map<String, List<String>>
    ): TagWriteResult = withNativeSession { handle ->
        NativeSessionAdapter.mergeTagProperties(handle, type, properties, resourceLimits)
    }

    @Throws(TagLibException::class)
    public fun removeProperties(type: AudioTagType, keys: Set<String>): TagWriteResult =
        withNativeSession { handle ->
            NativeSessionAdapter.removeTagProperties(handle, type, keys, resourceLimits)
        }

    @Throws(TagLibException::class)
    public fun removeUnsupportedProperties(type: AudioTagType, keys: Set<String>): Unit {
        withNativeSession { handle ->
            NativeSessionAdapter.removeTagUnsupportedProperties(
                handle, type, keys, resourceLimits
            )
        }
    }

    @Throws(TagLibException::class)
    public fun complexPropertyKeys(type: AudioTagType): List<String> =
        withNativeSession { handle ->
            NativeSessionAdapter.tagComplexPropertyKeys(handle, type)
        }

    @Throws(TagLibException::class)
    public fun complexProperties(
        type: AudioTagType,
        key: String
    ): List<Map<String, ComplexValue>> = withNativeSession { handle ->
        NativeSessionAdapter.tagComplexProperties(handle, type, key, resourceLimits)
    }

    @Throws(TagLibException::class)
    public fun setComplexProperties(
        type: AudioTagType,
        key: String,
        values: List<Map<String, ComplexValue>>
    ): Boolean = withNativeSession { handle ->
        NativeSessionAdapter.setTagComplexProperties(handle, type, key, values, resourceLimits)
    }

    /**
     * Returns an immutable snapshot of common textual metadata.
     *
     * Values remain lists because a property can contain multiple entries.
     */
    @Throws(TagLibException::class)
    override fun properties(): Map<String, List<String>> {
        return withNativeSession { handle ->
            NativeSessionAdapter.tagSnapshot(handle).properties
        }
    }

    /**
     * Reads selected PropertyMap keys and optional common snapshots with one
     * native session lock and one JNI call.
     *
     * [propertyKeys] uses TagLib PropertyMap key names such as `TITLE` and
     * `ARTIST`. Only requested keys are returned. Audio properties, artwork
     * metadata (without image bytes), and format information are a closed set
     * of optional extras. Requesting an unsupported extra fails with a
     * [TagLibException] rather than silently omitting it.
     *
     * @throws IllegalArgumentException when no field is requested or a key is empty.
     * @throws TagLibException when the native read fails or a requested extra is unsupported.
     */
    @Throws(TagLibException::class)
    public fun read(
        propertyKeys: Set<String> = emptySet(),
        includeAudioProperties: Boolean = false,
        includeArtworkInfo: Boolean = false,
        includeFormatInfo: Boolean = false
    ): BatchReadResult {
        require(propertyKeys.isNotEmpty() || includeAudioProperties
                || includeArtworkInfo || includeFormatInfo) {
            "At least one batch-read field must be requested."
        }
        require(propertyKeys.none { it.isEmpty() }) {
            "PropertyMap keys must not be empty."
        }
        return withNativeSession { handle ->
            NativeSessionAdapter.readBatch(
                handle = handle,
                propertyKeys = propertyKeys.toList(),
                includeAudioProperties = includeAudioProperties,
                includeArtworkInfo = includeArtworkInfo,
                includeFormatInfo = includeFormatInfo
            )
        }
    }

    /**
     * Replaces the common textual metadata represented by [properties].
     * Changes remain in the private Working Copy until [save] is called.
     */
    @Throws(TagLibException::class)
    override fun setProperties(properties: Map<String, List<String>>): TagWriteResult {
        return withNativeSession { handle ->
            NativeSessionAdapter.setProperties(handle, properties, resourceLimits)
        }
    }

    /**
     * Replaces only the supplied common textual properties. Keys omitted from
     * [properties] remain unchanged. An empty value list removes that key.
     * Changes remain in the private Working Copy until [save] is called.
     */
    @Throws(TagLibException::class)
    public fun updateProperties(properties: Map<String, List<String>>): TagWriteResult {
        return withNativeSession { handle ->
            NativeSessionAdapter.updateProperties(handle, properties, resourceLimits)
        }
    }

    /**
     * Appends the supplied values to existing values for matching keys. Keys
     * omitted from [properties] remain unchanged; empty value lists are no-ops.
     * Changes remain in the private Working Copy until [save] is called.
     */
    @Throws(TagLibException::class)
    public fun mergeProperties(properties: Map<String, List<String>>): TagWriteResult {
        return withNativeSession { handle ->
            NativeSessionAdapter.mergeProperties(handle, properties, resourceLimits)
        }
    }

    /**
     * Removes the selected common textual property keys without replacing the
     * rest of the metadata. Key matching is case-insensitive.
     * Changes remain in the private Working Copy until [save] is called.
     */
    @Throws(TagLibException::class)
    public fun removeProperties(keys: Set<String>): TagWriteResult {
        return withNativeSession { handle ->
            NativeSessionAdapter.removeProperties(handle, keys, resourceLimits)
        }
    }

    /**
     * Returns the complex-property keys currently present in the parsed file.
     * This is not a complete list of keys the format can accept for writing.
     * The returned list is a detached immutable snapshot.
     */
    @Throws(TagLibException::class)
    public fun complexPropertyKeys(): List<String> = withNativeSession { handle ->
        NativeSessionAdapter.complexPropertyKeys(handle)
    }

    /**
     * Returns the typed complex-property records for a key supported by the
     * active format. [complexPropertyKeys] lists keys currently present; a
     * supported key may still return an empty list. Returned maps, lists, and
     * binary values are detached from the native parser.
     */
    @Throws(TagLibException::class)
    public fun complexProperties(key: String): List<Map<String, ComplexValue>> =
        withNativeSession { handle ->
            NativeSessionAdapter.complexProperties(handle, key, resourceLimits)
        }

    /**
     * Replaces all complex-property records for a key supported by the active
     * format, including a key that is not currently present. The return
     * value is false when the active TagLib tag implementation declines the
     * operation. Changes remain in the private Working Copy until [save].
     */
    @Throws(TagLibException::class)
    public fun setComplexProperties(
        key: String,
        values: List<Map<String, ComplexValue>>
    ): Boolean = withNativeSession { handle ->
        NativeSessionAdapter.setComplexProperties(handle, key, values, resourceLimits)
    }

    /**
     * Applies a group of metadata mutations to the private Working Copy and
     * saves the resulting file once. The transaction is serialized with every
     * other operation on this session; it does not publish the Working Copy.
     * Operations are applied in declaration order and the complete current
     * Working Copy is saved once, including mutations made through earlier
     * direct TagSession calls. The result lists only operations in this block.
     *
     * A declined operation is reported and later operations continue. An
     * exception stops the transaction. TagLib does not provide rollback; if
     * earlier mutations may have started, the native session is invalidated.
     * Fatal throwables are invalidated and rethrown unchanged. A failed save
     * also invalidates the session. Close it and open a fresh
     * session from the original source rather than retrying the damaged copy.
     * A successful save reparses and validates the Working Copy, except for
     * the unchanged Matroska fast path reported by [TagWriteTransactionResult.saveStatus].
     * Publication remains a separate [publish] call.
     */
    @Throws(TagLibException::class)
    public fun writeTransaction(
        block: TagWriteTransaction.() -> Unit
    ): TagWriteTransactionResult = executeWriteTransaction(
        transaction = TagWriteTransaction().apply(block),
        saveWorkingCopy = { handle -> NativeSessionAdapter.save(handle) }
    )

    /**
     * Applies an ordered transaction and saves using the requested ID3v2 version.
     * The selected version is supported only by formats with TagLib 2.3.2's
     * version-selectable save path; unsupported formats reject the save.
     */
    @Throws(TagLibException::class)
    public fun writeTransaction(
        version: Id3v2WriteVersion,
        block: TagWriteTransaction.() -> Unit
    ): TagWriteTransactionResult = executeWriteTransaction(
        transaction = TagWriteTransaction().apply(block),
        saveWorkingCopy = { handle -> NativeSessionAdapter.save(handle, version) }
    )

    /** Applies an ordered transaction and saves Matroska using [style]. */
    @Throws(TagLibException::class)
    public fun writeTransaction(
        style: MatroskaWriteStyle,
        block: TagWriteTransaction.() -> Unit
    ): TagWriteTransactionResult = executeWriteTransaction(
        transaction = TagWriteTransaction().apply(block),
        saveWorkingCopy = { handle -> NativeSessionAdapter.save(handle, style) }
    )

    private fun executeWriteTransaction(
        transaction: TagWriteTransaction,
        saveWorkingCopy: (Long) -> Boolean
    ): TagWriteTransactionResult {
        require(transaction.operations.isNotEmpty()) {
            "A write transaction must contain at least one operation."
        }
        return synchronized(lock) {
            check(!closed) { "The TagLib session is already closed." }
            transaction.operations.forEach { it.preflight(resourceLimits) }
            val results = ArrayList<TagWriteOperationResult>(transaction.operations.size)
            for ((index, operation) in transaction.operations.withIndex()) {
                try {
                    val outcome = operation.execute(this)
                    results += TagWriteOperationResult(
                        index = index,
                        operation = operation.name,
                        status = outcome.status,
                        detail = outcome.detail
                    )
                } catch (failure: Throwable) {
                    if (failure !is Exception) {
                        invalidateWriteStateAfterFatalFailure(failure)
                        throw failure
                    }
                    try {
                        var invalidated = false
                        var writeStateKnown = false
                        try {
                            invalidated = NativeSessionAdapter.isWriteFailed(nativeHandle)
                            writeStateKnown = true
                        } catch (inspectionFailure: Exception) {
                            failure.addSuppressed(inspectionFailure)
                        }
                        if (!invalidated && (index > 0 || !writeStateKnown)) {
                            try {
                                NativeSessionAdapter.invalidateWriteState(nativeHandle)
                                invalidated = true
                            } catch (invalidationFailure: Exception) {
                                failure.addSuppressed(invalidationFailure)
                                invalidated = true
                            }
                        }
                        results += TagWriteOperationResult(
                            index = index,
                            operation = operation.name,
                            status = TagWriteOperationStatus.FAILED_UNTRUSTED,
                            detail = failure.message ?: failure.javaClass.simpleName
                        )
                        for (remaining in index + 1 until transaction.operations.size) {
                            results += TagWriteOperationResult(
                                index = remaining,
                                operation = transaction.operations[remaining].name,
                                status = TagWriteOperationStatus.NOT_ATTEMPTED,
                                detail = "A previous operation failed."
                            )
                        }
                        return@synchronized TagWriteTransactionResult(
                            operations = results,
                            saved = false,
                            saveFailure = null,
                            sessionInvalidated = invalidated,
                            workingCopyReopenedAndValidated = false
                        )
                    } catch (handlingFailure: Throwable) {
                        invalidateWriteStateAfterFatalFailure(handlingFailure)
                        throw handlingFailure
                    }
                }
            }

            try {
                val reopenedAndValidated = saveWorkingCopy(nativeHandle)
                publishFailureRetryable = false
                TagWriteTransactionResult(
                    operations = results,
                    saved = true,
                    saveFailure = null,
                    sessionInvalidated = false,
                    workingCopyReopenedAndValidated = reopenedAndValidated
                )
            } catch (failure: Throwable) {
                if (failure !is Exception) {
                    invalidateWriteStateAfterFatalFailure(failure)
                    throw failure
                }
                try {
                    var invalidated = false
                    try {
                        invalidated = NativeSessionAdapter.isWriteFailed(nativeHandle)
                    } catch (inspectionFailure: Exception) {
                        failure.addSuppressed(inspectionFailure)
                    }
                    if (!invalidated) {
                        try {
                            NativeSessionAdapter.invalidateWriteState(nativeHandle)
                            invalidated = true
                        } catch (invalidationFailure: Exception) {
                            failure.addSuppressed(invalidationFailure)
                            invalidated = true
                        }
                    }
                    TagWriteTransactionResult(
                        operations = results,
                        saved = false,
                        saveFailure = failure.message ?: failure.javaClass.simpleName,
                        sessionInvalidated = invalidated,
                        workingCopyReopenedAndValidated = false
                    )
                } catch (handlingFailure: Throwable) {
                    invalidateWriteStateAfterFatalFailure(handlingFailure)
                    throw handlingFailure
                }
            }
        }
    }

    /**
     * Marks the native Working Copy unusable after a fatal transaction failure.
     * If native invalidation itself fails, close the session to prevent reuse.
     * The original throwable always remains the one propagated to the caller.
     */
    private fun invalidateWriteStateAfterFatalFailure(failure: Throwable) {
        publishFailureRetryable = false
        try {
            NativeSessionAdapter.invalidateWriteState(nativeHandle)
        } catch (invalidationFailure: Throwable) {
            addSuppressedSafely(failure, invalidationFailure)
            closed = true
            try {
                cleanupSession()?.let { cleanupFailure ->
                    addSuppressedSafely(failure, cleanupFailure)
                }
            } catch (cleanupFailure: Throwable) {
                addSuppressedSafely(failure, cleanupFailure)
            }
        }
    }

    private fun addSuppressedSafely(primary: Throwable, secondary: Throwable) {
        if (primary === secondary) {
            return
        }
        try {
            primary.addSuppressed(secondary)
        } catch (_: Throwable) {
            // Secondary failure reporting must never replace the original failure.
        }
    }

    /**
     * Saves pending TagLib mutations to the private Working Copy and reparses
     * the saved bytes to verify that the audio file remains valid. The original
     * destination is never modified by this operation.
     */
    @Throws(TagLibException::class)
    override public fun save(): Unit {
        withNativeSession { handle ->
            NativeSessionAdapter.save(handle)
            publishFailureRetryable = false
        }
    }

    /**
     * Saves using an explicit ID3v2 version on formats whose TagLib 2.3.2
     * adapter exposes a versioned save operation. MPEG, WAV, AIFF, DSF and
     * DSDIFF are supported; other formats reject this overload rather than
     * silently ignoring the requested version. The original destination is
     * not changed until [publish] is called.
     */
    @Throws(TagLibException::class)
    public fun save(version: Id3v2WriteVersion): Unit {
        withNativeSession { handle ->
            NativeSessionAdapter.save(handle, version)
            publishFailureRetryable = false
        }
    }

    /**
     * Saves a Matroska Working Copy using the selected TagLib write style.
     *
     * When a guarded SimpleTag or common-property mutation is pending, the
     * selected style is passed to TagLib's Matroska serializer. Mutations are
     * enabled only for writable sources with no pre-existing Tags block or
     * reported complex elements and with a complete Segment scan. Unchanged
     * copies retain the byte-identical save checkpoint. Other formats reject
     * this overload.
     */
    @Throws(TagLibException::class)
    public fun save(style: MatroskaWriteStyle): Unit {
        withNativeSession { handle ->
            NativeSessionAdapter.save(handle, style)
            publishFailureRetryable = false
        }
    }

    /**
     * Publishes a previously saved Working Copy to its original destination.
     * The no-argument overload uses VERIFIED mode for content URI destinations.
     * Local destinations retain their existing atomic publication behavior.
     */
    @Throws(TagLibException::class)
    override public fun publish(): TagPublicationResult = publish(PublishMode.VERIFIED)

    /**
     * Publishes the saved Working Copy. [mode] controls post-publication
     * read-back verification for content URI destinations; local publication
     * retains its existing atomic replacement and durability checks.
     */
    @Throws(TagLibException::class)
    override public fun publish(mode: PublishMode): TagPublicationResult {
        return withNativeSession { handle ->
            // Retryability describes only the most recent publication attempt.
            publishFailureRetryable = false
            try {
                check(workingCopy != null) {
                    "Publication requires a Context-backed Working Copy."
                }
                val result = when {
                    publicationTarget != null -> {
                        val nativeStatus = NativeSessionAdapter.publish(
                            handle = handle,
                            directoryFileDescriptor = publicationTarget.directoryDescriptor.fd,
                            destinationName = publicationTarget.destinationName,
                            temporaryName = ".taglib-publish-${UUID.randomUUID()}.tmp"
                        )
                        TagPublicationResult(
                            if (nativeStatus == 0) TagPublicationResult.Status.PUBLISHED_DURABLE
                            else TagPublicationResult.Status.PUBLISHED_DURABILITY_UNCONFIRMED
                        )
                    }
                    contentUriPublicationTarget != null -> {
                        val expectedDigest = if (mode == PublishMode.VERIFIED) {
                            digestWorkingCopy()
                        } else {
                            null
                        }
                        val descriptor = contentUriPublicationTarget.openWritableDescriptor()
                        var primaryFailure: Throwable? = null
                        var nativeStatus: Int? = null
                        try {
                            nativeStatus = NativeSessionAdapter.publishContentUri(
                                handle,
                                descriptor.fd
                            )
                        } catch (failure: Throwable) {
                            primaryFailure = failure
                            throw failure
                        } finally {
                            try {
                                descriptor.close()
                            } catch (cleanupFailure: Throwable) {
                                if (primaryFailure != null) {
                                    primaryFailure.addSuppressed(cleanupFailure)
                                } else {
                                    throw TagLibPublishException(
                                        "Content publication completed, but its provider descriptor could not be closed.",
                                        destinationMayBeModified = true,
                                        cause = cleanupFailure,
                                        reason = if (mode == PublishMode.VERIFIED) {
                                            TagLibPublishException.Reason.CONTENT_VERIFICATION_UNAVAILABLE
                                        } else {
                                            TagLibPublishException.Reason.PROVIDER_REJECTED
                                        }
                                    )
                                }
                            }
                        }

                        val durable = nativeStatus == 0
                        if (mode == PublishMode.FAST) {
                            TagPublicationResult(
                                if (durable) {
                                    TagPublicationResult.Status.PUBLISHED_CONTENT_URI_DURABLE
                                } else {
                                    TagPublicationResult.Status.PUBLISHED_CONTENT_URI_DURABILITY_UNCONFIRMED
                                }
                            )
                        } else {
                            val expected = requireNotNull(expectedDigest)
                            when (contentUriPublicationTarget.verifyReadable(
                                expected.size,
                                expected.sha256
                            )) {
                                ContentUriPublicationTarget.VerificationResult.VERIFIED ->
                                    TagPublicationResult(
                                        if (durable) {
                                            TagPublicationResult.Status.PUBLISHED_CONTENT_URI_VERIFIED_DURABLE
                                        } else {
                                            TagPublicationResult.Status.PUBLISHED_CONTENT_URI_VERIFIED_DURABILITY_UNCONFIRMED
                                        }
                                    )

                                ContentUriPublicationTarget.VerificationResult.UNAVAILABLE ->
                                    TagPublicationResult(
                                        if (durable) {
                                            TagPublicationResult.Status.PUBLISHED_CONTENT_URI_VERIFICATION_UNAVAILABLE_DURABLE
                                        } else {
                                            TagPublicationResult.Status.PUBLISHED_CONTENT_URI_VERIFICATION_UNAVAILABLE_DURABILITY_UNCONFIRMED
                                        }
                                    )

                                ContentUriPublicationTarget.VerificationResult.MISMATCH ->
                                    throw TagLibPublishException(
                                        "The content provider's read-back did not match the saved Working Copy.",
                                        destinationMayBeModified = true,
                                        reason = TagLibPublishException.Reason.CONTENT_VERIFY_FAILED
                                    )
                            }
                        }
                    }
                    else -> throw IllegalStateException(
                        "This session does not have a publishable destination."
                    )
                }
                publishFailureRetryable = false
                result
            } catch (failure: TagLibPermissionException) {
                // A permission failure reported before destination bytes are written leaves
                // the saved Working Copy available for a later publication attempt.
                publishFailureRetryable = true
                throw failure
            } catch (failure: TagLibPublishException) {
                publishFailureRetryable = !failure.destinationMayBeModified &&
                    failure.reason != TagLibPublishException.Reason.CONTENT_VERIFY_FAILED &&
                    failure.reason != TagLibPublishException.Reason.SOURCE_CHANGED
                throw failure
            }
        }
    }

    private fun digestWorkingCopy(): WorkingCopyDigest {
        val descriptor = requireNotNull(workingCopy).parcelFileDescriptor.fileDescriptor
        try {
            val status = Os.fstat(descriptor)
            if (!OsConstants.S_ISREG(status.st_mode) || status.st_size < 0L) {
                throw IOException("The saved Working Copy is not a regular file.")
            }

            val digest = MessageDigest.getInstance("SHA-256")
            val buffer = ByteArray(64 * 1024)
            var offset = 0L
            while (offset < status.st_size) {
                val requested = minOf(buffer.size.toLong(), status.st_size - offset).toInt()
                val count = preadWorkingCopy(descriptor, buffer, requested, offset)
                if (count <= 0) {
                    throw IOException("The Working Copy ended before its recorded size.")
                }
                digest.update(buffer, 0, count)
                offset += count.toLong()
            }
            val finalStatus = Os.fstat(descriptor)
            if (status.st_dev != finalStatus.st_dev ||
                status.st_ino != finalStatus.st_ino ||
                status.st_size != finalStatus.st_size ||
                status.st_mtime != finalStatus.st_mtime ||
                status.st_ctime != finalStatus.st_ctime
            ) {
                throw IOException("The Working Copy changed while its digest was calculated.")
            }
            return WorkingCopyDigest(status.st_size, digest.digest())
        } catch (cause: Exception) {
            throw TagLibPublishException(
                "Unable to calculate the saved Working Copy digest before publication.",
                destinationMayBeModified = false,
                cause = cause,
                reason = TagLibPublishException.Reason.CONTENT_VERIFICATION_UNAVAILABLE
            )
        }
    }
    private fun preadWorkingCopy(
        descriptor: java.io.FileDescriptor,
        buffer: ByteArray,
        requested: Int,
        offset: Long
    ): Int {
        while (true) {
            try {
                return Os.pread(descriptor, buffer, 0, requested, offset)
            } catch (cause: ErrnoException) {
                if (cause.errno != OsConstants.EINTR) {
                    throw cause
                }
            }
        }
    }

    private data class WorkingCopyDigest(
        val size: Long,
        val sha256: ByteArray
    )

    /**
     * Returns metadata for all embedded pictures without exposing their bytes.
     *
     * The native backend validates the configured per-image, count, and
     * aggregate artwork budgets before returning this snapshot. No image is
     * decoded by TagLib-Android.
     */
    @Throws(TagLibException::class)
    override public fun artwork(): List<ArtworkInfo> {
        return withNativeSession(NativeSessionAdapter::artworkInfo)
    }

    /**
     * Returns the native artwork representation and the fields it can preserve
     * for the detected format. This is a format-level descriptor, not a
     * per-image validation result.
     */
    @Throws(TagLibException::class)
    public fun artworkFormatDetails(): ArtworkFormatDetails = withNativeSession { handle ->
        ArtworkFormatDetails.forFormat(NativeSessionAdapter.formatInfo(handle).format)
    }

    /**
     * Returns a detached copy of one embedded picture's original bytes.
     *
     * The index is the position in [artwork]'s ordered snapshot. The session
     * lock serializes extraction with other operations and [close].
     *
     * @throws IndexOutOfBoundsException If no picture exists at [index].
     */
    @Throws(TagLibException::class)
    public fun getArtwork(index: Int): EmbeddedPicture {
        require(index >= 0) { "Artwork index must not be negative." }
        return withNativeSession { handle ->
            NativeSessionAdapter.artwork(handle, index)
        }
    }

    /**
     * Adds an embedded picture while preserving the current picture snapshot.
     * Returns false if the active format/session does not support artwork
     * mutation or TagLib declines the complete picture collection.
     */
    @Throws(TagLibException::class)
    public fun addArtwork(input: ArtworkInput): Boolean {
        NativeSessionAdapter.validateArtworkInput(input, resourceLimits)
        return mutateArtwork { records -> records.add(input.toComplexProperty()) }
    }

    /**
     * Replaces one picture at its current snapshot index.
     * Returns false if artwork mutation is unsupported or TagLib declines the collection.
     */
    @Throws(TagLibException::class)
    public fun replaceArtwork(index: Int, input: ArtworkInput): Boolean {
        require(index >= 0) { "Artwork index must not be negative." }
        NativeSessionAdapter.validateArtworkInput(input, resourceLimits)
        return mutateArtwork { records ->
            require(index < records.size) { "No embedded picture exists at index $index." }
            records[index] = input.toComplexProperty()
        }
    }

    /**
     * Removes one picture at its current snapshot index.
     * Returns false if artwork mutation is unsupported or TagLib declines the collection.
     */
    @Throws(TagLibException::class)
    public fun removeArtwork(index: Int): Boolean {
        require(index >= 0) { "Artwork index must not be negative." }
        return mutateArtwork { records ->
            require(index < records.size) { "No embedded picture exists at index $index." }
            records.removeAt(index)
        }
    }

    /**
     * Removes every embedded picture from the current file.
     * Returns false if artwork mutation is unsupported or TagLib declines the empty collection.
     */
    @Throws(TagLibException::class)
    public fun removeAllArtwork(): Boolean = mutateArtwork { records -> records.clear() }

    private inline fun mutateArtwork(
        mutation: (MutableList<Map<String, ComplexValue>>) -> Unit
    ): Boolean = synchronized(lock) {
        check(!closed) { "The TagLib session is already closed." }
        val handle = nativeHandle
        if (AudioCapability.EMBEDDED_PICTURES_WRITE !in NativeSessionAdapter.formatInfo(handle).capabilities) {
            return@synchronized false
        }
        val records = ArrayList(
            NativeSessionAdapter.complexProperties(handle, "PICTURE", resourceLimits)
        )
        mutation(records)
        NativeSessionAdapter.setComplexProperties(handle, "PICTURE", records, resourceLimits)
    }

    /**
     * Returns identifiers for metadata that TagLib could not map to common
     * textual properties.
     */
    @get:Throws(TagLibException::class)
    override val unsupportedData: List<String>
        get() = withNativeSession { handle ->
            NativeSessionAdapter.tagSnapshot(handle).unsupportedData
        }

    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    override var title: String?
        get() = properties()["TITLE"]?.firstOrNull()
        set(value) = updateConvenienceProperty("TITLE", value)

    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    override var artist: String?
        get() = properties()["ARTIST"]?.firstOrNull()
        set(value) = updateConvenienceProperty("ARTIST", value)

    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    override var album: String?
        get() = properties()["ALBUM"]?.firstOrNull()
        set(value) = updateConvenienceProperty("ALBUM", value)

    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    override var comment: String?
        get() = properties()["COMMENT"]?.firstOrNull()
        set(value) = updateConvenienceProperty("COMMENT", value)

    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    override var genre: String?
        get() = properties()["GENRE"]?.firstOrNull()
        set(value) = updateConvenienceProperty("GENRE", value)

    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    override var year: Int?
        get() = properties()["DATE"]?.firstOrNull()?.toIntOrNull()
        set(value) {
            require(value == null || value > 0) { "Year must be positive or null." }
            updateConvenienceProperty("DATE", value?.toString())
        }

    @get:Throws(TagLibException::class)
    @set:Throws(TagLibException::class)
    override var track: Int?
        get() = properties()["TRACKNUMBER"]?.firstOrNull()?.toIntOrNull()
        set(value) {
            require(value == null || value > 0) { "Track number must be positive or null." }
            updateConvenienceProperty("TRACKNUMBER", value?.toString())
        }

    @Throws(TagLibException::class)
    override fun removeUnsupportedProperties(keys: Set<String>) {
        withNativeSession { handle ->
            NativeSessionAdapter.removeUnsupportedProperties(handle, keys, resourceLimits)
        }
    }

    private inline fun <T> withNativeSession(
        operation: (Long) -> T
    ): T {
        return synchronized(lock) {
            check(!closed) {
                "The TagLib session is already closed."
            }
            operation(nativeHandle)
        }
    }

    private fun updateConvenienceProperty(key: String, value: String?) {
        val result = if (value == null) {
            removeProperties(setOf(key))
        } else {
            updateProperties(mapOf(key to listOf(value)))
        }
        if (!result.isComplete) {
            throw TagLibException(
                "The active audio format did not apply the $key convenience property."
            )
        }
    }

    /**
     * Closes the native parser and its duplicated descriptors, then closes
     * the Android source descriptor, removes the private working copy, and
     * releases the retained local publication directory descriptor.
     * Repeated calls have no effect.
     *
     * @throws IOException If native, Android, or working-copy cleanup fails.
     */
    @Throws(IOException::class)
    override fun close() {
        synchronized(lock) {
            if (closed) {
                return
            }
            closed = true

            val failure = cleanupSession()
            if (failure != null) {
                if (failure is Error) {
                    throw failure
                }
                when (failure) {
                    is IOException -> throw failure
                    else -> throw TagLibCleanupException(
                        "Failed to release the TagLib session.",
                        failure
                    )
                }
            }
        }
    }
}

private class TagSessionCleanupAction(
    private val nativeHandle: Long,
    private val sourceDescriptor: ParcelFileDescriptor,
    private val workingCopy: WorkingCopy?,
    private val publicationTarget: LocalPublicationTarget?,
    private val contentUriPublicationTarget: ContentUriPublicationTarget?
) {
    private val cleaned = AtomicBoolean(false)

    fun cleanup(): Throwable? {
        if (!cleaned.compareAndSet(false, true)) {
            return null
        }

        var failure: Throwable? = null

        fun record(cause: Throwable, message: String? = null) {
            val reported = if (message == null) cause else TagLibCleanupException(message, cause)
            val existing = failure
            if (existing == null) {
                failure = reported
            } else if (existing !== reported) {
                try {
                    existing.addSuppressed(reported)
                } catch (_: Throwable) {
                    // Failure aggregation must not interrupt release of later resources.
                }
            }
        }

        try {
            if (nativeHandle != 0L) {
                NativeSessionAdapter.close(nativeHandle)
            }
        } catch (cause: Throwable) {
            record(cause)
        }

        try {
            sourceDescriptor.close()
        } catch (cause: Throwable) {
            record(cause, "Failed to close the Android source descriptor.")
        }

        try {
            workingCopy?.close()
        } catch (cause: Throwable) {
            record(cause, "Failed to remove or release the private working copy.")
        }

        try {
            publicationTarget?.close()
        } catch (cause: Throwable) {
            record(cause, "Failed to close the local publication directory descriptor.")
        }

        try {
            contentUriPublicationTarget?.close()
        } catch (cause: Throwable) {
            record(cause, "Failed to release the content URI publication target.")
        }

        return failure
    }
}

private class TagSessionPhantomReference(
    session: TagSession,
    queue: ReferenceQueue<TagSession>,
    val cleanupAction: TagSessionCleanupAction
) : PhantomReference<TagSession>(session, queue)

private object TagSessionCleanupRegistry {
    private const val LOG_TAG = "TagLib-Android"
    private const val THREAD_NAME = "TagLib-Android-SessionCleanup"

    private val queue = ReferenceQueue<TagSession>()
    private val retainedReferences = ConcurrentHashMap.newKeySet<TagSessionPhantomReference>()
    private val workerStarted = AtomicBoolean(false)

    fun register(
        session: TagSession,
        cleanupAction: TagSessionCleanupAction
    ): () -> Throwable? {
        ensureWorkerStarted()

        val reference = TagSessionPhantomReference(session, queue, cleanupAction)
        retainedReferences.add(reference)

        return {
            retainedReferences.remove(reference)
            reference.clear()
            cleanupAction.cleanup()
        }
    }

    private fun ensureWorkerStarted() {
        if (!workerStarted.compareAndSet(false, true)) {
            return
        }

        try {
            Thread({ processQueue() }, THREAD_NAME).apply {
                isDaemon = true
            }.start()
        } catch (failure: Throwable) {
            workerStarted.set(false)
            throw failure
        }
    }

    private fun processQueue() {
        while (true) {
            val reference = try {
                queue.remove() as TagSessionPhantomReference
            } catch (_: InterruptedException) {
                continue
            }

            retainedReferences.remove(reference)
            try {
                try {
                    Log.w(
                        LOG_TAG,
                        "A TagSession was garbage-collected without close(); fallback cleanup is running."
                    )
                } catch (_: Throwable) {
                    // Logging must never prevent native and descriptor cleanup.
                }

                val failure = reference.cleanupAction.cleanup()
                if (failure != null) {
                    try {
                        Log.e(LOG_TAG, "Fallback cleanup of an abandoned TagSession failed.", failure)
                    } catch (_: Throwable) {
                        // Keep the dedicated cleanup worker alive even if logging fails.
                    }
                }
            } catch (failure: Throwable) {
                try {
                    Log.e(LOG_TAG, "Unexpected failure while cleaning an abandoned TagSession.", failure)
                } catch (_: Throwable) {
                    // Keep the dedicated cleanup worker alive even if logging fails.
                }
            } finally {
                reference.clear()
            }
        }
    }
}
