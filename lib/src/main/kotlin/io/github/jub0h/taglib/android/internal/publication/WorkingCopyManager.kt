package io.github.jub0h.taglib.android.internal.publication

import android.os.ParcelFileDescriptor
import android.system.ErrnoException
import android.system.Os
import android.system.OsConstants
import android.system.StructStat
import android.system.StructStatVfs
import io.github.jub0h.taglib.android.TagLibPermissionException
import io.github.jub0h.taglib.android.TagLibResourceLimitException
import io.github.jub0h.taglib.android.TagLibSourceChangedException
import io.github.jub0h.taglib.android.TagLibSourceException
import io.github.jub0h.taglib.android.internal.NativeSessionAdapter
import java.io.File
import java.io.IOException
import java.security.MessageDigest
import java.util.UUID

/** Creates and validates session-owned private working copies. */
internal object WorkingCopyManager {

    private data class CreatedWorkingCopy(
        val file: File,
        val descriptor: ParcelFileDescriptor,
        val status: StructStat
    )

    private const val DIRECTORY_MODE = 448 // 0700
    private const val FILE_MODE = 384 // 0600
    // Linux O_CLOEXEC (02000000), kept local because the public Android
    // OsConstants field is unavailable on the library's API 24 minimum.
    private const val O_CLOEXEC = 0x80000
    private const val COPY_BUFFER_BYTES = 64 * 1024

    /**
     * Creates a private, exclusively named copy of [source] and keeps an
     * exclusive advisory lock on its descriptor until the returned object is
     * closed.
     */
    fun create(
        source: ParcelFileDescriptor,
        workingDirectory: File,
        maxFileSizeBytes: Long?
    ): WorkingCopy {
        var descriptor: ParcelFileDescriptor? = null
        var path: File? = null
        var createdWorkingCopy: CreatedWorkingCopy? = null

        try {
            ensurePrivateDirectory(workingDirectory)
            val sourceVersion = NativeSessionAdapter.captureSourceFileVersion(source.fd)
            val sourceStat = Os.fstat(source.fileDescriptor)
            validateSource(sourceStat, sourceVersion, maxFileSizeBytes)

            val destinationStat = withDirectoryLock(workingDirectory) {
                recoverOrphans(workingDirectory)
                ensureAvailableSpace(workingDirectory, sourceStat.st_size)
                val created = createExclusiveFile(workingDirectory)
                createdWorkingCopy = created
                path = created.file
                descriptor = created.descriptor

                try {
                    NativeSessionAdapter.lockFile(
                        created.descriptor.fd,
                        nonBlocking = true
                    )
                } catch (cause: ErrnoException) {
                    throw IOException("Unable to acquire the working-copy lock.", cause)
                }
                created.status
            }

            val ownedPath = path
                ?: throw IOException("The working-copy path was not registered.")
            val ownedDescriptor = descriptor
                ?: throw IOException("The working-copy descriptor was not registered.")

            copyAndVerify(
                source.fd,
                source.fileDescriptor,
                ownedDescriptor.fileDescriptor,
                sourceVersion
            )

            return WorkingCopy(
                file = ownedPath,
                parcelFileDescriptor = ownedDescriptor,
                sourceVersion = sourceVersion,
                device = destinationStat.st_dev,
                inode = destinationStat.st_ino
            )
        } catch (failure: Throwable) {
            cleanupFailedCreation(
                path,
                descriptor,
                createdWorkingCopy?.status,
                failure
            )
            throw translateFailure(failure)
        }
    }


    /**
     * Serializes filename creation with future orphan-recovery scans. The
     * per-copy lock is acquired before this short-lived directory lock ends.
     */
    private fun <T> withDirectoryLock(directory: File, action: () -> T): T {
        val lockFile = File(directory, ".working-copy.lock")
        val rawDescriptor = Os.open(
            lockFile.absolutePath,
            OsConstants.O_RDWR or
                    OsConstants.O_CREAT or
                    O_CLOEXEC or
                    OsConstants.O_NOFOLLOW,
            FILE_MODE
        )
        val descriptor = try {
            ParcelFileDescriptor.dup(rawDescriptor)
        } catch (failure: Throwable) {
            try {
                Os.close(rawDescriptor)
            } catch (cleanupFailure: Throwable) {
                failure.addSuppressed(cleanupFailure)
            }
            throw failure
        }
        try {
            Os.close(rawDescriptor)
        } catch (failure: Throwable) {
            try {
                descriptor.close()
            } catch (cleanupFailure: Throwable) {
                failure.addSuppressed(cleanupFailure)
            }
            throw failure
        }
        var primaryFailure: Throwable? = null
        var locked = false
        try {
            Os.fchmod(descriptor.fileDescriptor, FILE_MODE)
            val status = Os.fstat(descriptor.fileDescriptor)
            if (!OsConstants.S_ISREG(status.st_mode) || status.st_nlink != 1L) {
                throw IOException("The working-copy coordination lock is not a private regular file.")
            }
            NativeSessionAdapter.lockFile(descriptor.fd, nonBlocking = false)
            locked = true
            return action()
        } catch (cause: Throwable) {
            primaryFailure = cause
            throw cause
        } finally {
            var cleanupFailure: Throwable? = null
            if (locked) {
                try {
                    NativeSessionAdapter.unlockFile(descriptor.fd)
                } catch (cause: Throwable) {
                    cleanupFailure = cause
                }
            }
            try {
                descriptor.close()
            } catch (cause: Throwable) {
                if (cleanupFailure == null) {
                    cleanupFailure = cause
                } else {
                    cleanupFailure.addSuppressed(cause)
                }
            }

            if (cleanupFailure != null) {
                if (primaryFailure != null) {
                    primaryFailure.addSuppressed(cleanupFailure)
                } else {
                    throw cleanupFailure
                }
            }
        }
    }

    private fun ensurePrivateDirectory(directory: File) {
        val applicationRoot = directory.parentFile?.parentFile
            ?: throw IOException("The private working-directory path is invalid.")
        val appStorage = directory.parentFile
            ?: throw IOException("The private working-directory path is invalid.")

        verifyDirectory(applicationRoot)
        ensureDirectory(appStorage)
        ensureDirectory(directory)

        // Reapply private permissions through descriptors opened without
        // following symbolic links.
        setPrivateDirectoryMode(appStorage)
        setPrivateDirectoryMode(directory)
    }

    private fun setPrivateDirectoryMode(directory: File) {
        val descriptor = Os.open(
            directory.absolutePath,
            OsConstants.O_RDONLY or
                    O_CLOEXEC or
                    OsConstants.O_NOFOLLOW,
            0
        )
        try {
            val status = Os.fstat(descriptor)
            if (!OsConstants.S_ISDIR(status.st_mode)) {
                throw IOException("A private working-directory component is not a directory.")
            }
            Os.fchmod(descriptor, DIRECTORY_MODE)
        } finally {
            Os.close(descriptor)
        }
    }

    private fun ensureDirectory(directory: File) {
        try {
            Os.mkdir(directory.absolutePath, DIRECTORY_MODE)
        } catch (cause: ErrnoException) {
            if (cause.errno != OsConstants.EEXIST) {
                throw cause
            }
        }
        verifyDirectory(directory)
    }

    private fun verifyDirectory(directory: File) {
        val status = Os.lstat(directory.absolutePath)
        if (!OsConstants.S_ISDIR(status.st_mode)) {
            throw IOException(
                "A private working-directory component is not a real directory."
            )
        }
    }

    private fun validateSource(
        status: StructStat,
        sourceVersion: SourceFileVersion,
        maxFileSizeBytes: Long?
    ) {
        if (!OsConstants.S_ISREG(status.st_mode)) {
            throw TagLibSourceException(
                "The source must be a seekable regular file before a working copy can be created."
            )
        }
        if (status.st_size < 0L || sourceVersion.size < 0L) {
            throw TagLibSourceException("The source reports an invalid file size.")
        }
        if (status.st_dev != sourceVersion.device ||
            status.st_ino != sourceVersion.inode ||
            status.st_size != sourceVersion.size ||
            status.st_mtime != sourceVersion.modificationSeconds ||
            status.st_ctime != sourceVersion.changeSeconds
        ) {
            throw TagLibSourceChangedException(
                "The source changed while its initial version was being captured."
            )
        }
        if (maxFileSizeBytes != null && sourceVersion.size > maxFileSizeBytes) {
            throw TagLibResourceLimitException(
                resource = "maxFileSizeBytes",
                message = "The source exceeds maxFileSizeBytes.",
                actualValue = sourceVersion.size,
                maximumValue = maxFileSizeBytes
            )
        }
    }

    private fun ensureAvailableSpace(directory: File, requiredBytes: Long) {
        val status: StructStatVfs = Os.statvfs(directory.absolutePath)
        val blockSize = if (status.f_frsize > 0L) status.f_frsize else status.f_bsize
        val availableBlocks = status.f_bavail.coerceAtLeast(0L)
        val availableBytes = when {
            blockSize <= 0L -> 0L
            availableBlocks > Long.MAX_VALUE / blockSize -> Long.MAX_VALUE
            else -> availableBlocks * blockSize
        }

        if (requiredBytes > availableBytes) {
            throw TagLibResourceLimitException(
                resource = "workingCopyAvailableBytes",
                message = "Insufficient private storage is available for the working copy.",
                actualValue = requiredBytes,
                maximumValue = availableBytes
            )
        }
    }

    /**
     * Removes only reserved working-copy files whose session lock can be
     * acquired. The caller holds the directory coordination lock, so a new
     * copy cannot be observed between creation and acquisition of its lock.
     */
    private fun recoverOrphans(directory: File) {
        val candidates = directory.listFiles() ?: return
        candidates.forEach { candidate ->
            if (!candidate.name.startsWith("working-") ||
                !candidate.name.endsWith(".tmp")
            ) {
                return@forEach
            }
            val identifier = candidate.name
                .removePrefix("working-")
                .removeSuffix(".tmp")
            val isReservedName = runCatching {
                UUID.fromString(identifier).toString() == identifier
            }.getOrDefault(false)
            if (!isReservedName) {
                return@forEach
            }

            var rawDescriptor: java.io.FileDescriptor? = null
            var descriptor: ParcelFileDescriptor? = null
            var locked = false
            try {
                val openedDescriptor = Os.open(
                    candidate.absolutePath,
                    OsConstants.O_RDWR or O_CLOEXEC or OsConstants.O_NOFOLLOW,
                    0
                )
                rawDescriptor = openedDescriptor
                val ownedDescriptor = ParcelFileDescriptor.dup(openedDescriptor)
                descriptor = ownedDescriptor
                Os.close(openedDescriptor)
                rawDescriptor = null

                val descriptorStatus = Os.fstat(ownedDescriptor.fileDescriptor)
                if (!OsConstants.S_ISREG(descriptorStatus.st_mode) ||
                    descriptorStatus.st_nlink != 1L
                ) {
                    return@forEach
                }

                try {
                    NativeSessionAdapter.lockFile(ownedDescriptor.fd, nonBlocking = true)
                    locked = true
                } catch (_: ErrnoException) {
                    // Any lock failure is treated conservatively as a non-removable candidate.
                    return@forEach
                }

                val pathStatus = Os.lstat(candidate.absolutePath)
                if (OsConstants.S_ISREG(pathStatus.st_mode) &&
                    pathStatus.st_nlink == 1L &&
                    pathStatus.st_dev == descriptorStatus.st_dev &&
                    pathStatus.st_ino == descriptorStatus.st_ino
                ) {
                    Os.remove(candidate.absolutePath)
                }
            } catch (_: ErrnoException) {
                // If identity or lock state cannot be verified, leave the file untouched.
            } catch (_: IOException) {
                // A descriptor that cannot be safely inspected is not a deletion candidate.
            } finally {
                if (locked) {
                    try {
                        descriptor?.let { owned -> NativeSessionAdapter.unlockFile(owned.fd) }
                    } catch (_: ErrnoException) {
                        // Closing the descriptor also releases its flock.
                    }
                }
                try {
                    descriptor?.close()
                } catch (_: IOException) {
                    // Recovery is best-effort; the next initialization can retry.
                }
                try {
                    rawDescriptor?.let { raw -> Os.close(raw) }
                } catch (_: ErrnoException) {
                    // The descriptor is already unusable.
                }
            }
        }
    }

    private fun createExclusiveFile(directory: File): CreatedWorkingCopy {
        repeat(8) {
            val file = File(directory, "working-${UUID.randomUUID()}.tmp")
            val rawDescriptor = try {
                Os.open(
                    file.absolutePath,
                    OsConstants.O_RDWR or
                            OsConstants.O_CREAT or
                            OsConstants.O_EXCL or
                            O_CLOEXEC or
                            OsConstants.O_NOFOLLOW,
                    FILE_MODE
                )
            } catch (cause: ErrnoException) {
                if (cause.errno == OsConstants.EEXIST) {
                    return@repeat
                }
                throw cause
            }

            var parcelDescriptor: ParcelFileDescriptor? = null
            try {
                Os.fchmod(rawDescriptor, FILE_MODE)
                val status = Os.fstat(rawDescriptor)
                if (!OsConstants.S_ISREG(status.st_mode)) {
                    throw IOException("The created working copy is not a regular file.")
                }
                val duplicatedDescriptor = ParcelFileDescriptor.dup(rawDescriptor)
                parcelDescriptor = duplicatedDescriptor
                Os.close(rawDescriptor)
                return CreatedWorkingCopy(
                    file = file,
                    descriptor = duplicatedDescriptor,
                    status = status
                )
            } catch (failure: Throwable) {
                try {
                    if (parcelDescriptor != null) {
                        parcelDescriptor.close()
                    } else {
                        Os.close(rawDescriptor)
                    }
                } catch (cleanupFailure: Throwable) {
                    failure.addSuppressed(cleanupFailure)
                }
                try {
                    Os.remove(file.absolutePath)
                } catch (cleanupFailure: Throwable) {
                    failure.addSuppressed(cleanupFailure)
                }
                throw failure
            }
        }
        throw IOException("Unable to allocate a unique working-copy filename.")
    }

    private fun copyAndVerify(
        sourceDescriptor: Int,
        source: java.io.FileDescriptor,
        destination: java.io.FileDescriptor,
        initialSourceVersion: SourceFileVersion
    ) {
        val buffer = ByteArray(COPY_BUFFER_BYTES)
        val copiedDigest = MessageDigest.getInstance("SHA-256")
        var offset = 0L

        while (offset < initialSourceVersion.size) {
            val requested = minOf(
                buffer.size.toLong(),
                initialSourceVersion.size - offset
            ).toInt()
            val count = preadRetry(source, buffer, requested, offset)
            if (count <= 0) {
                throw TagLibSourceChangedException(
                    "The source ended before its initial size was copied."
                )
            }

            copiedDigest.update(buffer, 0, count)
            writeFully(destination, buffer, count)
            offset += count.toLong()
        }

        try {
            Os.fsync(destination)
        } catch (cause: ErrnoException) {
            throw IOException("Unable to synchronize the working-copy contents.", cause)
        }

        val verificationDigest = digestSource(source, initialSourceVersion.size, buffer)
        val finalSourceVersion = NativeSessionAdapter.captureSourceFileVersion(sourceDescriptor)
        if (finalSourceVersion != initialSourceVersion ||
            !MessageDigest.isEqual(copiedDigest.digest(), verificationDigest)
        ) {
            throw TagLibSourceChangedException(
                "The source changed while its working copy was being created."
            )
        }

        val destinationStat = Os.fstat(destination)
        if (destinationStat.st_size != initialSourceVersion.size) {
            throw IOException("The working-copy size does not match the source size.")
        }
    }

    private fun digestSource(
        source: java.io.FileDescriptor,
        expectedSize: Long,
        buffer: ByteArray
    ): ByteArray {
        val digest = MessageDigest.getInstance("SHA-256")
        var offset = 0L
        while (offset < expectedSize) {
            val requested = minOf(buffer.size.toLong(), expectedSize - offset).toInt()
            val count = preadRetry(source, buffer, requested, offset)
            if (count <= 0) {
                throw TagLibSourceChangedException(
                    "The source changed while its working copy was being verified."
                )
            }
            digest.update(buffer, 0, count)
            offset += count.toLong()
        }
        return digest.digest()
    }

    private fun preadRetry(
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

    private fun writeFully(
        descriptor: java.io.FileDescriptor,
        buffer: ByteArray,
        length: Int
    ) {
        var written = 0
        while (written < length) {
            val count = try {
                Os.write(descriptor, buffer, written, length - written)
            } catch (cause: ErrnoException) {
                if (cause.errno == OsConstants.EINTR) {
                    continue
                }
                throw cause
            }
            if (count <= 0) {
                throw IOException("The working-copy write made no progress.")
            }
            written += count
        }
    }

    private fun cleanupFailedCreation(
        path: File?,
        descriptor: ParcelFileDescriptor?,
        ownedStatus: StructStat?,
        failure: Throwable
    ) {
        if (path != null && ownedStatus != null) {
            try {
                val status = Os.lstat(path.absolutePath)
                if (status.st_dev == ownedStatus.st_dev &&
                    status.st_ino == ownedStatus.st_ino
                ) {
                    Os.remove(path.absolutePath)
                }
            } catch (cleanupFailure: Throwable) {
                if (cleanupFailure !is ErrnoException ||
                    cleanupFailure.errno != OsConstants.ENOENT
                ) {
                    failure.addSuppressed(cleanupFailure)
                }
            }
        }
        try {
            descriptor?.close()
        } catch (cleanupFailure: Throwable) {
            failure.addSuppressed(cleanupFailure)
        }
    }

    private fun translateFailure(failure: Throwable): Throwable {
        if (failure is TagLibResourceLimitException ||
            failure is TagLibSourceChangedException ||
            failure is TagLibSourceException ||
            failure is TagLibPermissionException ||
            failure is Error
        ) {
            return failure
        }

        val errno = (failure as? ErrnoException)?.errno
            ?: ((failure as? IOException)?.cause as? ErrnoException)?.errno
        if (errno == OsConstants.ENOSPC) {
            return TagLibResourceLimitException(
                resource = "workingCopyAvailableBytes",
                message = "Private storage was exhausted while creating the working copy.",
                cause = failure
            )
        }
        return if (errno == OsConstants.EACCES || errno == OsConstants.EPERM ||
            failure is SecurityException
        ) {
            TagLibPermissionException(
                "Permission was denied while creating or copying the private working copy.",
                failure
            )
        } else {
            TagLibSourceException(
                "Unable to create a private working copy of the source.",
                failure
            )
        }
    }
}
