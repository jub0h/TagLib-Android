# Phase 4.5.7-C — Content URI Publication Hardening

## Scope

This phase hardens the existing provider-backed `content://` publication path.
It does not add MediaStore-specific replacement, SAF document creation, or an
atomic-replacement guarantee. The native publication procedure remains
sequential and provider-dependent.

## Publication modes

`TagSession.publish()` delegates to `publish(PublishMode.VERIFIED)`.
The no-argument API remains present for Java and Kotlin callers.

- `FAST` retains the native capability checks, source/version preflight,
  sequential copy, explicit truncation, provider-descriptor synchronization,
  and final-size validation. It skips the additional SHA-256 read-back.
- `VERIFIED` performs the same native publication and then independently
  reopens the content URI in read mode. It compares the complete byte count and
  SHA-256 digest against the saved private Working Copy.

The mode only changes content URI publication. Local publication continues to
use its existing descriptor-relative atomic replacement and durability result.

## Verification procedure

Before opening the destination for writing, VERIFIED mode hashes the saved
Working Copy through positional reads (`pread`) and a fixed 64 KiB buffer.
Positional reads do not disturb the file offset shared with the native
`CheckedFdIOStream`. The Working Copy's device, inode, size, modification time,
and change time are checked again after hashing.

The native publisher then performs its existing destination preflight and
sequential write. It checks short positive writes by continuing until each
buffer is fully written, truncates trailing bytes, synchronizes when supported,
and checks the final descriptor size.

After the writable provider descriptor has been closed, VERIFIED mode opens a
fresh read descriptor for the same URI. It streams the complete resource through
a fixed 64 KiB buffer, computes SHA-256, and compares both size and digest.
Neither the Working Copy nor the destination is loaded fully into memory.

## Result and failure semantics

`TagPublicationResult.isVerified` is true only after a successful read-back
match. `isVerificationRequested` distinguishes VERIFIED mode from FAST mode.

The result statuses distinguish:
- FAST content publication with confirmed or unconfirmed provider durability.
- VERIFIED content publication with a matching read-back and confirmed or
  unconfirmed provider durability.
- Completed publication where read-back verification was unavailable, with
  confirmed or unconfirmed provider durability.

A provider that refuses read access, returns no readable descriptor, or fails
during read-back produces an explicit verification-unavailable result. This is
not a successful verification and is not silently downgraded to FAST.

A readable destination whose byte count or SHA-256 digest differs from the
Working Copy causes `TagLibPublishException` with reason
`CONTENT_VERIFY_FAILED` and `destinationMayBeModified = true`. The mismatch is
reported after publication; the library cannot roll back a provider-backed
write.

Provider write failures retain `destinationMayBeModified`. Native write errors
after the first destination byte are classified as `PARTIAL_WRITE`; failures
before modification or a provider rejecting the requested operation are
classified as `PROVIDER_REJECTED`. Existing source-change detection continues
to use `TagLibSourceChangedException`.

## Guarantees and limitations

- SHA-256 verification confirms the bytes returned by a fresh read of the same
  URI at verification time. It does not prove that a remote provider has
  durably committed those bytes to physical storage.
- The URI may refer to a provider-managed resource whose identity or content
  can change independently. Verification is a read-back observation, not a
  cross-process lock.
- A provider may permit writing but deny reading. In that case publication can
  complete while verification remains unavailable.
- `fsync()` support and its meaning remain provider/descriptor dependent.
- Content URI publication remains non-atomic. A process interruption or
  provider failure can leave partial content.
- No universal free-space query exists for arbitrary `ContentProvider`
  implementations; the phase does not claim one.
- MediaStore `IS_PENDING` workflows and SAF document replacement are deferred.
  Creating a replacement document can change the URI and is not equivalent to
  an atomic replacement of an existing document.

## Compatibility

The no-argument `publish()` method remains available. `publish(PublishMode)`
is additive. `TagLibPublishException` retains its existing message,
`destinationMayBeModified`, and cause constructor forms while adding a reason
classification. Existing publication result statuses remain unchanged; new
statuses describe VERIFIED and verification-unavailable outcomes.

No dependencies, Gradle/AGP/Kotlin/NDK/CMake versions, SDK levels, or ABIs are
changed by this phase.
