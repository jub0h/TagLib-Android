package io.github.jub0h.taglib.android.internal

import android.system.ErrnoException
import io.github.jub0h.taglib.android.AudioCapability
import io.github.jub0h.taglib.android.AudioFormat
import io.github.jub0h.taglib.android.AudioFormatInfo
import io.github.jub0h.taglib.android.AudioProperties
import io.github.jub0h.taglib.android.AudioTagType
import io.github.jub0h.taglib.android.ArtworkInfo
import io.github.jub0h.taglib.android.EmbeddedPicture
import io.github.jub0h.taglib.android.OpenOptions
import io.github.jub0h.taglib.android.PictureType
import io.github.jub0h.taglib.android.ResourceLimits
import io.github.jub0h.taglib.android.TagWriteResult
import java.util.Collections
import java.util.LinkedHashMap
import java.util.LinkedHashSet

/**
 * Kotlin-facing adapter kept in the JNI bridge package so package-private
 * Java bridge classes and transport DTOs remain inaccessible to consumers.
 */
internal object NativeSessionAdapter {

    fun lockFile(fileDescriptor: Int, nonBlocking: Boolean) {
        NativeBridge.ensureLoaded()
        val error = NativeBridge.nativeLockFile(fileDescriptor, nonBlocking)
        if (error != 0) {
            throw ErrnoException("flock", error)
        }
    }

    fun unlockFile(fileDescriptor: Int) {
        NativeBridge.ensureLoaded()
        val error = NativeBridge.nativeUnlockFile(fileDescriptor)
        if (error != 0) {
            throw ErrnoException("flock", error)
        }
    }

    fun open(
        sourceFileDescriptor: Int,
        workingCopyFileDescriptor: Int,
        options: OpenOptions
    ): Long {
        require(sourceFileDescriptor >= 0) {
            "The source file descriptor must be valid."
        }
        require(workingCopyFileDescriptor >= -1) {
            "The working-copy file descriptor must be valid or absent."
        }

        return translate {
            NativeBridge.ensureLoaded()
            val limits = options.resourceLimits
            NativeBridge.nativeOpen(
                sourceFileDescriptor,
                workingCopyFileDescriptor,
                workingCopyFileDescriptor < 0,
                limits.maxFileSizeBytes ?: 0L,
                limits.maxSingleReadBytes,
                limits.maxMetadataBytes,
                limits.maxTextFieldBytes,
                limits.maxTextFields,
                limits.maxArtworkBytes,
                limits.maxArtworkCount,
                limits.maxTotalArtworkBytes,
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
                    limits.scanLimits.maxScanSeekOperations
                )
            )
        }
    }

    fun audioProperties(handle: Long): AudioProperties {
        return translate {
            val native = NativeBridge.nativeGetAudioProperties(handle)
            AudioProperties(
                durationMillis = native.durationMillis.takeIf { it > 0L },
                bitrateKbps = native.bitrateKbps.takeIf { it > 0 },
                sampleRateHz = native.sampleRateHz.takeIf { it > 0 },
                channels = native.channels.takeIf { it > 0 }
            )
        }
    }

    fun formatInfo(handle: Long): AudioFormatInfo {
        return translate {
            val native = NativeBridge.nativeGetFormatInfo(handle)
            AudioFormatInfo.fromNative(
                format = AudioFormat.valueOf(native.formatName),
                mimeType = native.mimeType,
                formatCapabilities = native.formatCapabilityNames
                    .mapTo(LinkedHashSet()) { AudioCapability.valueOf(it) },
                sessionCapabilities = native.sessionCapabilityNames
                    .mapTo(LinkedHashSet()) { AudioCapability.valueOf(it) },
                presentTagTypes = native.presentTagTypeNames
                    .mapTo(LinkedHashSet()) { AudioTagType.valueOf(it) }
            )
        }
    }

    fun tagSnapshot(handle: Long): TagMetadataSnapshot {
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

    fun setProperties(
        handle: Long,
        properties: Map<String, List<String>>,
        limits: ResourceLimits
    ): TagWriteResult = applyProperties(
        handle, properties, limits,
        { session, keys, values -> NativeBridge.nativeSetProperties(session, keys, values) }
    )

    fun updateProperties(
        handle: Long,
        properties: Map<String, List<String>>,
        limits: ResourceLimits
    ): TagWriteResult = applyProperties(
        handle, properties, limits,
        { session, keys, values -> NativeBridge.nativeUpdateProperties(session, keys, values) }
    )

    fun mergeProperties(
        handle: Long,
        properties: Map<String, List<String>>,
        limits: ResourceLimits
    ): TagWriteResult = applyProperties(
        handle, properties, limits,
        { session, keys, values -> NativeBridge.nativeMergeProperties(session, keys, values) }
    )

    fun removeProperties(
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

    fun removeUnsupportedProperties(handle: Long, keys: Set<String>, limits: ResourceLimits) {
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

    fun artworkInfo(handle: Long): List<ArtworkInfo> {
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

    fun artwork(handle: Long, index: Int): EmbeddedPicture {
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
            EmbeddedPicture(info, native.data)
        }
    }

    fun ioMetrics(handle: Long): IoMetricsSnapshot {
        return translate {
            val native = NativeBridge.nativeGetIoMetrics(handle)
            IoMetricsSnapshot(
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

    fun save(handle: Long) {
        translate { NativeBridge.nativeSave(handle) }
    }

    fun publish(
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

    fun publishContentUri(handle: Long, destinationFileDescriptor: Int): Int {
        require(destinationFileDescriptor >= 0) {
            "The content destination descriptor must be valid."
        }
        return translate {
            NativeBridge.nativePublishContentUri(handle, destinationFileDescriptor)
        }
    }

    fun close(handle: Long) {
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
