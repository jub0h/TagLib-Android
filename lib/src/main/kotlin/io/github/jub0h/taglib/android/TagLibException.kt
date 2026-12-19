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
 * Indicates that an owned resource could not be released correctly.
 */
class TagLibCleanupException @JvmOverloads constructor(
    message: String,
    cause: Throwable? = null
) : TagLibException(message, cause)