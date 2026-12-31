package io.github.jub0h.taglib.android.internal.publication

import android.os.ParcelFileDescriptor
import android.system.ErrnoException
import android.system.Os
import android.system.OsConstants
import java.io.Closeable
import java.io.File
import java.io.IOException

/** Immutable POSIX identity/version snapshot captured before a working-copy copy begins. */
internal data class SourceFileVersion(
    val device: Long,
    val inode: Long,
    val size: Long,
    val modificationSeconds: Long,
    val modificationNanoseconds: Long,
    val changeSeconds: Long,
    val changeNanoseconds: Long
) {
    internal fun toNativeArray(): LongArray = longArrayOf(
        device,
        inode,
        size,
        modificationSeconds,
        modificationNanoseconds,
        changeSeconds,
        changeNanoseconds
    )

    companion object {
        private const val FIELD_COUNT = 7

        internal fun fromNativeArray(values: LongArray?): SourceFileVersion {
            val snapshot = values
                ?: error("The native source-version snapshot is unavailable.")
            check(snapshot.size == FIELD_COUNT) {
                "The native source-version snapshot is invalid."
            }
            return SourceFileVersion(
                device = snapshot[0],
                inode = snapshot[1],
                size = snapshot[2],
                modificationSeconds = snapshot[3],
                modificationNanoseconds = snapshot[4],
                changeSeconds = snapshot[5],
                changeNanoseconds = snapshot[6]
            )
        }
    }
}

/**
 * Owns one private working-copy file and its exclusive advisory lock.
 *
 * The descriptor remains open for the complete TagSession lifetime. Closing
 * the working copy removes its directory entry while the lock is still held,
 * then releases the descriptor.
 */
internal class WorkingCopy internal constructor(
    internal val file: File,
    internal val parcelFileDescriptor: ParcelFileDescriptor,
    internal val sourceVersion: SourceFileVersion,
    private val device: Long,
    private val inode: Long
) : Closeable {

    private val lock = Any()
    private var closed = false

    @Throws(IOException::class)
    override fun close() {
        synchronized(lock) {
            if (closed) {
                return
            }
            closed = true

            var failure: Throwable? = null

            try {
                unlinkOwnedFile()
            } catch (cause: Throwable) {
                failure = cause
            }

            try {
                parcelFileDescriptor.close()
            } catch (cause: Throwable) {
                if (failure == null) {
                    failure = cause
                } else {
                    failure.addSuppressed(cause)
                }
            }

            if (failure != null) {
                when (failure) {
                    is IOException -> throw failure
                    is Error -> throw failure
                    else -> throw IOException(
                        "Unable to release the private working copy.",
                        failure
                    )
                }
            }
        }
    }

    private fun unlinkOwnedFile() {
        val current = try {
            Os.lstat(file.absolutePath)
        } catch (cause: ErrnoException) {
            if (cause.errno == OsConstants.ENOENT) {
                return
            }
            throw IOException("Unable to inspect the working-copy path.", cause)
        }

        if (current.st_dev != device || current.st_ino != inode) {
            throw IOException(
                "The working-copy path no longer identifies the owned file; it was not removed."
            )
        }

        try {
            Os.remove(file.absolutePath)
        } catch (cause: ErrnoException) {
            if (cause.errno != OsConstants.ENOENT) {
                throw IOException("Unable to remove the working-copy file.", cause)
            }
        }
    }
}
