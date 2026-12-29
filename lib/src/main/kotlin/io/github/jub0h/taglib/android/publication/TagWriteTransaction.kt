package io.github.jub0h.taglib.android.publication

import io.github.jub0h.taglib.android.ResourceLimits
import io.github.jub0h.taglib.android.TagSession
import io.github.jub0h.taglib.android.ape.ApeItem
import io.github.jub0h.taglib.android.artwork.ArtworkInput
import io.github.jub0h.taglib.android.asf.AsfAttribute
import io.github.jub0h.taglib.android.core.AudioTagType
import io.github.jub0h.taglib.android.core.ComplexValue
import io.github.jub0h.taglib.android.internal.NativeSessionAdapter
import io.github.jub0h.taglib.android.id3.v2.Id3v2TypedFrame
import io.github.jub0h.taglib.android.matroska.MatroskaAttachmentInput
import io.github.jub0h.taglib.android.matroska.MatroskaChapterEdition
import io.github.jub0h.taglib.android.matroska.MatroskaSimpleTag
import io.github.jub0h.taglib.android.mp4.Mp4Chapter
import io.github.jub0h.taglib.android.mp4.Mp4ChapterSystem
import io.github.jub0h.taglib.android.mp4.Mp4CoverArt
import io.github.jub0h.taglib.android.mp4.Mp4Item
import java.util.LinkedHashMap

/**
 * Collects metadata mutations for [TagSession.writeTransaction]. Operations
 * are recorded in declaration order and are not executed until the DSL block
 * returns successfully. The resulting transaction can combine common and
 * format-specific mutations; each operation is normalized to one status.
 */
public class TagWriteTransaction internal constructor() {

    internal val operations = ArrayList<TagWriteTransactionOperation>()

    /** Replaces the complete common textual property map. */
    public fun setProperties(properties: Map<String, List<String>>): Unit {
        val snapshot = copyProperties(properties)
        add(
            "setProperties",
            { NativeSessionAdapter.validatePropertiesInput(snapshot, it) }
        ) { it.setProperties(snapshot).asOutcome() }
    }

    /** Updates only the supplied common textual properties. */
    public fun updateProperties(properties: Map<String, List<String>>): Unit {
        val snapshot = copyProperties(properties)
        add(
            "updateProperties",
            { NativeSessionAdapter.validatePropertiesInput(snapshot, it) }
        ) { it.updateProperties(snapshot).asOutcome() }
    }

    /** Appends values for the supplied common textual properties. */
    public fun mergeProperties(properties: Map<String, List<String>>): Unit {
        val snapshot = copyProperties(properties)
        add(
            "mergeProperties",
            { NativeSessionAdapter.validatePropertiesInput(snapshot, it) }
        ) { it.mergeProperties(snapshot).asOutcome() }
    }

    /** Removes selected common textual property keys. */
    public fun removeProperties(keys: Set<String>): Unit {
        val snapshot = keys.toSet()
        add(
            "removeProperties",
            { NativeSessionAdapter.validatePropertyKeysInput(snapshot, it) }
        ) { it.removeProperties(snapshot).asOutcome() }
    }

    /** Removes selected unsupported common metadata identifiers. */
    public fun removeUnsupportedProperties(keys: Set<String>): Unit {
        val snapshot = keys.toSet()
        add(
            "removeUnsupportedProperties",
            { NativeSessionAdapter.validateUnsupportedKeysInput(snapshot, it) }
        ) {
            it.removeUnsupportedProperties(snapshot)
            TagWriteTransactionOutcome()
        }
    }

    /** Replaces all textual properties in one concrete tag family. */
    public fun setTagProperties(type: AudioTagType, properties: Map<String, List<String>>): Unit {
        val snapshot = copyProperties(properties)
        add(
            "setTagProperties($type)",
            { NativeSessionAdapter.validateTagPropertiesInput(type, snapshot, it) }
        ) { it.setProperties(type, snapshot).asOutcome() }
    }

    /** Updates textual properties in one concrete tag family. */
    public fun updateTagProperties(type: AudioTagType, properties: Map<String, List<String>>): Unit {
        val snapshot = copyProperties(properties)
        add(
            "updateTagProperties($type)",
            { NativeSessionAdapter.validateTagPropertiesInput(type, snapshot, it) }
        ) { it.updateProperties(type, snapshot).asOutcome() }
    }

    /** Appends textual properties in one concrete tag family. */
    public fun mergeTagProperties(type: AudioTagType, properties: Map<String, List<String>>): Unit {
        val snapshot = copyProperties(properties)
        add(
            "mergeTagProperties($type)",
            { NativeSessionAdapter.validateTagPropertiesInput(type, snapshot, it) }
        ) { it.mergeProperties(type, snapshot).asOutcome() }
    }

    /** Removes textual properties from one concrete tag family. */
    public fun removeTagProperties(type: AudioTagType, keys: Set<String>): Unit {
        val snapshot = keys.toSet()
        add(
            "removeTagProperties($type)",
            { NativeSessionAdapter.validatePropertyKeysInput(snapshot, it) }
        ) { it.removeProperties(type, snapshot).asOutcome() }
    }

    /** Creates or replaces one MP4 chapter representation in the transaction's Working Copy. */
    public fun setMp4Chapters(system: Mp4ChapterSystem, chapters: List<Mp4Chapter>): Unit {
        val snapshot = chapters.toList()
        add(
            "setMp4Chapters($system)",
            { NativeSessionAdapter.validateMp4ChaptersInput(system, snapshot, it) }
        ) {
            if (it.setMp4Chapters(system, snapshot)) TagWriteTransactionOutcome()
            else TagWriteTransactionOutcome(
                TagWriteOperationStatus.NOT_APPLIED,
                "TagLib declined the MP4 chapter update."
            )
        }
    }

    /** Removes one MP4 chapter representation in the transaction's Working Copy. */
    public fun removeMp4Chapters(system: Mp4ChapterSystem): Unit = add("removeMp4Chapters($system)") {
        if (it.removeMp4Chapters(system)) TagWriteTransactionOutcome()
        else TagWriteTransactionOutcome(
            TagWriteOperationStatus.NOT_APPLIED,
            "TagLib declined the MP4 chapter removal."
        )
    }

    /** Creates or replaces one APE item in the transaction's Working Copy. */
    public fun setApeItem(item: ApeItem): Unit {
        add(
            "setApeItem(${item.key})",
            { NativeSessionAdapter.validateApeItemInput(item, it) }
        ) {
            it.setApeItem(item)
            TagWriteTransactionOutcome()
        }
    }

    /** Removes one non-read-only APE item in the transaction's Working Copy. */
    public fun removeApeItem(key: String): Unit {
        add(
            "removeApeItem($key)",
            { NativeSessionAdapter.validateApeKeyInput(key, it) }
        ) {
            it.removeApeItem(key)
            TagWriteTransactionOutcome()
        }
    }

    /** Replaces every value for one ASF attribute name with a single value. */
    public fun setAsfAttribute(attribute: AsfAttribute): Unit {
        add(
            "setAsfAttribute(${attribute.name})",
            { NativeSessionAdapter.validateAsfAttributeInput(attribute, it) }
        ) {
            it.setAsfAttribute(attribute)
            TagWriteTransactionOutcome()
        }
    }

    /** Replaces the complete multivalue collection for one ASF attribute name. */
    public fun setAsfAttributes(name: String, attributes: List<AsfAttribute>): Unit {
        val snapshot = attributes.toList()
        add(
            "setAsfAttributes($name)",
            { NativeSessionAdapter.validateAsfAttributesInput(name, snapshot, it) }
        ) {
            it.setAsfAttributes(name, snapshot)
            TagWriteTransactionOutcome()
        }
    }

    /** Appends one value to the named ASF attribute collection. */
    public fun addAsfAttribute(attribute: AsfAttribute): Unit {
        add(
            "addAsfAttribute(${attribute.name})",
            { NativeSessionAdapter.validateAsfAttributeInput(attribute, it) }
        ) {
            it.addAsfAttribute(attribute)
            TagWriteTransactionOutcome()
        }
    }

    /** Removes the complete ASF attribute collection for [name]. */
    public fun removeAsfAttribute(name: String): Unit {
        add(
            "removeAsfAttribute($name)",
            { NativeSessionAdapter.validateAsfAttributeNameInput(name, it) }
        ) {
            it.removeAsfAttribute(name)
            TagWriteTransactionOutcome()
        }
    }

    /** Creates or replaces one RIFF INFO field in the transaction Working Copy. */
    public fun setWavInfoField(id: String, value: String): Unit {
        add(
            "setWavInfoField($id)",
            { NativeSessionAdapter.validateWavInfoFieldInput(id, value, it) }
        ) {
            it.setWavInfoField(id, value)
            TagWriteTransactionOutcome()
        }
    }

    /** Removes one RIFF INFO field from the transaction Working Copy. */
    public fun removeWavInfoField(id: String): Unit {
        add(
            "removeWavInfoField($id)",
            { NativeSessionAdapter.validateWavInfoFieldIdInput(id, it) }
        ) {
            it.removeWavInfoField(id)
            TagWriteTransactionOutcome()
        }
    }

    /** Replaces or removes the raw WAV BEXT payload in transaction order. */
    public fun setWavBextData(data: ByteArray?): Unit {
        val snapshot = data?.copyOf()
        add(
            "setWavBextData",
            { NativeSessionAdapter.validateWavBextDataInput(snapshot, it) }
        ) {
            it.wavBextData = snapshot?.copyOf()
            TagWriteTransactionOutcome()
        }
    }

    /** Replaces or removes the complete WAV iXML text payload in transaction order. */
    public fun setWavIXMLData(data: String?): Unit {
        add(
            "setWavIXMLData",
            { NativeSessionAdapter.validateWavIXMLDataInput(data, it) }
        ) {
            it.wavIXMLData = data
            TagWriteTransactionOutcome()
        }
    }

    /** Replaces or removes the raw FLAC BEXT application-block payload. */
    public fun setFlacBextData(data: ByteArray?): Unit {
        val snapshot = data?.copyOf()
        add(
            "setFlacBextData",
            { NativeSessionAdapter.validateFlacBextDataInput(snapshot, it) }
        ) {
            it.flacBextData = snapshot?.copyOf()
            TagWriteTransactionOutcome()
        }
    }

    /** Replaces or removes the FLAC iXML application-block text payload. */
    public fun setFlacIXMLData(data: String?): Unit = add(
        "setFlacIXMLData",
        { NativeSessionAdapter.validateFlacIXMLDataInput(data, it) }
    ) {
        it.flacIXMLData = data
        TagWriteTransactionOutcome()
    }

    /** Adds one direct-child Matroska SimpleTag. */
    public fun addMatroskaSimpleTag(tag: MatroskaSimpleTag): Unit {
        val snapshot = copyMatroskaSimpleTag(tag)
        add(
            "addMatroskaSimpleTag(${snapshot.name})",
            { NativeSessionAdapter.validateMatroskaSimpleTagInput(snapshot, it) }
        ) {
            it.addMatroskaSimpleTag(snapshot).asOutcome(
                "TagLib declined the Matroska SimpleTag addition."
            )
        }
    }

    /** Replaces one direct-child Matroska SimpleTag at its current snapshot index. */
    public fun replaceMatroskaSimpleTag(index: Int, tag: MatroskaSimpleTag): Unit {
        require(index >= 0) { "Matroska SimpleTag index must not be negative." }
        val snapshot = copyMatroskaSimpleTag(tag)
        add(
            "replaceMatroskaSimpleTag($index)",
            { NativeSessionAdapter.validateMatroskaSimpleTagInput(snapshot, it) }
        ) {
            it.replaceMatroskaSimpleTag(index, snapshot).asOutcome(
                "TagLib declined the Matroska SimpleTag replacement."
            )
        }
    }

    /** Removes one direct-child Matroska SimpleTag at its current snapshot index. */
    public fun removeMatroskaSimpleTag(index: Int): Unit {
        require(index >= 0) { "Matroska SimpleTag index must not be negative." }
        add("removeMatroskaSimpleTag($index)") {
            it.removeMatroskaSimpleTag(index).asOutcome(
                "The Matroska SimpleTag was unavailable or could not be removed."
            )
        }
    }

    /** Removes all direct-child Matroska SimpleTags. */
    public fun removeAllMatroskaSimpleTags(): Unit = add("removeAllMatroskaSimpleTags") {
        it.removeAllMatroskaSimpleTags().asOutcome(
            "The Matroska SimpleTags could not be removed."
        )
    }

    /** Replaces every supported Matroska chapter edition. */
    public fun setMatroskaChapterEditions(editions: List<MatroskaChapterEdition>): Unit {
        val snapshot = editions.toList()
        add(
            "setMatroskaChapterEditions",
            { NativeSessionAdapter.validateMatroskaChapterEditionsInput(snapshot, it, forWrite = true) }
        ) {
            it.setMatroskaChapterEditions(snapshot).asOutcome(
                "TagLib declined the Matroska chapter-edition update."
            )
        }
    }

    /** Adds one Matroska attachment. */
    public fun addMatroskaAttachment(attachment: MatroskaAttachmentInput): Unit {
        val snapshot = copyMatroskaAttachmentInput(attachment)
        add(
            "addMatroskaAttachment(${snapshot.fileName})",
            { NativeSessionAdapter.validateMatroskaAttachmentInput(snapshot, it) }
        ) {
            it.addMatroskaAttachment(snapshot).asOutcome(
                "TagLib declined the Matroska attachment addition."
            )
        }
    }

    /** Replaces one Matroska attachment at its current snapshot index. */
    public fun replaceMatroskaAttachment(index: Int, attachment: MatroskaAttachmentInput): Unit {
        require(index >= 0) { "Matroska attachment index must not be negative." }
        val snapshot = copyMatroskaAttachmentInput(attachment)
        add(
            "replaceMatroskaAttachment($index)",
            { NativeSessionAdapter.validateMatroskaAttachmentInput(snapshot, it) }
        ) {
            it.replaceMatroskaAttachment(index, snapshot).asOutcome(
                "The Matroska attachment was unavailable or could not be replaced."
            )
        }
    }

    /** Removes one Matroska attachment at its current snapshot index. */
    public fun removeMatroskaAttachment(index: Int): Unit {
        require(index >= 0) { "Matroska attachment index must not be negative." }
        add("removeMatroskaAttachment($index)") {
            it.removeMatroskaAttachment(index).asOutcome(
                "The Matroska attachment was unavailable or could not be removed."
            )
        }
    }

    /** Removes all Matroska attachments. */
    public fun removeAllMatroskaAttachments(): Unit = add("removeAllMatroskaAttachments") {
        it.removeAllMatroskaAttachments().asOutcome(
            "The Matroska attachments could not be removed."
        )
    }

    /** Appends a complete raw ID3v2 frame representation. */
    public fun addId3v2Frame(frameData: ByteArray): Unit {
        val snapshot = frameData.copyOf()
        add(
            "addId3v2Frame",
            { NativeSessionAdapter.validateId3v2FrameDataInput(snapshot, it) }
        ) {
            it.addId3v2Frame(snapshot)
            TagWriteTransactionOutcome()
        }
    }

    /** Replaces an ID3v2 frame while retaining its position. */
    public fun replaceId3v2Frame(index: Int, frameData: ByteArray): Unit {
        require(index >= 0) { "ID3v2 frame index must not be negative." }
        val snapshot = frameData.copyOf()
        add(
            "replaceId3v2Frame($index)",
            { NativeSessionAdapter.validateId3v2FrameDataInput(snapshot, it) }
        ) {
            it.replaceId3v2Frame(index, snapshot)
            TagWriteTransactionOutcome()
        }
    }

    /** Removes one ID3v2 frame at its current snapshot index. */
    public fun removeId3v2Frame(index: Int): Unit {
        require(index >= 0) { "ID3v2 frame index must not be negative." }
        add("removeId3v2Frame($index)") {
            it.removeId3v2Frame(index)
            TagWriteTransactionOutcome()
        }
    }

    /** Removes every ID3v2 frame with the selected four-character identifier. */
    public fun removeId3v2Frames(frameId: String): Unit {
        add(
            "removeId3v2Frames($frameId)",
            { NativeSessionAdapter.validateId3v2FrameIdInput(frameId) }
        ) {
            it.removeId3v2Frames(frameId)
            TagWriteTransactionOutcome()
        }
    }

    /** Appends a typed ID3v2 frame after validating the current tag version and budgets. */
    public fun addId3v2TypedFrame(frame: Id3v2TypedFrame): Unit = add("addId3v2TypedFrame(${frame.frameId})") {
        it.addId3v2TypedFrame(frame)
        TagWriteTransactionOutcome()
    }

    /** Replaces a typed ID3v2 frame at its current snapshot index. */
    public fun replaceId3v2TypedFrame(index: Int, frame: Id3v2TypedFrame): Unit {
        require(index >= 0) { "ID3v2 frame index must not be negative." }
        add("replaceId3v2TypedFrame($index, ${frame.frameId})") {
            it.replaceId3v2TypedFrame(index, frame)
            TagWriteTransactionOutcome()
        }
    }

    /** Creates or replaces one MP4 item in the transaction's Working Copy. */
    public fun setMp4Item(item: Mp4Item): Unit {
        add(
            "setMp4Item(${item.key})",
            { NativeSessionAdapter.validateMp4ItemInput(item, it) }
        ) {
            it.setMp4Item(item)
            TagWriteTransactionOutcome()
        }
    }

    /** Removes one MP4 item from the transaction's Working Copy. */
    public fun removeMp4Item(key: String): Unit {
        add(
            "removeMp4Item($key)",
            { NativeSessionAdapter.validateMp4KeyInput(key, it) }
        ) {
            it.removeMp4Item(key)
            TagWriteTransactionOutcome()
        }
    }

    /** Replaces the complete MP4 `covr` collection; an empty list removes it. */
    public fun setMp4CoverArt(coverArts: List<Mp4CoverArt>): Unit {
        val snapshot = copyMp4CoverArt(coverArts)
        add(
            "setMp4CoverArt",
            { NativeSessionAdapter.validateMp4CoverArtInput(snapshot, it) }
        ) {
            if (it.setMp4CoverArt(snapshot)) TagWriteTransactionOutcome() else notAppliedMp4CoverArt()
        }
    }

    /** Appends one MP4 cover-art image. */
    public fun addMp4CoverArt(coverArt: Mp4CoverArt): Unit {
        val snapshot = coverArt
        add(
            "addMp4CoverArt",
            { NativeSessionAdapter.validateMp4CoverArtInput(listOf(snapshot), it) }
        ) {
            if (it.addMp4CoverArt(snapshot)) TagWriteTransactionOutcome() else notAppliedMp4CoverArt()
        }
    }

    /** Replaces one MP4 cover-art image at its current index. */
    public fun replaceMp4CoverArt(index: Int, coverArt: Mp4CoverArt): Unit {
        require(index >= 0) { "MP4 cover-art index must not be negative." }
        val snapshot = coverArt
        add(
            "replaceMp4CoverArt($index)",
            { NativeSessionAdapter.validateMp4CoverArtInput(listOf(snapshot), it) }
        ) {
            if (it.replaceMp4CoverArt(index, snapshot)) TagWriteTransactionOutcome() else notAppliedMp4CoverArt()
        }
    }

    /** Removes one MP4 cover-art image at its current index. */
    public fun removeMp4CoverArt(index: Int): Unit {
        require(index >= 0) { "MP4 cover-art index must not be negative." }
        add("removeMp4CoverArt($index)") {
            if (it.removeMp4CoverArt(index)) TagWriteTransactionOutcome() else notAppliedMp4CoverArt()
        }
    }

    /** Explicitly removes the complete MP4 `covr` item, including opaque data. */
    public fun removeAllMp4CoverArt(): Unit = add("removeAllMp4CoverArt") {
        if (it.removeAllMp4CoverArt()) TagWriteTransactionOutcome() else notAppliedMp4CoverArt()
    }

    /** Replaces the raw ID3v1 genre byte without canonical-name conversion. */
    public fun setId3v1GenreNumber(genreNumber: Int): Unit {
        require(genreNumber in 0..255) {
            "ID3v1 genre number must be between 0 and 255."
        }
        add("setId3v1GenreNumber($genreNumber)") {
            it.setId3v1GenreNumber(genreNumber)
            TagWriteTransactionOutcome()
        }
    }

    /** Removes unsupported metadata identifiers from one concrete tag family. */
    public fun removeTagUnsupportedProperties(type: AudioTagType, keys: Set<String>): Unit {
        val snapshot = keys.toSet()
        add(
            "removeTagUnsupportedProperties($type)",
            { NativeSessionAdapter.validateUnsupportedKeysInput(snapshot, it) }
        ) {
            it.removeUnsupportedProperties(type, snapshot)
            TagWriteTransactionOutcome()
        }
    }

    /** Replaces common complex-property records. */
    public fun setComplexProperties(key: String, values: List<Map<String, ComplexValue>>): Unit {
        val snapshot = copyComplexProperties(values)
        add(
            "setComplexProperties($key)",
            { NativeSessionAdapter.validateComplexPropertiesInput(key, snapshot, it) }
        ) {
            if (it.setComplexProperties(key, snapshot)) {
                TagWriteTransactionOutcome()
            } else {
                TagWriteTransactionOutcome(
                    TagWriteOperationStatus.NOT_APPLIED,
                    "TagLib declined the complex-property update."
                )
            }
        }
    }

    /** Replaces complex-property records in one concrete tag family. */
    public fun setTagComplexProperties(
        type: AudioTagType,
        key: String,
        values: List<Map<String, ComplexValue>>
    ): Unit {
        val snapshot = copyComplexProperties(values)
        add(
            "setTagComplexProperties($type, $key)",
            { NativeSessionAdapter.validateComplexPropertiesInput(key, snapshot, it) }
        ) {
            if (it.setComplexProperties(type, key, snapshot)) {
                TagWriteTransactionOutcome()
            } else {
                TagWriteTransactionOutcome(
                    TagWriteOperationStatus.NOT_APPLIED,
                    "TagLib declined the complex-property update."
                )
            }
        }
    }

    /** Adds an embedded picture and preserves pictures already present. */
    public fun addArtwork(input: ArtworkInput): Unit = add(
        "addArtwork",
        { NativeSessionAdapter.validateArtworkInput(input, it) }
    ) { if (it.addArtwork(input)) TagWriteTransactionOutcome() else notAppliedArtwork() }

    /** Replaces the picture at its current snapshot index. */
    public fun replaceArtwork(index: Int, input: ArtworkInput): Unit {
        require(index >= 0) { "Artwork index must not be negative." }
        add(
            "replaceArtwork($index)",
            { NativeSessionAdapter.validateArtworkInput(input, it) }
        ) { if (it.replaceArtwork(index, input)) TagWriteTransactionOutcome() else notAppliedArtwork() }
    }

    /** Removes the picture at its current snapshot index. */
    public fun removeArtwork(index: Int): Unit {
        require(index >= 0) { "Artwork index must not be negative." }
        add("removeArtwork($index)") {
            if (it.removeArtwork(index)) TagWriteTransactionOutcome() else notAppliedArtwork()
        }
    }

    /** Removes all embedded pictures. */
    public fun removeAllArtwork(): Unit = add("removeAllArtwork") {
        if (it.removeAllArtwork()) TagWriteTransactionOutcome() else notAppliedArtwork()
    }

    private fun notAppliedArtwork() = TagWriteTransactionOutcome(
        TagWriteOperationStatus.NOT_APPLIED,
        "TagLib declined the artwork update."
    )

    /** Creates an in-memory tag object for the selected family. */
    public fun createTag(type: AudioTagType): Unit = add("createTag($type)") {
        it.createTag(type)
        TagWriteTransactionOutcome()
    }

    /** Removes the selected tag family when the format supports selective strip. */
    public fun stripTag(type: AudioTagType): Unit = add("stripTag($type)") {
        it.stripTag(type)
        TagWriteTransactionOutcome()
    }

    private fun add(
        name: String,
        preflight: (ResourceLimits) -> Unit = {},
        execute: (TagSession) -> TagWriteTransactionOutcome
    ) {
        operations += TagWriteTransactionOperation(name, preflight, execute)
    }

    private fun copyMp4CoverArt(source: List<Mp4CoverArt>): List<Mp4CoverArt> =
        source.map { Mp4CoverArt(it.format, it.copyData()) }

    private fun copyMatroskaSimpleTag(source: MatroskaSimpleTag): MatroskaSimpleTag =
        MatroskaSimpleTag(
            name = source.name,
            value = source.value,
            binaryValue = source.copyBinaryValue(),
            targetTypeValue = source.targetTypeValue,
            language = source.language,
            defaultLanguage = source.defaultLanguage,
            trackUid = source.trackUid,
            editionUid = source.editionUid,
            chapterUid = source.chapterUid,
            attachmentUid = source.attachmentUid
        )

    private fun copyMatroskaAttachmentInput(
        source: MatroskaAttachmentInput
    ): MatroskaAttachmentInput = MatroskaAttachmentInput(
        fileName = source.fileName,
        mediaType = source.mediaType,
        data = source.data,
        description = source.description,
        uid = source.uid
    )

    private fun Boolean.asOutcome(detail: String): TagWriteTransactionOutcome =
        if (this) TagWriteTransactionOutcome() else TagWriteTransactionOutcome(
            TagWriteOperationStatus.NOT_APPLIED,
            detail
        )

    private fun notAppliedMp4CoverArt() = TagWriteTransactionOutcome(
        TagWriteOperationStatus.NOT_APPLIED,
        "The MP4 covr item is opaque and was not overwritten."
    )

    private fun copyProperties(source: Map<String, List<String>>): Map<String, List<String>> =
        LinkedHashMap<String, List<String>>(source.size).apply {
            source.forEach { (key, values) -> put(key, values.toList()) }
        }

    private fun copyComplexProperties(
        source: List<Map<String, ComplexValue>>
    ): List<Map<String, ComplexValue>> = source.map { record ->
        LinkedHashMap(record)
    }

    private fun TagWriteResult.asOutcome(): TagWriteTransactionOutcome =
        if (isComplete) TagWriteTransactionOutcome() else TagWriteTransactionOutcome(
            TagWriteOperationStatus.PARTIALLY_APPLIED,
            "TagLib did not apply every supplied property: ${unhandledProperties.keys.joinToString()}."
        )
}

internal class TagWriteTransactionOperation(
    val name: String,
    val preflight: (ResourceLimits) -> Unit,
    val execute: (TagSession) -> TagWriteTransactionOutcome
)

internal class TagWriteTransactionOutcome(
    val status: TagWriteOperationStatus = TagWriteOperationStatus.APPLIED,
    val detail: String? = null
)
