package io.github.jub0h.taglib.android

/** Describes the visibility and durability outcome of local publication. */
data class TagPublicationResult(
    val status: Status
) {
    enum class Status {
        /** The replacement is visible and the parent directory was synchronized. */
        PUBLISHED_DURABLE,

        /** The replacement is visible, but parent-directory durability was not confirmed. */
        PUBLISHED_DURABILITY_UNCONFIRMED
    }

    val isPublished: Boolean
        get() = true

    val isDurabilityConfirmed: Boolean
        get() = status == Status.PUBLISHED_DURABLE
}
