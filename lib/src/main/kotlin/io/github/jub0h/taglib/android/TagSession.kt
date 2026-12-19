package io.github.jub0h.taglib.android

import android.os.ParcelFileDescriptor
import java.io.Closeable
import java.io.IOException

/**
 * Represents an opened source and owns its Android file descriptor.
 *
 * A session serializes internal descriptor access with its close operation.
 * Closing a session is idempotent.
 *
 * The initial implementation manages the source lifecycle only.
 * Audio metadata operations will be added with the native backend.
 */
class TagSession internal constructor(
    private val parcelFileDescriptor: ParcelFileDescriptor
) : Closeable {

    private val lock = Any()

    private var closed = false

    /**
     * Indicates whether this session has been closed.
     */
    val isClosed: Boolean
        get() = synchronized(lock) {
            closed
        }

    /**
     * Provides temporary internal access to the owned descriptor.
     *
     * The callback executes while the session lock is held, preventing
     * close() from releasing the descriptor during the operation.
     *
     * Native code must duplicate the descriptor before retaining it.
     * The callback must not close the descriptor or re-enter this session's
     * lifecycle operations.
     *
     * @param block Operation that uses the descriptor synchronously.
     * @throws IllegalStateException If the session is already closed.
     */
    internal fun <T> withFileDescriptor(
        block: (Int) -> T
    ): T {
        return synchronized(lock) {
            check(!closed) {
                "The TagLib session is already closed."
            }

            block(parcelFileDescriptor.fd)
        }
    }

    /**
     * Closes the owned descriptor.
     *
     * Repeated calls have no effect. The descriptor is never closed while
     * an internal descriptor operation is holding the session lock.
     *
     * @throws TagLibCleanupException If the descriptor cannot be closed.
     */
    @Throws(IOException::class)
    override fun close() {
        synchronized(lock) {
            if (closed) {
                return
            }

            closed = true

            try {
                parcelFileDescriptor.close()
            } catch (cause: IOException) {
                throw TagLibCleanupException(
                    message = "Failed to close the source descriptor.",
                    cause = cause
                )
            }
        }
    }
}