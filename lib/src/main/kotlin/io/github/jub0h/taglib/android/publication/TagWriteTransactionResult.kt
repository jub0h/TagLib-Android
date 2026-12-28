package io.github.jub0h.taglib.android.publication

import java.util.Collections

/** Describes the outcome of one operation recorded in a write transaction. */
enum class TagWriteOperationStatus {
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
class TagWriteOperationResult internal constructor(
    val index: Int,
    val operation: String,
    val status: TagWriteOperationStatus,
    val detail: String?
)

/**
 * Immutable result of a grouped Working Copy write. A transaction is complete
 * only when every operation was fully applied and the single save/verification
 * pass succeeded. Publication remains a separate TagSession operation.
 */
class TagWriteTransactionResult internal constructor(
    operations: List<TagWriteOperationResult>,
    val saved: Boolean,
    val saveFailure: String?,
    val sessionInvalidated: Boolean
) {
    val operations: List<TagWriteOperationResult> =
        Collections.unmodifiableList(ArrayList(operations))

    val isComplete: Boolean
        get() = saved && operations.all { it.status == TagWriteOperationStatus.APPLIED }

    val appliedCount: Int
        get() = operations.count { it.status == TagWriteOperationStatus.APPLIED }

    val partiallyAppliedCount: Int
        get() = operations.count { it.status == TagWriteOperationStatus.PARTIALLY_APPLIED }

    val notAppliedCount: Int
        get() = operations.count { it.status == TagWriteOperationStatus.NOT_APPLIED }

    val failedCount: Int
        get() = operations.count { it.status == TagWriteOperationStatus.FAILED_UNTRUSTED }

    val notAttemptedCount: Int
        get() = operations.count { it.status == TagWriteOperationStatus.NOT_ATTEMPTED }
}
