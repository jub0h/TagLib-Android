package io.github.jub0h.taglib.android

/** Describes the visibility and durability outcome of a completed publication. */
data class TagPublicationResult(
    val status: Status
) {
    enum class Status {
        /** A local replacement is visible and its parent directory was synchronized. */
        PUBLISHED_DURABLE,

        /** A local replacement is visible, but parent-directory durability was not confirmed. */
        PUBLISHED_DURABILITY_UNCONFIRMED,

        /** A content URI was written and synchronized by the provider descriptor. */
        PUBLISHED_CONTENT_URI_DURABLE,

        /** A content URI was written, but provider-level durability was not confirmed. */
        PUBLISHED_CONTENT_URI_DURABILITY_UNCONFIRMED
    }

    val isPublished: Boolean
        get() = true

    val isAtomic: Boolean
        get() = status == Status.PUBLISHED_DURABLE ||
                status == Status.PUBLISHED_DURABILITY_UNCONFIRMED

    val isDurabilityConfirmed: Boolean
        get() = status == Status.PUBLISHED_DURABLE ||
                status == Status.PUBLISHED_CONTENT_URI_DURABLE
}
