package io.github.jub0h.taglib.android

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
) : IOException(message, cause)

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
