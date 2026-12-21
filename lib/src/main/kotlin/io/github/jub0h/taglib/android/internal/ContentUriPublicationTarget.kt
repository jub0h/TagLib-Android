package io.github.jub0h.taglib.android.internal

import android.annotation.TargetApi
import android.content.ContentResolver
import android.net.Uri
import android.os.Build
import android.os.ParcelFileDescriptor
import io.github.jub0h.taglib.android.TagLibPermissionException
import io.github.jub0h.taglib.android.TagLibPublishException
import io.github.jub0h.taglib.android.TagLibWritePermissionException
import java.io.Closeable
import java.io.IOException

/** Opens a content destination only for the duration of one publication. */
internal class ContentUriPublicationTarget(
    contentResolver: ContentResolver,
    uri: Uri
) : Closeable {
    private var retainedResolver: ContentResolver? = contentResolver
    private var retainedUri: Uri? = uri

    fun openWritableDescriptor(): ParcelFileDescriptor {
        val resolver = retainedResolver
            ?: throw IllegalStateException("The content publication target is closed.")
        val destinationUri = retainedUri
            ?: throw IllegalStateException("The content publication target is closed.")
        return try {
            val descriptor = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
                Api29.open(resolver, destinationUri)
            } else {
                resolver.openFileDescriptor(destinationUri, "rw")
            }
            descriptor ?: throw TagLibPublishException(
                "The content provider did not return a writable descriptor.",
                destinationMayBeModified = false
            )
        } catch (cause: TagLibWritePermissionException) {
            throw cause
        } catch (cause: SecurityException) {
            throw TagLibPermissionException(
                "Permission denied while opening the content destination.", cause
            )
        } catch (cause: IOException) {
            throw TagLibPublishException(
                "Unable to open the content destination for writing.",
                destinationMayBeModified = false,
                cause = cause
            )
        }
    }

    override fun close() {
        retainedResolver = null
        retainedUri = null
    }

    @TargetApi(Build.VERSION_CODES.Q)
    private object Api29 {
        fun open(resolver: ContentResolver, uri: Uri): ParcelFileDescriptor? {
            return try {
                resolver.openFileDescriptor(uri, "rw")
            } catch (cause: android.app.RecoverableSecurityException) {
                val intentSender = cause.userAction.actionIntent.intentSender
                throw TagLibWritePermissionException(
                    "The content provider requires user approval before this item can be modified.",
                    intentSender,
                    cause
                )
            }
        }
    }
}
