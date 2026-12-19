package io.github.jub0h.taglib.android.internal

import android.content.Context
import android.net.Uri
import android.os.ParcelFileDescriptor
import io.github.jub0h.taglib.android.TagLibPermissionException
import io.github.jub0h.taglib.android.TagLibSourceException
import java.io.File
import java.io.IOException

/**
 * Resolves supported Android audio sources into owned parcel descriptors.
 *
 * This class does not retain contexts or source objects after opening.
 */
internal object FileSourceResolver {

    /**
     * Opens a local filesystem file in read-only mode.
     */
    fun open(file: File): ParcelFileDescriptor {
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
     * Resolves a supported Android URI into a parcel descriptor.
     */
    fun open(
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
        val descriptor = try {
            context.contentResolver.openFileDescriptor(uri, "r")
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