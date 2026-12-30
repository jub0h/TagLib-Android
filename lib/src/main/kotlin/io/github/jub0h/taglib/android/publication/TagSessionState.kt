package io.github.jub0h.taglib.android.publication

/**
 * Stable lifecycle contract for an opened TagLib session.
 *
 * [WRITE_FAILED_REQUIRES_REOPEN] is terminal for the native session: close it
 * and open the original source again. [PUBLISH_FAILED_RETRYABLE] only means
 * that publication failed before the destination was modified; the saved
 * Working Copy remains eligible for another publication attempt.
 */
public enum class TagSessionState {
    /** The session is open and its Working Copy matches the last save checkpoint. */
    OPEN,

    /** Mutations are pending in the private Working Copy. */
    DIRTY,

    /** The Working Copy was saved and validated successfully. */
    SAVED,

    /** A write or post-save validation failed; reopen from the original source. */
    WRITE_FAILED_REQUIRES_REOPEN,

    /** Publication failed before modifying its destination and may be retried. */
    PUBLISH_FAILED_RETRYABLE,

    /** The session has been closed and cannot be used again. */
    CLOSED
}
