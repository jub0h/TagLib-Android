package io.github.jub0h.taglib.android

import android.os.ParcelFileDescriptor
import io.github.jub0h.taglib.android.internal.IoMetricsSnapshot
import io.github.jub0h.taglib.android.internal.NativeSessionAdapter
import io.github.jub0h.taglib.android.internal.WorkingCopy
import java.io.Closeable
import java.io.IOException
import java.util.LinkedHashMap

/**
 * Represents an opened audio source, its native TagLib parser, and an
 * optional private working copy created for Context-based openings.
 *
 * Every operation is serialized with close(). Native code additionally
 * protects the opaque handle against calls that race with handle removal.
 * Metadata access and mutation are synchronous and must not run on the Android
 * main thread. Mutations affect only a Context-backed private working copy.
 */
class TagSession internal constructor(
    private val parcelFileDescriptor: ParcelFileDescriptor,
    options: OpenOptions,
    internal val workingCopy: WorkingCopy?
) : Closeable, AudioTag {

    private val lock = Any()
    private val resourceLimits = options.resourceLimits
    private var closed = false
    private val nativeHandle: Long

    init {
        try {
            nativeHandle = NativeSessionAdapter.open(
                sourceFileDescriptor = parcelFileDescriptor.fd,
                workingCopyFileDescriptor = workingCopy?.parcelFileDescriptor?.fd ?: -1,
                options = options
            )
            check(nativeHandle != 0L) {
                "The native backend returned an invalid session handle."
            }
        } catch (failure: Throwable) {
            try {
                parcelFileDescriptor.close()
            } catch (cleanupFailure: Throwable) {
                failure.addSuppressed(cleanupFailure)
            }
            try {
                workingCopy?.close()
            } catch (cleanupFailure: Throwable) {
                failure.addSuppressed(cleanupFailure)
            }
            throw failure
        }
    }

    /**
     * Indicates whether this session has been closed.
     */
    val isClosed: Boolean
        get() = synchronized(lock) { closed }

    /**
     * Returns a detached snapshot of common technical audio properties.
     */
    @get:Throws(TagLibException::class)
    val audioProperties: AudioProperties
        get() = withNativeSession(NativeSessionAdapter::audioProperties)

    /**
     * Returns the detected format and the capabilities currently implemented
     * for this session. Context-backed sessions parse their private working
     * copy while retaining the original source descriptor for change checks.
     * Sessions opened without Context remain read-only and parse the original.
     */
    @get:Throws(TagLibException::class)
    val formatInfo: AudioFormatInfo
        get() = withNativeSession(NativeSessionAdapter::formatInfo)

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
     * Replaces the common textual metadata represented by [properties].
     * Changes remain in the private working copy and are not saved or published.
     */
    @Throws(TagLibException::class)
    override fun setProperties(properties: Map<String, List<String>>): TagWriteResult {
        return withNativeSession { handle ->
            NativeSessionAdapter.setProperties(handle, properties, resourceLimits)
        }
    }

    /**
     * Returns metadata for all embedded pictures without exposing their bytes.
     *
     * The native backend validates the configured per-image, count, and
     * aggregate artwork budgets before returning this snapshot. No image is
     * decoded by TagLib-Android.
     */
    @Throws(TagLibException::class)
    fun artwork(): List<ArtworkInfo> {
        return withNativeSession(NativeSessionAdapter::artworkInfo)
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
    fun getArtwork(index: Int): EmbeddedPicture {
        require(index >= 0) { "Artwork index must not be negative." }
        return withNativeSession { handle ->
            NativeSessionAdapter.artwork(handle, index)
        }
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

    internal fun ioMetricsSnapshot(): IoMetricsSnapshot {
        return withNativeSession(NativeSessionAdapter::ioMetrics)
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
        withNativeSession { handle ->
            val updated = LinkedHashMap(
                NativeSessionAdapter.tagSnapshot(handle).properties
            )
            if (value == null) {
                updated.remove(key)
            } else {
                updated[key] = listOf(value)
            }

            val result = NativeSessionAdapter.setProperties(
                handle,
                updated,
                resourceLimits
            )
            if (!result.isComplete) {
                throw TagLibException(
                    "The active audio format did not apply the $key convenience property."
                )
            }
        }
    }

    /**
     * Closes the native parser and its duplicated descriptors, then closes
     * the Android source descriptor and removes the private working copy.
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

            var failure: Throwable? = null

            try {
                NativeSessionAdapter.close(nativeHandle)
            } catch (cause: Throwable) {
                failure = cause
            }

            try {
                parcelFileDescriptor.close()
            } catch (cause: Throwable) {
                val cleanupFailure = TagLibCleanupException(
                    "Failed to close the Android source descriptor.",
                    cause
                )
                if (failure == null) {
                    failure = cleanupFailure
                } else {
                    failure.addSuppressed(cleanupFailure)
                }
            }

            try {
                workingCopy?.close()
            } catch (cause: Throwable) {
                val cleanupFailure = TagLibCleanupException(
                    "Failed to remove or release the private working copy.",
                    cause
                )
                if (failure == null) {
                    failure = cleanupFailure
                } else {
                    failure.addSuppressed(cleanupFailure)
                }
            }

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
