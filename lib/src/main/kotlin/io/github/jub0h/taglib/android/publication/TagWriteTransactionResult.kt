package io.github.jub0h.taglib.android.publication

import java.util.Collections

/** Describes whether the transaction's Working Copy save completed and reopened. */
public enum class TagWriteSaveStatus {
    /** An operation failed before the transaction reached its save pass. */
    NOT_ATTEMPTED,
    /** The saved Working Copy was reopened with a fresh parser and validated. */
    SAVED_AND_REOPENED,
    /** An unchanged Matroska Working Copy was stream-verified without serializer invocation. */
    SAVED_WITHOUT_REOPEN,
    /** The save or post-save validation failed. */
    FAILED
}

/** Describes the outcome of one operation recorded in a write transaction. */
public enum class TagWriteOperationStatus {
    /** The operation completed and TagLib accepted all supplied values. */
    APPLIED,
    /** The operation completed, but TagLib rejected some or all supplied values. */
    PARTIALLY_APPLIED,
    /** TagLib declined the operation without reporting a partial application. */
    NOT_APPLIED,
    /** The operation was reached but failed; the native session is untrusted. */
    FAILED_UNTRUSTED,
    /** The operation was skipped because an earlier operation failed. */
    NOT_ATTEMPTED
}

/** Immutable outcome for one ordered transaction operation. */
public class TagWriteOperationResult internal constructor(
    public val index: Int,
    public val operation: String,
    public val status: TagWriteOperationStatus,
    public val detail: String?
)

/**
 * Immutable result of a grouped Working Copy write. A transaction is complete
 * only when every operation was fully applied and the single save pass
 * succeeded. [saveStatus] distinguishes a full parser reopen from Matroska's
 * unchanged-copy verification path. Publication remains a separate
 * TagSession operation.
 */
public class TagWriteTransactionResult internal constructor(
    operations: List<TagWriteOperationResult>,
    public val saved: Boolean,
    public val saveFailure: String?,
    public val sessionInvalidated: Boolean,
    public val workingCopyReopenedAndValidated: Boolean = false
) {
    /** Describes the final save/reopen stage without conflating it with publication. */
    public val saveStatus: TagWriteSaveStatus
        get() = when {
            saveFailure != null -> TagWriteSaveStatus.FAILED
            saved && workingCopyReopenedAndValidated -> TagWriteSaveStatus.SAVED_AND_REOPENED
            saved -> TagWriteSaveStatus.SAVED_WITHOUT_REOPEN
            else -> TagWriteSaveStatus.NOT_ATTEMPTED
        }

    /** True when the native session can still be used after this transaction result. */
    public val isSessionUsable: Boolean
        get() = !sessionInvalidated

    public val operations: List<TagWriteOperationResult> =
        Collections.unmodifiableList(ArrayList(operations))

    public val isComplete: Boolean
        get() = saved && operations.all { it.status == TagWriteOperationStatus.APPLIED }

    public val appliedCount: Int
        get() = operations.count { it.status == TagWriteOperationStatus.APPLIED }

    public val partiallyAppliedCount: Int
        get() = operations.count { it.status == TagWriteOperationStatus.PARTIALLY_APPLIED }

    public val notAppliedCount: Int
        get() = operations.count { it.status == TagWriteOperationStatus.NOT_APPLIED }

    public val failedCount: Int
        get() = operations.count { it.status == TagWriteOperationStatus.FAILED_UNTRUSTED }

    public val notAttemptedCount: Int
        get() = operations.count { it.status == TagWriteOperationStatus.NOT_ATTEMPTED }
}
