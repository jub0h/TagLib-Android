# Kotlin / Java / JNI / C++ Transport Contract

**Phase:** 4.6.4 — Wrapper and JNI transport design
**Status:** Architectural contract; implementation is incremental in later phases.
**Pinned native dependency:** TagLib 2.3.2

## 1. Purpose and scope

This document defines the transport boundary that future metadata families must use. It
consolidates the patterns already present in the audio-properties, format-info, common-tag,
artwork, I/O-metrics, resource-budget, and write-result paths. It does not add JNI methods,
DTO classes, public models, resource limits, or native operations by itself.

The contract has four layers:

1. **Public Kotlin API:** the only API surface intended for library consumers.
2. **Kotlin adapters:** validate inputs, invoke the Java bridge, translate errors, and map
   detached transport values into public Kotlin models.
3. **Internal Java JNI contract:** package-private bridge declarations and small transport
   DTOs whose constructor signatures are part of the JNI contract.
4. **Native C++ backend:** owns TagLib objects, native session state, descriptors, and all
   native resource lifetimes.

A change to one layer must update and verify every directly coupled layer. A Java DTO is not
public API merely because its bytecode is packaged in the AAR.

## 2. Layer responsibilities and dependency direction

### 2.1 Public Kotlin API

- Own public types, naming, nullability, mutability, and documented operation semantics.
- Expose detached values rather than TagLib implementation objects.
- Validate consumer-controlled arguments and resource-policy relationships before JNI.
- Preserve Java-friendly API behavior where explicitly declared by the public API.
- Never expose `JNIEnv`, native pointers, C++ types, Java bridge classes, or native handles.

Public models should be immutable snapshots unless a specific API operation explicitly models
mutation. Mutable arrays supplied by or returned to consumers must be copied at the public
boundary. Collection properties must not expose mutable backing collections.

### 2.2 Kotlin adapters

- Be the only Kotlin layer that directly references `NativeBridge` and its Java DTOs.
- Convert public arguments to transport primitives/arrays only after validation and defensive
  snapshotting.
- Convert transport DTOs into public Kotlin models in one place.
- Translate `NativeTagLibException` through `NativeExceptionMapper` while preserving it as the
  cause.
- Convert known transport identifiers explicitly; do not silently substitute a different
  format, tag type, enum value, or metadata value when conversion fails.
- Keep transport-specific implementation details out of public model constructors and APIs.

The existing `NativeSessionAdapter` is the reference implementation in
`io.github.jub0h.taglib.android.internal`. It shares a package with the Java
`NativeBridge` and package-private transport DTOs because Java package-private
visibility does not extend to Kotlin subpackages. This keeps the DTOs and native
method declarations package-private without widening their visibility or
changing JNI class names. The standalone Kotlin ID3v2 frame codec lives in
`.internal.jni`, while publication-specific implementation remains in
`.internal.publication`.

### 2.3 Java JNI contract

- Keep `NativeBridge` and transport DTOs package-private in
  `io.github.jub0h.taglib.android.internal`.
- Declare native entry points and Java constructor signatures called by C++.
- Use explicit primitive, string, and array fields; avoid generic `Object` payloads and
  Java-serialization-style transport.
- Keep DTOs small and focused on one snapshot or operation result.
- Defensively copy mutable arrays on construction and do not expose mutable internal arrays
  to Kotlin consumers. The adapter must still make its own public-model copies where needed.
- Keep Java DTO constructors and fields simple: JNI must not depend on Kotlin-generated
  constructors, default arguments, synthetic accessors, or Kotlin metadata.

A DTO may contain nullable reference fields only where null has a defined semantic meaning.
An absent value must not be confused with an empty string, zero, an empty byte array, or an
empty collection. For multi-state values, use an explicit discriminator or presence field.

### 2.4 Native C++ backend

- Own every TagLib object and every native allocation that outlives one JNI call.
- Use RAII for temporary TagLib objects, buffers, descriptors, locks, and intermediate
  collections.
- Return detached snapshots or operation results; never return addresses of TagLib objects.
- Keep session access serialized using the existing session mutex and handle registry.
- Validate JNI input again before narrowing, allocating, indexing, or constructing TagLib values.
- Catch all C++ exceptions at each exported JNI boundary; no C++ exception may cross JNI.

### 2.5 Allowed dependency direction

`Public Kotlin API -> Kotlin adapter -> Java JNI contract -> C++ / TagLib`.

C++ may construct the internal Java DTOs explicitly through JNI. It must not call back into
public Kotlin code to complete an ordinary metadata operation. Public Kotlin code must not
reach around the adapter to call Java bridge methods.

## 3. DTO design and evolution

### 3.1 DTO shape

A transport DTO represents one bounded logical result, not an arbitrary native object graph.
Examples already in the repository are `NativeAudioProperties`, `NativeFormatInfo`,
`NativeTagSnapshot`, `NativeArtworkInfo`, `NativeArtwork`, `NativeIoMetrics`, and
`NativeWriteResult`.

Preferred characteristics:

- `final` package-private class;
- `final` fields;
- constructor arguments that correspond one-to-one with fields;
- no behavior beyond invariant checks and defensive copying;
- no native pointer, `long`-encoded pointer, `TagLib::File`, `TagLib::Tag`, or other TagLib
  object reference;
- no implicit conversion whose behavior depends on locale or platform defaults.

### 3.2 Constructor descriptors are part of the JNI contract

C++ currently resolves DTO constructors by class name and exact JNI descriptor using
`FindClass` and `GetMethodID`. Consequently, changing a Java constructor's parameter count,
order, or type requires a coordinated update to the matching C++ descriptor and argument
order. The corresponding Kotlin adapter and `consumer-rules.pro` must also be reviewed.

Do not reorder existing DTO fields or constructor parameters as a cleanup. Do not repurpose a
field to mean something different. Existing DTOs are internal, but their Java/C++ coupling is
still a real binary contract inside the built library.

### 3.3 Versioning and compatible evolution

The Java and native implementations ship together in one AAR; this is not a separately
versioned network protocol. Therefore, do not add a redundant version integer to every small
DTO. Versioning is expressed by the library release and the reviewed DTO schema.

For an extensible aggregate transport introduced later, an explicit schema version may be
added when it provides a concrete compatibility benefit. It must be validated before decoding;
unknown required schema versions fail closed. Optional additive fields may be introduced only
when the JNI constructor/descriptor and all consumers are updated in the same change.

Stable identifiers must never be derived from C++ enum ordinals or declaration positions.
Prefer explicit symbolic identifiers at the boundary. When a future operation needs a new
error-code identifier, append a new numeric code; never renumber or reuse an assigned value.

### 3.4 Collection invariants

- Preserve the source order when the underlying TagLib collection has meaningful order.
- Preserve duplicate values when the source type permits duplicates.
- Do not infer ordering guarantees for map-like TagLib types unless their API explicitly
  guarantees them.
- Validate related array lengths before consuming them. The current key/value snapshot DTOs
  correctly require matching outer lengths.
- Reject null array elements where the represented TagLib value cannot be null.
- Apply count, byte-size, and nesting checks before allocating or recursively converting
  transport collections. Exact per-family ceilings belong to phase 4.6.5.

## 4. TagLib 2.3.2 value representation

The following mapping is the default transport vocabulary. A future family may use a more
specific DTO when that produces a smaller or safer representation, but it must preserve the
same value semantics.

| TagLib type | JNI / Java representation | Required semantics |
|---|---|---|
| `ByteVector` | `byte[]` | Exact bytes; never decode as text unless the field contract explicitly says so. |
| `String` | `java.lang.String` | Explicit UTF-8 conversion at the native boundary; preserve Unicode and reject malformed input rather than silently replacing it. |
| `StringList` | `String[]` | Preserve element order and duplicates; do not join values into one delimited string. |
| `ByteVectorList` | `byte[][]` | Preserve each element's exact bytes and list order. |
| `Variant` | Explicit discriminated transport value | Preserve the exact TagLib variant type; do not use `Object.toString()` or lossy coercion. |
| `VariantList` | Array/list of discriminated variant values | Preserve order and recursively enforce the nesting budget. |
| `VariantMap` | Explicit key/value entry collection | Preserve each key/value pair and each value's variant type; do not flatten to strings. |
| TagLib enums | Stable symbolic identifier, normally `String` | Never expose or persist C++ ordinal values. Preserve unknown identifiers for diagnosis or fail closed for operations that require a known value. |
| Lists of enums | Array of stable symbolic identifiers | Preserve order where the source collection is ordered. |

### 4.1 `ByteVector`

`ByteVector` is binary data, not a string. The transport is a detached `byte[]` containing the
exact byte sequence and length, including embedded zero bytes. No terminator is appended.
The conversion must check that the byte count fits JNI's `jsize` and the applicable resource
budget before allocating the Java array.

Large payloads must not be copied repeatedly through intermediate vectors and arrays. The
implementation should build the final bounded transfer buffer once where practical. A chunked
or descriptor-backed transfer is a separate design choice for payloads that cannot safely fit
a single bounded JNI array; it must not be introduced automatically for every byte field.

### 4.2 `String` and `StringList`

TagLib strings must be converted using an explicit encoding policy, not locale-dependent
conversion. The existing native bridge uses validated UTF-8/UTF-16 conversion helpers; future
code must reuse that policy rather than pass arbitrary UTF-8 bytes to `NewStringUTF`, which
expects Modified UTF-8.

`StringList` is a list, not a scalar string. Transport it as one Java string per value. Do not
join/split with a delimiter because values may contain that delimiter and duplicates/order are
meaningful.

### 4.3 `Variant` discriminated value

TagLib 2.3.2 `Variant::Type` contains exactly these alternatives, in its current source:

1. `Void`
2. `Bool`
3. `Int`
4. `UInt`
5. `LongLong`
6. `ULongLong`
7. `Double`
8. `String`
9. `StringList`
10. `ByteVector`
11. `ByteVectorList`
12. `VariantList`
13. `VariantMap`

The transport must carry a stable type identifier separately from its payload. The payload
must be interpreted only according to that identifier. `Void` is an explicit empty variant;
it must not be confused with a missing field or a null Java reference.

Recommended scalar payloads are `boolean`, `int`, `long`, and `double` for their corresponding
TagLib alternatives. `UInt` must preserve its full unsigned 32-bit bit pattern. `ULongLong`
must preserve all 64 bits: a Java `long` may carry the raw bit pattern, but Kotlin must convert
it using unsigned semantics (or an equally lossless representation) and must never treat a
negative signed value as a negative TagLib value. Decimal-string conversion is an acceptable
alternative only if it is exact and validated; floating-point conversion is not.

Nested `StringList`, `ByteVector`, `ByteVectorList`, `VariantList`, and `VariantMap` values
must retain their exact type and structure. Recursive conversion must be bounded by the
resource policy established in phase 4.6.5. Do not recursively construct an unbounded JNI
object graph.

### 4.4 `VariantMap`

Represent a map as explicit entries (key plus discriminated value), or as a dedicated DTO with
parallel key/value arrays whose lengths are validated. Do not convert values to strings and do
not assume a semantic iteration order unless the TagLib map contract guarantees one. Duplicate
keys must be rejected if the chosen transport representation cannot represent them
unambiguously; otherwise preserve the source map's actual semantics.

### 4.5 Enums and unknown values

Native enum ordinals are implementation details and may change when upstream declarations
change. Use stable symbolic names or explicitly assigned transport identifiers. Kotlin must
not use an unsafe ordinal cast. A known public enum may be created only after a successful
identifier match. If a future value is unknown, preserve its raw identifier in a format-specific
raw field when the public model supports it, or fail closed with a clear internal conversion
error; never silently map it to the first enum entry.

## 5. Detached snapshots and native handle ownership

### 5.1 Default: detached snapshots

Prefer one operation that returns a complete, bounded snapshot over many JNI calls for trivial
individual getters. The existing common-tag snapshot and format-info snapshot are examples.
A snapshot must own all data needed after the JNI call returns and must not retain references
to a TagLib object, native buffer, or session lock.

The snapshot should represent one coherent observation under the session mutex. It must not
combine values read from different session states unless the API explicitly documents that
behavior.

### 5.2 Existing session handle

The current bridge returns a positive opaque `jlong` session identifier. C++ stores the actual
`std::shared_ptr<NativeSession>` in a registry keyed by that identifier. Kotlin stores and passes
the identifier but cannot interpret it. This is the required pattern for session ownership:

- handle values are identifiers, not pointer casts;
- the registry owns the session while it is registered;
- each operation acquires a shared session reference before using it;
- the session mutex serializes operations on that session;
- `close()` removes the registry entry and closes resources under the session lock;
- invalid or closed handles fail deterministically.

Do not expose `NativeSession*`, `TagLib::File*`, or an address encoded in a `Long`.

### 5.3 Additional native object handles

A separate object handle is justified only when a future API needs a native object to survive
across multiple calls and cannot reasonably use a detached snapshot or one bounded operation.
Before adding one, document why the object cannot be detached, its owner, close semantics,
threading rules, and failure cleanup.

If required, the handle must be an opaque registry token associated with its owning session
and expected object kind. It must not be a raw pointer. Lookup must validate token existence,
session ownership, object kind, and closed state. Releasing the session must invalidate all
child handles. A monotonically allocated token or generation-checked registry entry must avoid
accidental reuse that could make a stale handle refer to a different object.

## 6. JNI operation shape and efficiency

### 6.1 Operation-level methods

Prefer methods that correspond to meaningful API operations:

- read a bounded snapshot;
- extract one indexed binary payload;
- apply one validated mutation or one coherent batch;
- perform one explicit lifecycle transition;
- return one structured operation result.

Do not create a JNI method for every trivial field getter when the values can be returned in
one coherent snapshot. Conversely, do not create an enormous universal DTO that forces every
format to allocate and populate unrelated fields.

### 6.2 Input validation

Validation is layered, not duplicated without purpose:

1. Kotlin validates consumer-facing semantics, collection sizes, text, and public resource
   policy before conversion.
2. The adapter snapshots mutable input collections before crossing the bridge.
3. JNI validates nullability, array relationships, numeric ranges, `jsize` conversions, and
   all assumptions required to safely construct native values.
4. C++ validates format-specific constraints and TagLib preconditions before mutation.

Native validation is mandatory even when Kotlin has already validated the same public input:
JNI is a trust boundary and must not assume every value is well-formed or representable.

### 6.3 Array and local-reference discipline

- Check every `FindClass`, `GetMethodID`, `NewObject`, `NewString`, array allocation, and array
  element operation for failure and a pending JVM exception.
- Check vector/collection sizes against both the applicable resource budget and `jsize` before
  conversion.
- Delete local references in loops and on every early-return path.
- Do not continue ordinary JNI calls while an exception is pending.
- Do not overwrite an existing JVM exception with a second translated error.
- Keep local-reference usage bounded for large collections; use scoped helpers or bounded
  batches when appropriate.

### 6.4 Binary transfer

A single `byte[]` is appropriate only when the applicable byte budget and JNI array limit are
satisfied. The native side must reject over-limit payloads before allocating the Java array.
The Kotlin public model must defensively copy data when it exposes a mutable `ByteArray`.

A future streaming/chunked transfer must define chunk ordering, total length, cancellation
points, partial-failure behavior, and ownership explicitly. It must not expose a native pointer
or depend on a Java object remaining pinned across calls.

## 7. Error protocol

### 7.1 Stable internal classification

The current `NativeErrorCode` values 1 through 17 are assigned and must not be renumbered,
reused, or have their meanings changed. They classify failures; they are not public exception
class names.

| Value | Identifier | Meaning |
|---:|---|---|
| 1 | `INVALID_ARGUMENT` | Invalid native operation argument or configuration. |
| 2 | `SOURCE_OPEN_FAILED` | Source descriptor or source resource could not be opened. |
| 3 | `SOURCE_PERMISSION_DENIED` | Source or destination access was denied. |
| 4 | `UNSUPPORTED_FORMAT` | No admitted parser supports the source format. |
| 5 | `INVALID_FILE` | Recognized or selected media structure is invalid. |
| 6 | `READ_FAILED` | Source read or positioning operation failed. |
| 7 | `READ_ONLY` | The requested mutation/publication path is not writable. |
| 8 | `WRITE_FAILED` | A write or publication operation failed. |
| 9 | `NO_SPACE` | The operating system reported insufficient storage. |
| 10 | `SAVE_REJECTED` | TagLib rejected the save operation without a more specific I/O error. |
| 11 | `SESSION_CLOSED` | The opaque session handle is no longer registered/open. |
| 12 | `NATIVE_EXCEPTION` | An unexpected standard C++ exception was caught. |
| 13 | `NATIVE_UNKNOWN` | An unexpected non-standard native exception was caught. |
| 14 | `RESOURCE_LIMIT` | A configured or absolute resource ceiling was exceeded. |
| 15 | `SOURCE_CHANGED` | The source changed during an operation. |
| 16 | `PARSER_INCOMPLETE` | Parsing or decompression could not establish complete valid data. |
| 17 | `CLEANUP_FAILED` | A required native resource cleanup operation failed. |

Use the most specific existing code whose semantics match the failure. In particular:

- invalid caller/native input: `INVALID_ARGUMENT`;
- configured or absolute resource ceiling: `RESOURCE_LIMIT`, including the stable resource
  name and measured values where available;
- malformed, truncated, or structurally invalid media: `INVALID_FILE` or
  `PARSER_INCOMPLETE`, according to the actual detection;
- valid but unsupported operation for a particular format: do not misreport it as an invalid
  file or unsupported container. A dedicated operation-not-supported code may be appended
  only when a real operation is implemented and the existing catalog cannot represent it;
- unexpected C++ exceptions: `NATIVE_EXCEPTION` or `NATIVE_UNKNOWN`.

A future code must be appended with a documented stable meaning and mapped by
`NativeExceptionMapper`. Unknown numeric codes must fall back to a generic `TagLibException`
without losing the original internal exception as the cause.

### 7.2 Structured exception payload

`NativeTagLibException` currently transports:

- stable numeric `code`;
- stable operation identifier;
- diagnostic message;
- POSIX `errno` when applicable;
- resource name when applicable;
- measured actual and maximum values (`-1` means unavailable);
- whether a failed content publication may have modified its destination.

Keep machine-readable classification in fields, never parse the message to determine behavior.
Messages are diagnostic and may evolve. Preserve the native exception as the Kotlin public
exception's `cause`.

### 7.3 Error translation rules

- `NativeExceptionMapper` is the single conversion point from internal native errors to public
  Kotlin exceptions or standard argument/state exceptions.
- Preserve the operation identifier and original cause for diagnosis.
- Preserve `OutOfMemoryError` as a fatal allocation failure; do not wrap it as an ordinary
  metadata error.
- Preserve cancellation exceptions raised in Kotlin; do not translate them into native
  failures.
- Do not classify every permission-related `errno` as a recoverable Android permission flow.
  Only use a recovery-specific public exception when the platform provides the required
  recovery object.
- A partial content publication must preserve the destination-may-be-modified state.

### 7.4 JNI exception precedence

If `JNIEnv` already has a pending Java exception, native code must not replace it with a
`NativeTagLibException`. It must stop ordinary JNI work, release native resources through RAII,
and return the JNI failure sentinel. If creating the structured exception itself fails because
of JVM allocation failure, preserve the pending JVM exception or raise `OutOfMemoryError` only
when no exception is already pending.

## 8. Multi-stage operations and cleanup

A multi-stage operation must have one explicit owner for every resource at every stage. The
ownership transfer must be documented at the point where it occurs.

Required sequence:

1. Validate inputs before acquiring or mutating native state.
2. Acquire the session from the registry and then its mutex using the established lock order.
3. Create temporary native objects and buffers under RAII.
4. Perform bounded parsing or mutation; record the first failure without discarding it during
   cleanup.
5. Construct a detached result only after the operation reaches a valid result state.
6. If JNI object construction fails, destroy temporary native state and do not publish a
   partially initialized handle or result.
7. Transfer ownership only after all construction and validation succeeds.
8. On failure, release all operation-local resources and leave the session in its documented
   pre-operation or explicitly failed state.

For mutations, distinguish in-memory mutation from persistence and publication. Do not imply
that a successful mutation result means `save()` or destination publication has completed.
Use the existing explicit Working Copy, `save()`, and publication lifecycle.

If a future operation requires a persistent intermediate native object, it must use the opaque
registry-handle rules in section 5.3 and provide deterministic close/invalidation behavior.

## 9. Resource and nesting boundaries

Every new transport family must identify its allocation dimensions before implementation:
number of records, bytes per record, cumulative bytes, nesting depth, and total nested elements
where relevant. Checks must occur before large allocations or recursive conversion whenever
possible.

This phase defines the transport shape but does not assign numeric ceilings. Phase 4.6.5 owns
the per-family security policy and mapping to the existing `ResourceLimits` model. Existing
source, metadata, text, artwork, container, compression, and scan budgets remain authoritative
for their current scopes; a new family must not assume that an unrelated budget automatically
covers its allocations.

## 10. Integration checklist for each future metadata family

Before implementation is considered complete, review all applicable items:

- [ ] Public Kotlin model and operation have documented nullability, mutability, ordering, and
      partial-support semantics.
- [ ] Kotlin adapter is the only caller of the Java bridge and performs defensive input
      snapshotting and public-model conversion.
- [ ] Java DTO is package-private, focused, immutable, and validates its internal invariants.
- [ ] DTO constructor descriptor and argument order match the C++ `GetMethodID` and `NewObject`
      call exactly.
- [ ] C++ owns all TagLib objects and returns detached data only.
- [ ] Strings use the explicit UTF-8/UTF-16 conversion helpers; binary data remains binary.
- [ ] Variant alternatives and enum identifiers preserve their exact type/value semantics.
- [ ] Collection lengths, JNI array limits, resource budgets, and nesting depth are checked
      before allocation or traversal.
- [ ] JNI local references and pending exceptions are handled on every path.
- [ ] Native exceptions are caught at the exported boundary and mapped through the stable
      error catalog.
- [ ] Partial construction and every multi-stage failure path release resources through RAII.
- [ ] No raw pointer, TagLib object, or unowned native address crosses into Kotlin.
- [ ] `consumer-rules.pro` retains every Java class/member accessed reflectively by JNI.
- [ ] `docs/architecture/FILES.md` and the relevant capability/format documentation are updated.
- [ ] Static JNI descriptor checks and focused tests cover the new conversion path.

## 11. Decisions fixed by this phase

1. Kotlin remains the only public API layer.
2. Java remains an internal, package-private JNI contract.
3. DTOs are explicit detached transport records; Java serialization and generic `Object`
   payloads are not used.
4. Constructor descriptors are treated as coupled JNI ABI and updated atomically with C++.
5. Binary data uses exact `byte[]` payloads only within checked limits; text uses explicit
   encoding conversion.
6. `StringList` and all list-like values preserve their element boundaries; no delimiter-based
   flattening is permitted.
7. `Variant` is transported with a stable discriminator and lossless payload, including the
   full unsigned range of `UInt` and `ULongLong`.
8. Native enum ordinals are never transport identifiers.
9. Detached snapshots are preferred; native handles identify registry-owned resources and are
   never pointer casts.
10. Errors are structured and code-based; existing numeric codes remain stable.
11. Multi-stage operations use explicit ownership transfer and RAII rollback.
12. Per-family resource ceilings are defined in phase 4.6.5, not guessed in this design phase.

## 12. Explicitly deferred work

- Per-family byte, item-count, and nesting ceilings: phase 4.6.5.
- Public API naming and compatibility freeze: phase 4.6.6 and later API review.
- Concrete DTOs and JNI methods for ID3 frames, APE items, ASF attributes, MP4 items, chapters,
  attachments, container chunks, and raw metadata: their respective implementation phases.
- Runtime and adversarial verification of each concrete transport: the corresponding test
  phases and the comprehensive validation campaign.

No implementation claim is made for transport types or operations that do not yet exist in the
repository.
