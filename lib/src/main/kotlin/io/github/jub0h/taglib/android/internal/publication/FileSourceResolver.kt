package io.github.jub0h.taglib.android.internal.publication

import android.content.Context
import android.net.Uri
import android.os.ParcelFileDescriptor
import android.system.ErrnoException
import android.system.Os
import android.system.OsConstants
import io.github.jub0h.taglib.android.TagLibPermissionException
import io.github.jub0h.taglib.android.TagLibSourceException
import java.io.File
import java.io.IOException

/**
 * Resolves supported Android audio sources into owned parcel descriptors and
 * application-private storage locations.
 *
 * This class does not retain contexts or source objects after opening.
 */
internal object FileSourceResolver {

    // Linux O_CLOEXEC (02000000), kept local for the library's API 24 minimum.
    private const val O_CLOEXEC = 0x80000

    /**
     * Resolves the private working directory without creating it.
     *
     * Only the resulting filesystem location may be retained by a session;
     * neither the supplied context nor its application context is retained.
     */
    public fun workingDirectory(context: Context): File {
        val applicationContext = context.applicationContext ?: context
        return File(
            File(applicationContext.noBackupFilesDir, "taglib-android"),
            "work"
        )
    }

    /**
     * Duplicates a caller-owned descriptor for an independently owned session.
     *
     * The caller retains ownership of [source] and may close it after this method
     * returns. The returned descriptor is owned by the TagSession. Seekability
     * and regular-file requirements are checked again by the native stream layer.
     */
    public fun duplicate(source: ParcelFileDescriptor): ParcelFileDescriptor {
        if (!source.fileDescriptor.valid()) {
            throw TagLibSourceException(
                "The source parcel descriptor is no longer valid."
            )
        }

        return try {
            ParcelFileDescriptor.dup(source.fileDescriptor)
        } catch (cause: SecurityException) {
            throw TagLibPermissionException(
                message = "Permission denied while duplicating the source descriptor.",
                cause = cause
            )
        } catch (cause: IOException) {
            throw TagLibSourceException(
                message = "Unable to duplicate the source descriptor.",
                cause = cause
            )
        }
    }

    /**
     * Opens a local filesystem file in read-only mode.
     */
    public fun open(file: File): ParcelFileDescriptor {
        return try {
            ParcelFileDescriptor.open(
                file,
                ParcelFileDescriptor.MODE_READ_ONLY
            )
        } catch (cause: SecurityException) {
            throw TagLibPermissionException(
                message = "Permission denied while opening the source file.",
                cause = cause
            )
        } catch (cause: IOException) {
            throw TagLibSourceException(
                message = "Unable to open the source file.",
                cause = cause
            )
        }
    }


    /**
     * Captures a local destination without following a final symbolic link.
     * Multiple hard links are rejected because replacing one directory entry
     * would otherwise silently detach it from the other names.
     */
    public fun openPublicationTarget(
        file: File,
        source: ParcelFileDescriptor
    ): LocalPublicationTarget {
        val absoluteFile = file.absoluteFile
        val parent = absoluteFile.parentFile
            ?: throw TagLibSourceException("The local source has no parent directory.")
        val name = absoluteFile.name
        require(name.isNotEmpty() && name != "." && name != "..") {
            "The local destination name is invalid."
        }

        var rawDirectoryDescriptor: java.io.FileDescriptor? = null
        try {
            val pathStatus = Os.lstat(absoluteFile.absolutePath)
            val sourceStatus = Os.fstat(source.fileDescriptor)
            if (OsConstants.S_ISLNK(pathStatus.st_mode) ||
                !OsConstants.S_ISREG(pathStatus.st_mode) ||
                !OsConstants.S_ISREG(sourceStatus.st_mode) ||
                pathStatus.st_dev != sourceStatus.st_dev ||
                pathStatus.st_ino != sourceStatus.st_ino ||
                sourceStatus.st_nlink != 1L
            ) {
                throw TagLibSourceException(
                    "Safe local publication requires the source path to identify a regular file with exactly one hard link."
                )
            }

            rawDirectoryDescriptor = Os.open(
                parent.absolutePath,
                OsConstants.O_RDONLY or OsConstants.O_NONBLOCK or O_CLOEXEC,
                0
            )
            val directoryStatus = Os.fstat(rawDirectoryDescriptor)
            if (!OsConstants.S_ISDIR(directoryStatus.st_mode)) {
                throw TagLibSourceException(
                    "The local publication parent is not a directory."
                )
            }
            val ownedDirectoryDescriptor = ParcelFileDescriptor.dup(rawDirectoryDescriptor)
            return LocalPublicationTarget(ownedDirectoryDescriptor, name)
        } catch (cause: ErrnoException) {
            throw TagLibSourceException(
                "Unable to establish a safe local publication destination.", cause
            )
        } catch (cause: TagLibSourceException) {
            throw cause
        } catch (cause: SecurityException) {
            throw TagLibPermissionException(
                "Permission denied while preparing the local publication destination.", cause
            )
        } catch (cause: IOException) {
            throw TagLibSourceException(
                "Unable to retain the local publication directory.", cause
            )
        } finally {
            rawDirectoryDescriptor?.let { descriptor ->
                try {
                    Os.close(descriptor)
                } catch (_: ErrnoException) {
                    // The duplicated descriptor is independently owned.
                }
            }
        }
    }

    /**
     * Resolves a supported Android URI into a parcel descriptor.
     */
    public fun open(
        context: Context,
        uri: Uri
    ): ParcelFileDescriptor {
        val scheme = uri.scheme

        return when {
            scheme != null && scheme.equals("file", ignoreCase = true) -> {
                openFileUri(uri)
            }

            scheme != null && scheme.equals("content", ignoreCase = true) -> {
                openContentUri(context, uri)
            }

            else -> {
                throw IllegalArgumentException(
                    "Unsupported source URI scheme: ${scheme ?: "<none>"}."
                )
            }
        }
    }

    private fun openFileUri(uri: Uri): ParcelFileDescriptor {
        val path = uri.path

        require(!path.isNullOrEmpty()) {
            "The file URI must contain a valid filesystem path."
        }

        return open(File(path))
    }

    private fun openContentUri(
        context: Context,
        uri: Uri
    ): ParcelFileDescriptor {
        val applicationContext = context.applicationContext ?: context
        val descriptor = try {
            applicationContext.contentResolver.openFileDescriptor(uri, "r")
        } catch (cause: SecurityException) {
            throw TagLibPermissionException(
                message = "Permission denied while opening the content URI.",
                cause = cause
            )
        } catch (cause: IOException) {
            throw TagLibSourceException(
                message = "Unable to open the content URI.",
                cause = cause
            )
        }

        return descriptor ?: throw TagLibSourceException(
            "The content provider did not return a file descriptor."
        )
    }
}
