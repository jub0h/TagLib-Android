package io.github.jub0h.taglib.android.internal.publication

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
import java.security.MessageDigest

/** Opens a content destination only for the duration of one publication. */
internal class ContentUriPublicationTarget(
    contentResolver: ContentResolver,
    uri: Uri
) : Closeable {
    private var retainedResolver: ContentResolver? = contentResolver
    private var retainedUri: Uri? = uri

    public fun openWritableDescriptor(): ParcelFileDescriptor {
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
                destinationMayBeModified = false,
                reason = TagLibPublishException.Reason.PROVIDER_REJECTED
            )
        } catch (cause: TagLibWritePermissionException) {
            throw cause
        } catch (cause: TagLibPublishException) {
            throw cause
        } catch (cause: SecurityException) {
            throw TagLibPermissionException(
                "Permission denied while opening the content destination.", cause
            )
        } catch (cause: IOException) {
            throw TagLibPublishException(
                "Unable to open the content destination for writing.",
                destinationMayBeModified = false,
                cause = cause,
                reason = TagLibPublishException.Reason.PROVIDER_REJECTED
            )
        }
    }

    /**
     * Reopens the published URI independently and compares its complete bytes
     * with the expected Working Copy size and SHA-256 digest. The read is
     * bounded to [expectedSize] bytes plus one probe byte, so an oversized
     * provider stream is rejected without being consumed to EOF.
     *
     * A provider that refuses read access, or fails while streaming the
     * descriptor, produces UNAVAILABLE rather than a false verification.
     */
    public fun verifyReadable(expectedSize: Long, expectedDigest: ByteArray): VerificationResult {
        if (expectedSize < 0L || expectedDigest.size != SHA_256_DIGEST_BYTES) {
            return VerificationResult.MISMATCH
        }
        val resolver = retainedResolver ?: return VerificationResult.UNAVAILABLE
        val destinationUri = retainedUri ?: return VerificationResult.UNAVAILABLE
        val descriptor = try {
            resolver.openFileDescriptor(destinationUri, "r")
                ?: return VerificationResult.UNAVAILABLE
        } catch (_: SecurityException) {
            return VerificationResult.UNAVAILABLE
        } catch (_: IOException) {
            return VerificationResult.UNAVAILABLE
        }

        return try {
            val digest = MessageDigest.getInstance("SHA-256")
            var actualSize = 0L
            ParcelFileDescriptor.AutoCloseInputStream(descriptor).use { input ->
                val buffer = ByteArray(64 * 1024)
                while (actualSize < expectedSize) {
                    val requested = minOf(
                        buffer.size.toLong(),
                        expectedSize - actualSize
                    ).toInt()
                    val count = input.read(buffer, 0, requested)
                    when {
                        count < 0 -> break
                        count == 0 -> {
                            val singleByte = input.read()
                            if (singleByte < 0) break
                            digest.update(singleByte.toByte())
                            actualSize++
                        }
                        else -> {
                            digest.update(buffer, 0, count)
                            actualSize += count.toLong()
                        }
                    }
                }

                if (actualSize != expectedSize) {
                    return VerificationResult.MISMATCH
                }
                // One additional byte is sufficient to detect any size excess.
                if (input.read() >= 0) {
                    return VerificationResult.MISMATCH
                }
            }
            if (MessageDigest.isEqual(digest.digest(), expectedDigest)) {
                VerificationResult.VERIFIED
            } else {
                VerificationResult.MISMATCH
            }
        } catch (_: SecurityException) {
            VerificationResult.UNAVAILABLE
        } catch (_: IOException) {
            VerificationResult.UNAVAILABLE
        }
    }

    override fun close() {
        retainedResolver = null
        retainedUri = null
    }

    private companion object {
        const val SHA_256_DIGEST_BYTES = 32
    }

    internal enum class VerificationResult {
        VERIFIED,
        UNAVAILABLE,
        MISMATCH
    }

    @TargetApi(Build.VERSION_CODES.Q)
    private object Api29 {
        public fun open(resolver: ContentResolver, uri: Uri): ParcelFileDescriptor? {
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
