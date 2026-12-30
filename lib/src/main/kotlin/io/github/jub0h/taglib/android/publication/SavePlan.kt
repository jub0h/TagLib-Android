package io.github.jub0h.taglib.android.publication

/**
 * Conservative preflight description for the next Working Copy save.
 *
 * A plan is advisory: the native writer still validates the complete file and
 * may reject a save if the file or provider changes before the operation.
 */
public data class SavePlan internal constructor(
    public val state: TagSessionState,
    public val requiresSave: Boolean,
    public val canSave: Boolean,
    public val mayRewriteContainer: Boolean,
    public val publicationAvailable: Boolean,
    public val publicationIsAtomic: Boolean,
    public val blockers: List<String>
) {
    /** True when the plan is actionable without reopening the session. */
    public val isActionable: Boolean
        get() = canSave && blockers.isEmpty()
}
