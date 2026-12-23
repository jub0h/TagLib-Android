# Phase 4.7.4 — Write Management

## Scope

Phase 4.7.4 adds an ordered transaction DSL over the private Working Copy. It
reuses the existing validated TagSession mutation APIs, holds the TagSession
monitor for the complete transaction, and invokes save/verification once after
all operations complete. It does not publish the Working Copy and does not add
artwork-specific operations.

The public entry point is additive and keeps publication explicit:

```kotlin
val result = session.writeTransaction {
    updateProperties(mapOf("TITLE" to listOf("New title")))
    mergeProperties(mapOf("ARTIST" to listOf("Guest artist")))
}

if (result.isComplete) {
    session.publish()
}
```

Supported transaction operations are:

- Replace, update, merge, and remove common textual properties.
- Remove common unsupported metadata identifiers.
- Replace, update, merge, and remove textual properties for a selected tag
  family.
- Remove unsupported metadata identifiers from a selected tag family.
- Replace common or family-scoped complex-property records.
- Create or selectively strip a tag family where the existing API supports it.

## Execution and failure contract

The DSL block only records operations. If the block itself throws, no mutation
has started. Before execution, the transaction validates every supplied text,
key, complex value, and configured input budget. Once execution begins,
operations run in declaration order while the TagSession monitor is held,
preventing other public calls on that session from interleaving. Each JNI call
is additionally protected by the existing native per-session mutex; that
native mutex is not held continuously across the Kotlin transaction.

TagLib does not provide a general rollback mechanism for these mutations. The
transaction therefore does not claim ACID atomicity. If an operation throws,
execution stops immediately, the current operation is reported as
`FAILED_UNTRUSTED`, later operations are `NOT_ATTEMPTED`, and the native session
is explicitly marked untrusted whenever the native mutation path reports an
uncertain write or earlier operations have already completed. A first
pre-mutation rejection leaves an otherwise untouched session usable.
Previously completed operations remain reported as applied; they are not
rolled back. A TagLib result that reports
unhandled textual properties or declines a complex-property update is reported
as `PARTIALLY_APPLIED` when some values were handled, or `NOT_APPLIED` when
a complex-property setter declines the whole operation. Neither outcome by
itself stops later operations.

When all operations return, the transaction calls the existing save-and-verify
path exactly once. A save failure is recorded separately and leaves the native
session untrusted. A successful save means only that the private Working Copy
was saved and reparsed successfully; callers must still call `publish()` to
update the original destination.

## Result model

`TagWriteTransactionResult` exposes ordered per-operation results, counts by
status, `saved`, `saveFailure`, `sessionInvalidated`, and `isComplete`.
`isComplete` is true only when the save/verification pass succeeds and every
operation is fully applied.

## Compatibility and limits

Existing single-operation APIs retain their behavior. The transaction API is
additive and uses the same resource validation, format support checks, and
native write-failure handling as those APIs. No dependencies or toolchain
settings change. Artwork mutation remains in phase 4.8.
