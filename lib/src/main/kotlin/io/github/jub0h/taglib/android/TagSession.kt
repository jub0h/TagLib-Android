package io.github.jub0h.taglib.android

import android.os.ParcelFileDescriptor
import io.github.jub0h.taglib.android.internal.IoMetricsSnapshot
import io.github.jub0h.taglib.android.internal.NativeSessionAdapter
import io.github.jub0h.taglib.android.internal.WorkingCopy
import java.io.Closeable
import java.io.IOException

/**
 * Represents an opened audio source, its native TagLib parser, and an
 * optional private working copy created for Context-based openings.
 *
 * Every operation is serialized with close(). Native code additionally
 * protects the opaque handle against calls that race with handle removal.
 * Metadata access is synchronous and must not run on the Android main thread.
 */
class TagSession internal constructor(
    private val parcelFileDescriptor: ParcelFileDescriptor,
    options: OpenOptions,
    internal val workingCopy: WorkingCopy?
) : Closeable {

    private val lock = Any()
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
    fun properties(): Map<String, List<String>> {
        return withNativeSession { handle ->
            NativeSessionAdapter.tagSnapshot(handle).properties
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
    val unsupportedData: List<String>
        get() = withNativeSession { handle ->
            NativeSessionAdapter.tagSnapshot(handle).unsupportedData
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
