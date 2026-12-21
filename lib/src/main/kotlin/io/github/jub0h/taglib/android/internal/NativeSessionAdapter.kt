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
import java.util.Collections
import java.util.LinkedHashMap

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
            AudioFormatInfo(
                format = AudioFormat.valueOf(native.formatName),
                mimeType = native.mimeType,
                capabilities = native.capabilityNames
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
}

internal data class TagMetadataSnapshot(
    val properties: Map<String, List<String>>,
    val unsupportedData: List<String>
)
