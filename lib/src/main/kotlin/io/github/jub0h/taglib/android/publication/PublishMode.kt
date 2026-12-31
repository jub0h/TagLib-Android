package io.github.jub0h.taglib.android.publication

/**
 * Selects the verification work performed after publishing a content URI.
 */
public enum class PublishMode {
    /** Publishes using the existing provider checks without a read-back hash. */
    FAST,

    /**
     * Reopens the content URI and verifies its complete size and SHA-256 digest.
     * Read-back consumes at most the expected size plus one byte, allowing an
     * oversized provider result to be rejected without reading it to EOF.
     */
    VERIFIED
}
