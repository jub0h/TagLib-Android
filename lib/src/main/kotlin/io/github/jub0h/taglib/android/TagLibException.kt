package io.github.jub0h.taglib.android

import io.github.jub0h.taglib.android.diagnostics.TagLibDiagnostic
import java.io.IOException

/**
 * Base exception for TagLib-Android operations.
 *
 * Extending IOException allows Java and Kotlin consumers to handle
 * library failures through the standard I/O exception hierarchy.
 */
open class TagLibException @JvmOverloads constructor(
    message: String,
    cause: Throwable? = null
) : IOException(message, cause) {

    /**
     * Structured native failure context, when this exception originated at the
     * JNI boundary. Application-side validation and Android I/O failures may
     * leave this value null.
     */
    val diagnostic: TagLibDiagnostic?
        get() = nativeDiagnostic

    @Volatile
    private var nativeDiagnostic: TagLibDiagnostic? = null

    internal fun attachDiagnostic(value: TagLibDiagnostic) {
        check(nativeDiagnostic == null) {
            "A native diagnostic has already been attached to this exception."
        }
        nativeDiagnostic = value
    }
}

/**
 * Indicates that an audio source could not be resolved or opened.
 */
open class TagLibSourceException @JvmOverloads constructor(
    message: String,
    cause: Throwable? = null
) : TagLibException(message, cause)

/**
 * Indicates that Android or a content provider denied source access.
 */
open class TagLibPermissionException @JvmOverloads constructor(
    message: String,
    cause: Throwable? = null
) : TagLibException(message, cause)

/**
 * Indicates that a source is not recognized as a supported audio format.
 */
class TagLibUnsupportedFormatException @JvmOverloads constructor(
    message: String,
    cause: Throwable? = null
) : TagLibException(message, cause)

/**
 * Indicates that a recognized audio format contains invalid or incomplete data.
 */
class TagLibInvalidAudioFileException @JvmOverloads constructor(
    message: String,
    cause: Throwable? = null
) : TagLibException(message, cause)

/**
 * Indicates that a parser or descriptor read failed.
 */
class TagLibReadException @JvmOverloads constructor(
    message: String,
    cause: Throwable? = null
) : TagLibException(message, cause)

/**
 * Indicates that a configured resource budget was exceeded.
 *
 * @property resource The resource budget that rejected the operation.
 * @property actualValue The measured value that exceeded the budget, when available.
 * @property maximumValue The configured maximum, when available.
 */
class TagLibResourceLimitException @JvmOverloads constructor(
    val resource: String,
    message: String,
    cause: Throwable? = null,
    val actualValue: Long? = null,
    val maximumValue: Long? = null
) : TagLibException(message, cause)

/**
 * Indicates that the observable source identity or version changed during an
 * operation.
 */
class TagLibSourceChangedException @JvmOverloads constructor(
    message: String,
    cause: Throwable? = null
) : TagLibException(message, cause)

/**
 * Indicates that an owned resource could not be released correctly.
 */
class TagLibCleanupException @JvmOverloads constructor(
    message: String,
    cause: Throwable? = null
) : TagLibException(message, cause)


/**
 * Indicates that a content provider requires an explicit user-approved write
 * permission flow before the publication can be retried.
 *
 * The application must launch [intentSender] from an Activity or Fragment.
 */
class TagLibWritePermissionException @JvmOverloads constructor(
    message: String,
    val intentSender: android.content.IntentSender,
    cause: Throwable? = null
) : TagLibPermissionException(message, cause)

/**
 * Indicates that publication failed. A content URI may already contain a
 * partially written file when [destinationMayBeModified] is true.
 */
class TagLibPublishException @JvmOverloads constructor(
    message: String,
    val destinationMayBeModified: Boolean,
    cause: Throwable? = null,
    val reason: Reason = Reason.UNKNOWN
) : TagLibException(message, cause) {
    /** Stable category describing why publication or its verification failed. */
    enum class Reason {
        UNKNOWN,
        CONTENT_VERIFY_FAILED,
        CONTENT_VERIFICATION_UNAVAILABLE,
        PARTIAL_WRITE,
        PROVIDER_REJECTED,
        SOURCE_CHANGED
    }
}
