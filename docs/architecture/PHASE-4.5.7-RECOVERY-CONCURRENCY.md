# Phase 4.5.7 — Recovery & Concurrency

## Scope

This phase hardens the existing Working Copy and publication implementation without changing the public Kotlin API, JNI method signatures, Android toolchain, ABI targets, or TagLib 2.3.2 integration.

## Session lifecycle

- Kotlin `TagSession` continues to serialize every operation with `close()` using its session monitor.
- The native handle registry resolves opaque handles to `shared_ptr<NativeSession>` before a session mutex is acquired. Removing a handle prevents new acquisitions while in-flight calls retain a safe object lifetime.
- Native close removes the handle from the registry, waits for the session mutex, destroys the TagLib parser before its stream, and closes the duplicated descriptors. Repeated close calls are harmless.
- A native metadata mutation or save failure marks the session's Working Copy as untrusted. Further reads, mutations, saves, and publications fail; the consumer must close the session. This avoids continuing with bytes or parser state that may have been partially modified.

## Destination coordination and source versions

Publications are serialized inside the current process by a mutex registry keyed by the source descriptor's `fstat()` device and inode. The registry stores weak references and removes expired entries lazily.

After a successful publication, the new descriptor identity is aliased to the same mutex. This keeps sessions opened against the previous inode coordinated with sessions opened after a local atomic rename. Both local and Content URI publication enter the coordinator while holding the session mutex. The lock order is always **session mutex, then resource mutex**.

The existing source checks compare device, inode, size, and high-resolution modification/change timestamps where available. Local publication also verifies the directory entry immediately before `renameat()` and refreshes the session baseline after the rename. Content URI publication refreshes the observable descriptor baseline after successful completion.

### Identity limits

Coordination is limited to resources whose descriptors expose the same device/inode identity. This phase does not canonicalize local paths or retain a URI-based alias key. Two different provider URIs that refer to one item, or provider descriptors that expose unrelated/unstable identities for the same item, may therefore evade the coordinator. Content providers may also omit useful timestamp/version semantics.

The coordinator is process-local. It does not lock out other processes or external writers. Existing optimistic source checks reject changes that are observable before publication, but cannot close every race against writers that do not participate in this process. These cases remain best-effort and are not advertised as fully protected.

## Orphan recovery

Recovery runs opportunistically before a new Working Copy is created:

1. The manager acquires the existing `.working-copy.lock` directory lock.
2. It scans only filenames matching the exact reserved `working-<canonical-UUID>.tmp` pattern.
3. Each candidate is opened read/write with `O_NOFOLLOW`; its descriptor must identify a regular file with one link.
4. The manager attempts a non-blocking exclusive `flock()`. A locked file is treated as active and is not touched.
5. After acquiring the lock, the manager compares `fstat()` and `lstat()` device/inode identities and removes the path only if they still match and the path remains a single-link regular file.
6. The candidate lock and descriptor are released in `finally`.

If the file cannot be opened, locked, or verified, it is left untouched. Recovery never scans publication directories, arbitrary extensions, or files selected only by age. A failed normal unlink therefore leaves a candidate for a later safe recovery attempt.

## Cleanup and failure behavior

- `WorkingCopy.close()` remains idempotent. It removes only the inode originally owned by that session while the session lock is still held, then closes the descriptor even if unlink fails.
- `TagSession.close()` continues attempting every cleanup step and attaches secondary cleanup failures to the primary failure as suppressed exceptions.
- A failed native mutation/save poisons the native session until close. A failed publication before its commit does not poison the saved Working Copy, so the consumer can retry publication while the session remains valid.
- Local publication's `renameat()` remains the commit point. A directory `fsync()` failure is reported as publication visible but durability unconfirmed.
- Content URI publication remains provider-dependent and non-atomic; a failure after writing begins may leave the destination partially modified.

## Verification boundary

This phase adds implementation hardening and documentation, not the full regression/adversarial test suite. The project workflow assigns Android compilation to GitHub Actions. No Android build or device-level concurrency/recovery test is claimed by this change.
