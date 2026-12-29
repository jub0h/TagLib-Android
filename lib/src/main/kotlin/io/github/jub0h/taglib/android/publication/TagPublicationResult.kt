package io.github.jub0h.taglib.android.publication

/** Describes the visibility, verification, and durability outcome of a completed publication. */
@ConsistentCopyVisibility
public data class TagPublicationResult internal constructor(
    val status: Status
) {
    public enum class Status {
        /** A local replacement is visible and its parent directory was synchronized. */
        PUBLISHED_DURABLE,

        /** A local replacement is visible, but parent-directory durability was not confirmed. */
        PUBLISHED_DURABILITY_UNCONFIRMED,

        /** A content URI was written and synchronized by the provider descriptor (FAST mode). */
        PUBLISHED_CONTENT_URI_DURABLE,

        /** A content URI was written, but provider-level durability was not confirmed (FAST mode). */
        PUBLISHED_CONTENT_URI_DURABILITY_UNCONFIRMED,

        /** A content URI was reopened and its complete content was verified; durability was confirmed. */
        PUBLISHED_CONTENT_URI_VERIFIED_DURABLE,

        /** A content URI was reopened and its complete content was verified; durability was not confirmed. */
        PUBLISHED_CONTENT_URI_VERIFIED_DURABILITY_UNCONFIRMED,

        /** Publication completed, but the provider did not permit read-back verification; durability was confirmed. */
        PUBLISHED_CONTENT_URI_VERIFICATION_UNAVAILABLE_DURABLE,

        /** Publication completed, but read-back verification or durability could not be confirmed. */
        PUBLISHED_CONTENT_URI_VERIFICATION_UNAVAILABLE_DURABILITY_UNCONFIRMED
    }

    public val isPublished: Boolean
        get() = true

    public val isAtomic: Boolean
        get() = status == Status.PUBLISHED_DURABLE ||
                status == Status.PUBLISHED_DURABILITY_UNCONFIRMED

    /** True only when a post-publication read-back matched the saved Working Copy. */
    public val isVerified: Boolean
        get() = status == Status.PUBLISHED_CONTENT_URI_VERIFIED_DURABLE ||
                status == Status.PUBLISHED_CONTENT_URI_VERIFIED_DURABILITY_UNCONFIRMED

    /** True when VERIFIED mode was requested, even if the provider denied read-back access. */
    public val isVerificationRequested: Boolean
        get() = isVerified ||
                status == Status.PUBLISHED_CONTENT_URI_VERIFICATION_UNAVAILABLE_DURABLE ||
                status == Status.PUBLISHED_CONTENT_URI_VERIFICATION_UNAVAILABLE_DURABILITY_UNCONFIRMED

    public val isDurabilityConfirmed: Boolean
        get() = status == Status.PUBLISHED_DURABLE ||
                status == Status.PUBLISHED_CONTENT_URI_DURABLE ||
                status == Status.PUBLISHED_CONTENT_URI_VERIFIED_DURABLE ||
                status == Status.PUBLISHED_CONTENT_URI_VERIFICATION_UNAVAILABLE_DURABLE
}
