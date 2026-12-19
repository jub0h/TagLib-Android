package io.github.jub0h.taglib.android

import android.os.ParcelFileDescriptor
import io.github.jub0h.taglib.android.internal.IoMetricsSnapshot
import io.github.jub0h.taglib.android.internal.NativeSessionAdapter
import java.io.Closeable
import java.io.IOException

/**
 * Represents an opened audio source and its native TagLib parser.
 *
 * Every operation is serialized with close(). Native code additionally
 * protects the opaque handle against calls that race with handle removal.
 * Metadata access is synchronous and must not run on the Android main thread.
 */
class TagSession internal constructor(
    private val parcelFileDescriptor: ParcelFileDescriptor,
    options: OpenOptions
) : Closeable {

    private val lock = Any()
    private var closed = false
    private val nativeHandle: Long

    init {
        try {
            nativeHandle = NativeSessionAdapter.open(
                parcelFileDescriptor.fd,
                options
            )
            check(nativeHandle != 0L) {
                "The native backend returned an invalid session handle."
            }
        } catch (failure: Throwable) {
            try {
                parcelFileDescriptor.close()
            } catch (cleanupFailure: IOException) {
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
     * for this read-only session.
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
     * Closes the parser, native stream, duplicated descriptor, and Android
     * descriptor. Repeated calls have no effect.
     *
     * @throws IOException If native or Android resource cleanup fails.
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
            } catch (cause: IOException) {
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
