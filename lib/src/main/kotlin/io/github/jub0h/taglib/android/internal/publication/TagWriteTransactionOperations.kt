package io.github.jub0h.taglib.android.internal.publication

import io.github.jub0h.taglib.android.ResourceLimits
import io.github.jub0h.taglib.android.TagSession
import io.github.jub0h.taglib.android.publication.TagWriteOperationStatus

/** Internal operation record consumed by TagSession when executing a write transaction. */
internal class TagWriteTransactionOperation(
    val name: String,
    val preflight: (ResourceLimits) -> Unit,
    val execute: (TagSession) -> TagWriteTransactionOutcome
)

/** Internal normalized outcome produced by one transaction operation. */
internal class TagWriteTransactionOutcome(
    val status: TagWriteOperationStatus = TagWriteOperationStatus.APPLIED,
    val detail: String? = null
)
