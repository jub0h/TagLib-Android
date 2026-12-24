package io.github.jub0h.taglib.android

import io.github.jub0h.taglib.android.internal.NativeSessionAdapter
import java.util.LinkedHashMap

/**
 * Collects metadata mutations for [TagSession.writeTransaction]. Operations
 * are recorded in declaration order and are not executed until the DSL block
 * returns successfully.
 */
class TagWriteTransaction internal constructor() {

    internal val operations = ArrayList<TagWriteTransactionOperation>()

    /** Replaces the complete common textual property map. */
    fun setProperties(properties: Map<String, List<String>>) {
        val snapshot = copyProperties(properties)
        add(
            "setProperties",
            { NativeSessionAdapter.validatePropertiesInput(snapshot, it) }
        ) { it.setProperties(snapshot).asOutcome() }
    }

    /** Updates only the supplied common textual properties. */
    fun updateProperties(properties: Map<String, List<String>>) {
        val snapshot = copyProperties(properties)
        add(
            "updateProperties",
            { NativeSessionAdapter.validatePropertiesInput(snapshot, it) }
        ) { it.updateProperties(snapshot).asOutcome() }
    }

    /** Appends values for the supplied common textual properties. */
    fun mergeProperties(properties: Map<String, List<String>>) {
        val snapshot = copyProperties(properties)
        add(
            "mergeProperties",
            { NativeSessionAdapter.validatePropertiesInput(snapshot, it) }
        ) { it.mergeProperties(snapshot).asOutcome() }
    }

    /** Removes selected common textual property keys. */
    fun removeProperties(keys: Set<String>) {
        val snapshot = keys.toSet()
        add(
            "removeProperties",
            { NativeSessionAdapter.validatePropertyKeysInput(snapshot, it) }
        ) { it.removeProperties(snapshot).asOutcome() }
    }

    /** Removes selected unsupported common metadata identifiers. */
    fun removeUnsupportedProperties(keys: Set<String>) {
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
    fun setTagProperties(type: AudioTagType, properties: Map<String, List<String>>) {
        val snapshot = copyProperties(properties)
        add(
            "setTagProperties($type)",
            { NativeSessionAdapter.validateTagPropertiesInput(type, snapshot, it) }
        ) { it.setProperties(type, snapshot).asOutcome() }
    }

    /** Updates textual properties in one concrete tag family. */
    fun updateTagProperties(type: AudioTagType, properties: Map<String, List<String>>) {
        val snapshot = copyProperties(properties)
        add(
            "updateTagProperties($type)",
            { NativeSessionAdapter.validateTagPropertiesInput(type, snapshot, it) }
        ) { it.updateProperties(type, snapshot).asOutcome() }
    }

    /** Appends textual properties in one concrete tag family. */
    fun mergeTagProperties(type: AudioTagType, properties: Map<String, List<String>>) {
        val snapshot = copyProperties(properties)
        add(
            "mergeTagProperties($type)",
            { NativeSessionAdapter.validateTagPropertiesInput(type, snapshot, it) }
        ) { it.mergeProperties(type, snapshot).asOutcome() }
    }

    /** Removes textual properties from one concrete tag family. */
    fun removeTagProperties(type: AudioTagType, keys: Set<String>) {
        val snapshot = keys.toSet()
        add(
            "removeTagProperties($type)",
            { NativeSessionAdapter.validatePropertyKeysInput(snapshot, it) }
        ) { it.removeProperties(type, snapshot).asOutcome() }
    }

    /** Creates or replaces one MP4 item in the transaction's Working Copy. */
    fun setMp4Item(item: Mp4Item) {
        add(
            "setMp4Item(${item.key})",
            { NativeSessionAdapter.validateMp4ItemInput(item, it) }
        ) {
            it.setMp4Item(item)
            TagWriteTransactionOutcome()
        }
    }

    /** Removes one MP4 item from the transaction's Working Copy. */
    fun removeMp4Item(key: String) {
        add(
            "removeMp4Item($key)",
            { NativeSessionAdapter.validateMp4KeyInput(key, it) }
        ) {
            it.removeMp4Item(key)
            TagWriteTransactionOutcome()
        }
    }

    /** Replaces the raw ID3v1 genre byte without canonical-name conversion. */
    fun setId3v1GenreNumber(genreNumber: Int) {
        require(genreNumber in 0..255) {
            "ID3v1 genre number must be between 0 and 255."
        }
        add("setId3v1GenreNumber($genreNumber)") {
            it.setId3v1GenreNumber(genreNumber)
            TagWriteTransactionOutcome()
        }
    }

    /** Removes unsupported metadata identifiers from one concrete tag family. */
    fun removeTagUnsupportedProperties(type: AudioTagType, keys: Set<String>) {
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
    fun setComplexProperties(key: String, values: List<Map<String, ComplexValue>>) {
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
    fun setTagComplexProperties(
        type: AudioTagType,
        key: String,
        values: List<Map<String, ComplexValue>>
    ) {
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
    fun addArtwork(input: ArtworkInput) = add(
        "addArtwork",
        { NativeSessionAdapter.validateArtworkInput(input, it) }
    ) { if (it.addArtwork(input)) TagWriteTransactionOutcome() else notAppliedArtwork() }

    /** Replaces the picture at its current snapshot index. */
    fun replaceArtwork(index: Int, input: ArtworkInput) {
        require(index >= 0) { "Artwork index must not be negative." }
        add(
            "replaceArtwork($index)",
            { NativeSessionAdapter.validateArtworkInput(input, it) }
        ) { if (it.replaceArtwork(index, input)) TagWriteTransactionOutcome() else notAppliedArtwork() }
    }

    /** Removes the picture at its current snapshot index. */
    fun removeArtwork(index: Int) {
        require(index >= 0) { "Artwork index must not be negative." }
        add("removeArtwork($index)") {
            if (it.removeArtwork(index)) TagWriteTransactionOutcome() else notAppliedArtwork()
        }
    }

    /** Removes all embedded pictures. */
    fun removeAllArtwork() = add("removeAllArtwork") {
        if (it.removeAllArtwork()) TagWriteTransactionOutcome() else notAppliedArtwork()
    }

    private fun notAppliedArtwork() = TagWriteTransactionOutcome(
        TagWriteOperationStatus.NOT_APPLIED,
        "TagLib declined the artwork update."
    )

    /** Creates an in-memory tag object for the selected family. */
    fun createTag(type: AudioTagType) = add("createTag($type)") {
        it.createTag(type)
        TagWriteTransactionOutcome()
    }

    /** Removes the selected tag family when the format supports selective strip. */
    fun stripTag(type: AudioTagType) = add("stripTag($type)") {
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
