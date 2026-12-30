package io.github.jub0h.taglib.android.internal

import io.github.jub0h.taglib.android.TagLibCleanupException
import io.github.jub0h.taglib.android.TagLibException
import io.github.jub0h.taglib.android.TagLibInvalidAudioFileException
import io.github.jub0h.taglib.android.TagLibPermissionException
import io.github.jub0h.taglib.android.TagLibPublishException
import io.github.jub0h.taglib.android.TagLibReadException
import io.github.jub0h.taglib.android.TagLibResourceLimitException
import io.github.jub0h.taglib.android.TagLibSourceChangedException
import io.github.jub0h.taglib.android.TagLibSourceException
import io.github.jub0h.taglib.android.TagLibUnsupportedFormatException
import io.github.jub0h.taglib.android.diagnostics.TagLibDiagnostic
import io.github.jub0h.taglib.android.diagnostics.TagLibDiagnosticCode

/**
 * Converts the stable internal JNI error catalog into public Kotlin errors.
 */
internal object NativeExceptionMapper {

    public fun toPublic(cause: NativeTagLibException): Exception {
        val exception = when (cause.code) {
            NativeErrorCode.INVALID_ARGUMENT -> if (
                cause.operation == "publish" || cause.operation == "publishContentUri"
            ) {
                IllegalStateException(
                    cause.message ?: "The Working Copy must be saved before publication.", cause
                )
            } else {
                IllegalArgumentException(
                    cause.message ?: "The native resource configuration is invalid.", cause
                )
            }

            NativeErrorCode.READ_ONLY -> if (cause.operation == "publishContentUri") {
                TagLibPublishException(
                    cause.message ?: "The content provider returned a read-only destination.",
                    destinationMayBeModified = false,
                    cause = cause,
                    reason = TagLibPublishException.Reason.PROVIDER_REJECTED
                )
            } else if (
                cause.operation == "setProperties" ||
                cause.operation == "setId3v1GenreNumber" ||
                cause.operation == "removeUnsupportedProperties" ||
                cause.operation == "save" ||
                cause.operation == "publish"
            ) {
                IllegalStateException(
                    cause.message ?: "The native audio session is read-only.", cause
                )
            } else {
                TagLibException(
                    cause.message ?: "The native audio resource is read-only.", cause
                )
            }

            NativeErrorCode.SESSION_CLOSED -> IllegalStateException(
                cause.message ?: "The native audio session cannot be modified.", cause
            )

            NativeErrorCode.UNSUPPORTED_FORMAT ->
                TagLibUnsupportedFormatException(cause.message ?: "Unsupported audio format.", cause)

            NativeErrorCode.INVALID_FILE,
            NativeErrorCode.PARSER_INCOMPLETE ->
                TagLibInvalidAudioFileException(cause.message ?: "Invalid audio file.", cause)

            NativeErrorCode.RESOURCE_LIMIT ->
                TagLibResourceLimitException(
                    resource = cause.resourceName ?: "unknown",
                    message = cause.message ?: "A configured resource limit was exceeded.",
                    cause = cause,
                    actualValue = cause.actualValue.takeIf { it >= 0L },
                    maximumValue = cause.maximumValue.takeIf { it >= 0L }
                )

            NativeErrorCode.SOURCE_CHANGED ->
                TagLibSourceChangedException(cause.message ?: "The source changed during parsing.", cause)

            NativeErrorCode.READ_FAILED ->
                TagLibReadException(cause.message ?: "Failed to read audio metadata.", cause)

            NativeErrorCode.WRITE_FAILED,
            NativeErrorCode.SAVE_REJECTED -> if (cause.operation == "publish" ||
                cause.operation == "publishContentUri") {
                TagLibPublishException(
                    cause.message ?: "The content destination could not be published.",
                    cause.destinationMayBeModified,
                    cause,
                    if (cause.operation == "publishContentUri" && cause.destinationMayBeModified) {
                        TagLibPublishException.Reason.PARTIAL_WRITE
                    } else if (cause.operation == "publishContentUri") {
                        TagLibPublishException.Reason.PROVIDER_REJECTED
                    } else {
                        TagLibPublishException.Reason.UNKNOWN
                    }
                )
            } else {
                TagLibException(
                    cause.message ?: "The metadata changes could not be saved or published.", cause
                )
            }

            NativeErrorCode.NO_SPACE -> if (cause.operation == "publishContentUri") {
                TagLibPublishException(
                    cause.message ?: "The content destination ran out of storage during publication.",
                    cause.destinationMayBeModified,
                    cause,
                    if (cause.destinationMayBeModified) {
                        TagLibPublishException.Reason.PARTIAL_WRITE
                    } else {
                        TagLibPublishException.Reason.PROVIDER_REJECTED
                    }
                )
            } else {
                TagLibResourceLimitException(
                    resource = "writeAvailableBytes",
                    message = cause.message ?: "Insufficient storage is available for the write operation.",
                    cause = cause
                )
            }

            NativeErrorCode.SOURCE_PERMISSION_DENIED -> if (
                cause.operation == "publishContentUri" && cause.destinationMayBeModified
            ) {
                TagLibPublishException(
                    cause.message ?: "Permission was denied during content publication.",
                    destinationMayBeModified = true,
                    cause = cause,
                    reason = TagLibPublishException.Reason.PARTIAL_WRITE
                )
            } else {
                TagLibPermissionException(
                    cause.message ?: "Access to the audio source was denied.",
                    cause
                )
            }

            NativeErrorCode.SOURCE_OPEN_FAILED ->
                TagLibSourceException(cause.message ?: "Failed to open the audio source.", cause)

            NativeErrorCode.CLEANUP_FAILED ->
                TagLibCleanupException(
                    cause.message ?: "Failed to release native resources.",
                    cause
                )

            else -> TagLibException(
                cause.message ?: "The native TagLib operation failed.",
                cause
            )
        }

        if (exception is TagLibException) {
            exception.attachDiagnostic(
                TagLibDiagnostic(
                    code = diagnosticCode(cause.code),
                    nativeCode = cause.code,
                    operation = cause.operation,
                    nativeErrno = cause.nativeErrno.takeIf { it > 0 },
                    resourceName = cause.resourceName?.takeIf { it.isNotBlank() }
                        ?: if (cause.code == NativeErrorCode.NO_SPACE) "writeAvailableBytes" else null,
                    actualValue = cause.actualValue.takeIf { it >= 0L },
                    maximumValue = cause.maximumValue.takeIf { it >= 0L }
                )
            )
        }
        return exception
    }

    private fun diagnosticCode(nativeCode: Int): TagLibDiagnosticCode = when (nativeCode) {
        NativeErrorCode.INVALID_ARGUMENT -> TagLibDiagnosticCode.INVALID_ARGUMENT
        NativeErrorCode.SOURCE_OPEN_FAILED -> TagLibDiagnosticCode.SOURCE_OPEN_FAILED
        NativeErrorCode.SOURCE_PERMISSION_DENIED -> TagLibDiagnosticCode.SOURCE_PERMISSION_DENIED
        NativeErrorCode.UNSUPPORTED_FORMAT -> TagLibDiagnosticCode.UNSUPPORTED_FORMAT
        NativeErrorCode.INVALID_FILE -> TagLibDiagnosticCode.INVALID_FILE
        NativeErrorCode.READ_FAILED -> TagLibDiagnosticCode.READ_FAILED
        NativeErrorCode.READ_ONLY -> TagLibDiagnosticCode.READ_ONLY
        NativeErrorCode.WRITE_FAILED -> TagLibDiagnosticCode.WRITE_FAILED
        NativeErrorCode.NO_SPACE -> TagLibDiagnosticCode.NO_SPACE
        NativeErrorCode.SAVE_REJECTED -> TagLibDiagnosticCode.SAVE_REJECTED
        NativeErrorCode.SESSION_CLOSED -> TagLibDiagnosticCode.SESSION_CLOSED
        NativeErrorCode.NATIVE_EXCEPTION -> TagLibDiagnosticCode.NATIVE_EXCEPTION
        NativeErrorCode.NATIVE_UNKNOWN -> TagLibDiagnosticCode.NATIVE_UNKNOWN
        NativeErrorCode.RESOURCE_LIMIT -> TagLibDiagnosticCode.RESOURCE_LIMIT
        NativeErrorCode.SOURCE_CHANGED -> TagLibDiagnosticCode.SOURCE_CHANGED
        NativeErrorCode.PARSER_INCOMPLETE -> TagLibDiagnosticCode.PARSER_INCOMPLETE
        NativeErrorCode.CLEANUP_FAILED -> TagLibDiagnosticCode.CLEANUP_FAILED
        else -> TagLibDiagnosticCode.UNKNOWN
    }
}
