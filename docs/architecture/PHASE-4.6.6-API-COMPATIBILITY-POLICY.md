# Phase 4.6.6 — Kotlin API Conventions and Compatibility Policy

## 1. Purpose and scope

This document defines the public Kotlin API conventions and the compatibility
rules to apply while TagLib-Android grows its metadata coverage. It records the
public surface present in the phase 4.6.5 baseline and classifies every public
Kotlin declaration found in that baseline.

The policy covers:

- package and naming conventions;
- immutable read snapshots and future editing inputs;
- null, empty collection, and index semantics;
- partial metadata-write results and the separate save/publication stages;
- enum evolution and unknown native identifiers;
- experimental API lifecycle;
- source and JVM binary compatibility;
- the current public API inventory and known compatibility gaps.

This is a design and documentation phase. It does not change Kotlin, JNI, C++,
Gradle, CI, publication configuration, or the confirmed toolchain. The current
API is not declared frozen, published, or binary-compatible with any released
artifact by this document.

## 2. Public package, naming, and visibility

### 2.1 Package boundary

The public Kotlin API uses the `io.github.jub0h.taglib.android` namespace and
keeps only the library façade, session, open configuration, and exception types
in the root package:

- `io.github.jub0h.taglib.android`: `TagLib`, `TagSession`, `OpenOptions`, and
  the `TagLibException` hierarchy.
- `io.github.jub0h.taglib.android.core`: common audio properties, format and
  capability descriptors, tag interfaces/snapshots, complex values, and
  resource-budget groups.
- `io.github.jub0h.taglib.android.artwork`: artwork inputs, snapshots, picture
  types, and format-specific artwork details.
- `io.github.jub0h.taglib.android.publication`: write, transaction, and
  publication result/configuration models.
- Format packages: `ape`, `asf`, `flac`, `id3.v1`, `id3.v2`, `matroska`,
  `mp4`, `mpeg`, `ogg`, `riff`, `simpleformats`, and `tracker`.

Every Kotlin source package must match its directory below
`lib/src/main/kotlin/io/github/jub0h/taglib/android/`. A type belonging to a
format or API domain must remain in that domain package; do not move it back to
the root package merely to avoid adding an explicit import.

Kotlin implementation code is organized by responsibility. The
`NativeSessionAdapter` and `NativeExceptionMapper` remain in
`io.github.jub0h.taglib.android.internal` because they directly use package-private
Java bridge and transport DTO declarations in that exact package. Standalone
Kotlin JNI codecs use `io.github.jub0h.taglib.android.internal.jni`, and
publication implementations use
`io.github.jub0h.taglib.android.internal.publication`. This package boundary is
intentional: Java package-private access does not extend to Kotlin subpackages.
Do not widen Java visibility or change JNI class names to avoid this constraint.
Implementation classes, transport DTOs, JNI declarations, native handles,
resource managers, and platform adapters must not become public API merely to
simplify internal calls.

The Kotlin API is the consumer-facing contract. Java interoperability is
supported through the JVM declarations generated from it, but implementation
classes and JNI transport representations are not part of that contract.
The package regrouping is an intentional pre-publication API organization
change; consumers of earlier snapshots must update imports to the domain
packages above. The project has not declared a released binary-compatibility
baseline.

### 2.2 Naming conventions

Use the existing vocabulary consistently:

| Kind | Convention | Existing examples |
|---|---|---|
| Library entry point | Descriptive singleton/object name | `TagLib` |
| Open resource/session | Domain noun | `TagSession` |
| Read-only snapshot | Domain name or `Info`/`Properties` suffix | `AudioProperties`, `AudioFormatInfo`, `ArtworkInfo` |
| Operation outcome | `Result` suffix | `TagWriteResult`, `TagPublicationResult` |
| Immutable configuration | `Options` or `Limits` suffix | `OpenOptions`, `ResourceLimits` |
| Named finite identifier | Enum with descriptive type name | `AudioFormat`, `PictureType`, `PublishMode` |
| Library exception | `TagLib` prefix and exception category | `TagLibReadException` |

Names must describe the public concept rather than mirror a TagLib C++ class,
header, or internal JNI DTO. Do not expose TagLib-owned objects or native
pointers as public Kotlin values.

### 2.3 Visibility rules

- Public declarations are intentional API and must be included in the public
  inventory and compatibility review.
- `internal`, `private`, and native implementation declarations are not public
  Kotlin API. Their JVM visibility must still be checked when they expose
  implementation-only constructors or members to Java bytecode consumers.
- Do not widen visibility to solve an internal package-boundary problem.
- Do not treat the presence of a public enum constant, format name, or
  capability identifier as proof that the corresponding parser or operation is
  implemented. Runtime `AudioFormatInfo` capability sets remain authoritative.

## 3. Immutable snapshots and editing inputs

### 3.1 Read models are detached snapshots

Public read models must describe values detached from TagLib object lifetimes.
They must not retain a live TagLib `File`, `Tag`, `PropertyMap`, frame, stream,
JNI local reference, or opaque native handle.

The current API follows this rule for its exposed metadata:

- `AudioProperties`, `AudioFormatInfo`, and `ArtworkInfo` are value snapshots.
- `AudioFormatInfo` copies capability and tag-type sets and exposes them as
  unmodifiable sets.
- `TagSession.properties()` returns an unmodifiable map whose value lists are
  also unmodifiable snapshots.
- `TagSession.unsupportedData` and `TagSession.artwork()` return detached,
  unmodifiable lists.
- `EmbeddedPicture` copies its byte array on construction and on every read
  of `data`.
- `TagWriteResult` copies its map, nested lists, and removal list before
  exposing unmodifiable collections.

Future collection-bearing snapshots must copy both the outer collection and
mutable nested values. Kotlin `val` alone does not make an array or collection
immutable. Byte arrays must use defensive copies at every public ownership
boundary unless a separately reviewed streaming API explicitly defines
ownership transfer.

### 3.2 Read snapshots and edit inputs are different concepts

A read snapshot describes what the parser observed. An editing input describes
what the caller intends to change. Future metadata families should use separate
input models when their validation, ownership, or mutation semantics differ
from the read representation.

An editing input must:

1. contain only caller-owned values, not live TagLib objects;
2. define required, optional, and clearable fields explicitly;
3. validate nullability, lengths, identifiers, indices, and aggregate budgets
   before JNI allocation or native mutation;
4. preserve unknown data unless the operation explicitly requests its removal;
5. document whether it replaces a complete object, replaces selected fields,
   merges, or removes data; and
6. return a result that distinguishes accepted, rejected, and unhandled values
   where partial application is possible.

Do not introduce builders by default. Add a builder only when the model has
meaningful staged construction or validation that cannot be expressed clearly
through a constructor or factory. Existing public models are not retroactively
redesigned by this policy.

### 3.3 Existing constructor shapes matter

Public constructors are part of the API. For data classes, the primary
constructor also defines the generated `copy()` and `componentN()` surface.
Appending a defaulted parameter can preserve many Kotlin call sites while still
changing JVM constructor and generated method signatures. `@JvmOverloads`
creates additional Java-callable constructor or method overloads; those
signatures must be reviewed as part of every change.

The phase 4.4.5 migration note records an accepted pre-freeze change to
`ResourceLimits`: its grouped budget parameters were appended with defaults,
but the generated `copy()` and `componentN()` signatures changed. This is a
known example of source compatibility not implying binary compatibility.

## 4. Null, empty collections, and indices

### 4.1 Null means only the absence defined by that API

Do not use null as a generic synonym for empty, default, unsupported, invalid,
or failed. Each nullable property or parameter must document its own meaning.
Current examples are:

| API value | Current meaning of `null` |
|---|---|
| `AudioProperties` measurements | The parser did not provide a valid measurement. |
| `ArtworkInfo` MIME type, description, dimensions, and related optional metadata | The corresponding value is unavailable. |
| `AudioFormatInfo.mimeType` | The parser did not provide a MIME type. |
| `ResourceLimits.maxFileSizeBytes` | Disable only the source-size ceiling; other resource checks remain active. |
| `OpenOptions` constructor `resourceLimits` argument | Resolve limits from the selected `ResourceProfile`; the resulting property is non-null. |
| `AudioTag` convenience properties | Reading may report absence; assigning null clears that specific common property. |
| `TagSession.year` and `TagSession.track` | Reading may report absence or a value that cannot be represented by the numeric convenience property; assigning null clears the mapped property. |

A nullable read result must not silently collapse parse errors, resource-limit
failures, or malformed input into absence. Those conditions use the documented
exception path.

For non-null Kotlin parameters and collection elements, null is invalid. The
current `setProperties()` path independently rejects null keys, value lists,
and values at the Kotlin/JNI boundary.

### 4.2 Empty string and empty collections are not interchangeable with null

An empty string is not automatically absence. Do not normalize it to null
unless the specific metadata operation defines that behavior.

Empty maps and lists must be specified per operation; there is no library-wide
rule that an empty collection always means clear, no-op, or unsupported.
Current behavior includes:

- `AudioTag.setProperties()` is a complete common-property replacement, not a
  partial patch. An empty map therefore represents an empty replacement input;
  omitted common properties may be cleared according to the active format's
  `PropertyMap` behavior.
- An empty value list is accepted by the current Kotlin/JNI input conversion.
  Its exact resulting representation is governed by TagLib's `PropertyMap`
  implementation; callers must not assume it is equivalent to a null value or
  to an empty string.
- `removeUnsupportedProperties(emptySet())` is a no-op.
- `artwork()` returns an empty list when no embedded pictures are present.
- `TagLib.requestWritePermission()` rejects an empty URI list.

Future APIs must state empty-input behavior in their KDoc and tests. In
particular, a mutation API must make the distinction between no-op, clear-all,
clear-one, and replace-with-empty explicit.

### 4.3 Index conventions

All public collection indices are zero-based unless an API explicitly states
otherwise. `TagSession.artwork()` returns an ordered snapshot; the `index`
accepted by `getArtwork(index)` refers to that order.

For the current `getArtwork()` API:

- a negative index is rejected with `IllegalArgumentException`;
- an index outside the available picture range is rejected with
  `IndexOutOfBoundsException`;
- the returned image bytes are detached from native storage.

Future index-based APIs must document index origin, ordering, and both negative
and out-of-range behavior. They must not silently clamp, wrap, or reinterpret
an invalid index.

## 5. Metadata mutation and result contracts

### 5.1 `setProperties()` is a replacement operation

`AudioTag.setProperties(properties)` follows TagLib `PropertyMap` replacement
semantics. It is not a partial update. Callers should provide the complete set
of common properties they intend to retain; omitted common fields may be
cleared by the active format implementation.

Unsupported metadata is separate from common textual properties. A call to
`setProperties()` does not implicitly remove entries reported by
`unsupportedData`. Removal requires the explicit
`removeUnsupportedProperties(keys)` operation, and the current implementation
accepts only identifiers present in the current unsupported-data snapshot.

Future merge or selective-update operations must use distinct, explicit names
and semantics. They must not silently change the meaning of this existing
replacement method.

### 5.2 Partial application is reported, not hidden

`TagWriteResult` reports common properties that TagLib did not handle through
`unhandledProperties`. `isComplete` means only that this map is empty. It does
not mean the Working Copy has been saved or that the original destination has
been published.

The current `TagSession.setProperties()` implementation constructs the result
with the unhandled map and an empty `removedUnsupportedProperties` list. The
latter field is retained as part of the public result model; explicit
unsupported-property removal remains a separate `Unit`-returning operation in
the current API.

A future mutation result must not claim complete success when values were
silently dropped or transformed outside its documented contract. If partial
application is possible, the result must identify the unhandled or rejected
values sufficiently for the caller to decide what to do.

### 5.3 Mutation, save, and publication are separate stages

The current lifecycle is intentionally split:

1. `setProperties()` changes the in-memory TagLib tag associated with the
   private Working Copy and returns `TagWriteResult`.
2. `save()` persists the pending changes to the private Working Copy and
   reparses/verifies the saved bytes. It does not modify the original
   destination.
3. `publish()` writes the saved Working Copy to the original destination and
   returns `TagPublicationResult` when publication succeeds. Publication
   failures use `TagLibPublishException` and its structured fields/reason.

Do not conflate these stages in future APIs or result types. A successful
metadata mutation is not a successful save; a successful save is not a
successful publication. `TagPublicationResult` describes a completed
publication, while failures are represented by exceptions.

## 6. Enums and unknown native values

### 6.1 Enum identifiers are compatibility-sensitive

For public enums:

- do not rename or remove an existing published constant;
- do not reorder existing constants;
- append new constants only;
- do not use `ordinal` as a JNI or persisted identifier;
- do not infer parser support or end-to-end operation availability from enum
  membership alone; and
- document whether the enum describes a planned vocabulary, detected source
  data, or an operation actually available in the current session.

The current `AudioCapability` declaration explicitly preserves the original
first ten identifiers and ordinals, with granular identifiers appended. This
is a compatibility precaution, not permission to use ordinals as transport.

### 6.2 Unknown values must remain distinguishable

A future-facing API must not coerce an unknown native identifier to an
unrelated known value, discard its raw representation, or fail merely because
a newer TagLib version introduced a value that an older Kotlin enum does not
recognize, when the value can be preserved safely.

The preferred contract for extensible native vocabularies is a recognized
value plus the original raw identifier, or an explicit unknown case carrying
that raw identifier. The concrete public wrapper must be selected when the
first affected metadata family is designed; this phase does not add a generic
wrapper prematurely.

JNI transport must use stable symbolic identifiers or explicitly versioned
numeric identifiers with an unknown-value path. Enum ordinals are never a
transport contract.

### 6.3 Current implementation status and known gap

The current code transports format, capability, and tag-type names as strings,
then converts them with `AudioFormat.valueOf()`, `AudioCapability.valueOf()`,
and `AudioTagType.valueOf()` in `NativeSessionAdapter`. An unrecognized name
therefore currently fails conversion instead of being retained as an unknown
raw value. `AudioTagType` has an `UNKNOWN` constant, but the current `valueOf()`
path does not automatically map an unrecognized string to it. `AudioFormat`
and `AudioCapability` do not currently declare an `UNKNOWN` constant.

`PictureType` is more tolerant: `fromNative()` maps unrecognized picture names
to `PictureType.UNKNOWN`, while `ArtworkInfo.nativeType` retains the original
native string. This is the existing pattern to preserve and generalize where
appropriate.

The forward-compatible enum conversion gap for `AudioFormat`,
`AudioCapability`, and `AudioTagType` is recorded for a future implementation
phase. It is not changed by this documentation-only phase.

## 7. Experimental API policy

No public `@RequiresOptIn`/experimental annotation policy is currently present
in the inspected Kotlin API. Existing public declarations are not
retroactively marked experimental by this phase.

When a future API family is not ready for a stable compatibility commitment,
it should be explicitly experimental before being exposed to consumers. The
policy is:

1. use Kotlin's opt-in mechanism with a clearly named experimental marker;
2. scope the marker to the smallest coherent API family rather than the whole
   library;
3. document the reason for experimentation, known limitations, and expected
   compatibility risks;
4. require consumer opt-in at compile time;
5. keep experimental and stable APIs distinguishable in KDoc and release notes;
6. promote the API only after behavior, error semantics, resource limits,
   unknown-value handling, and adequate tests are documented and reviewed; and
7. do not silently remove the marker or change the API incompatibly during
   promotion without documenting the migration.

Experimental status is not a substitute for resource safety, validation, or
correctness. It does not permit unsafe native ownership or undocumented data
loss.

## 8. Deprecation and source/binary compatibility

### 8.1 Compatibility dimensions

Every public API change must be reviewed separately for:

- Kotlin source compatibility;
- Java source compatibility;
- JVM binary compatibility;
- behavioral compatibility, including exceptions and mutation semantics;
- serialized or persisted representation compatibility, if applicable; and
- JNI/native transport compatibility.

A change can preserve one dimension while breaking another. Default Kotlin
arguments do not automatically preserve Java overloads or JVM binary
signatures.

### 8.2 High-risk declaration categories

The following changes require explicit compatibility review:

| Declaration | Compatibility risk |
|---|---|
| Public constructor | Changing parameter order/types or removing overloads breaks source and/or JVM callers. |
| `@JvmOverloads` constructor or method | Changing defaulted trailing parameters can change generated Java overloads. |
| Public data class | Constructor changes also affect generated `copy()`, `componentN()`, and JVM method signatures. |
| Public interface (`AudioTag`) | Adding an abstract member can break third-party implementations and their binaries. Prefer a separate capability interface or another compatible design when appropriate. |
| Public enum | Renaming/removing constants breaks callers; reordering changes ordinals and is prohibited even though ordinals are not transport identifiers. |
| Public exception hierarchy | Changing superclass, constructor shape, or exposed structured fields can break catch logic and binary callers. |
| Public property | Changing type, mutability, getter/setter shape, or JVM accessor names can break callers. |
| `@JvmStatic` / `@JvmField` | Removing or changing the annotation can change Java-visible static members. |

In particular, adding an abstract method to `AudioTag` is not a routine additive
change: consumers may implement this public interface. New optional behavior
should be considered for a separate interface, extension function, or another
compatible entry point before modifying `AudioTag`.

### 8.3 Deprecation lifecycle

When a public declaration must be superseded:

1. introduce and document the replacement where practical;
2. mark the old declaration deprecated with a useful message and a migration
   alternative;
3. provide a replacement annotation when a safe automatic rewrite exists;
4. retain the deprecated declaration throughout the documented compatibility
   window; and
5. remove it only in a release whose compatibility/versioning policy permits
   the break, with release notes describing the migration.

Do not deprecate or remove an API solely because an internal implementation
has changed. Keep compatibility adapters when their maintenance cost and
semantics remain acceptable.

### 8.4 Pre-1.0 and 1.0 compatibility gates

The inspected repository does not currently define a Maven publication setup,
artifact versioning contract, or automated public-API binary compatibility
checker. The project must not claim that a published ABI baseline or release
compatibility guarantee already exists.

Before the first 1.0 release, the project should:

- decide and document artifact/versioning policy;
- review and classify the complete public Kotlin/JVM API;
- establish a checked-in API baseline or equivalent binary compatibility
  mechanism;
- add the compatibility check to CI using a tool compatible with the
  confirmed AGP/Kotlin toolchain; and
- explicitly approve any intentional pre-1.0 API breaks and migration notes.

Before 1.0, the API may evolve, but breaking changes must still be deliberate,
reviewed, and documented. Once a 1.0 compatibility contract is declared,
source and binary breaking changes should require a major-version release;
compatible additions should preserve existing signatures and behavior.

No compatibility-checking dependency or publication plugin is introduced in
this phase. Tool selection must be verified against the actual toolchain when
that implementation task is scheduled. The confirmed toolchain must not be
changed to accommodate a checker.

## 9. Current public Kotlin API inventory

This inventory reflects the Kotlin declarations in the phase 4.6.5 baseline.
It classifies the complete public surface found in
`lib/src/main/kotlin/io/github/jub0h/taglib/android/`. Internal declarations
and private implementation details are intentionally excluded unless noted
for JVM visibility review.

### 9.1 Entry point and session

| Public type | Public members / contract | Classification |
|---|---|---|
| `TagLib` object | `open(File, OpenOptions)`, `open(Context, File, OpenOptions)`, `open(String, OpenOptions)`, `open(Context, String, OpenOptions)`, `open(Context, Uri, OpenOptions)`; each `open` has a default `OpenOptions` argument and is annotated with `@JvmStatic` and `@JvmOverloads`. Also `requestWritePermission(Context, List<Uri>)`. | Stable public surface for current functionality; signatures and generated overloads are compatibility-sensitive. |
| `TagSession` class | Public properties `isClosed`, `audioProperties`, `formatInfo`, `unsupportedData`, `title`, `artist`, `album`, `comment`, `genre`, `year`, `track`; public methods `properties()`, `setProperties(Map<String, List<String>>)`, `save()`, `publish()`, `publish(PublishMode)`, `artwork()`, `getArtwork(Int)`, `removeUnsupportedProperties(Set<String>)`, and `close()`. Implements `Closeable` and `AudioTag`. Constructor is Kotlin `internal`. | Stable public session contract; constructor and implementation-only JVM visibility require care. |
| `AudioTag` interface | `properties()`, `unsupportedData`, `setProperties(...)`, `removeUnsupportedProperties(...)`, and mutable convenience properties `title`, `artist`, `album`, `comment`, `genre`, `year`, `track`. | Public extension point; adding abstract members is high-risk. |

`TagLib.open()` produces read-only sessions for overloads without `Context` and
Working Copy-backed mutation/publication sessions for Context-backed overloads.
The overload-specific behavior is part of the current API contract.

### 9.2 Read models and artwork

| Public type | Public members / constructor | Classification |
|---|---|---|
| `AudioProperties` data class | Constructor properties `durationMillis`, `bitrateKbps`, `sampleRateHz`, `channels`; derived `durationSeconds`. | Stable immutable snapshot; generated data-class ABI applies. |
| `AudioFormatInfo` class | Public compatibility constructor `(AudioFormat, String?, Set<AudioCapability>, Set<AudioTagType>)`; properties `format`, `mimeType`, `capabilities`, `formatCapabilities`, `sessionCapabilities`, `presentTagTypes`. The six-argument primary constructor is private. | Stable snapshot; preserve the original four-argument constructor. |
| `AudioFormat` enum | `MPEG`, `FLAC`, `OGG_VORBIS`, `OGG_OPUS`, `OGG_FLAC`, `MP4`, `APE`, `ASF`, `WAV`, `AIFF`, `DSF`, `MPC`, `OGG_SPEEX`, `SHORTEN`, `TRUEAUDIO`, `WAVPACK`, `MOD`, `IT`, `S3M`, `XM`. | Public format vocabulary; membership does not imply current parser admission. |
| `AudioCapability` enum | `COMMON_TAG_READ`, `COMMON_TAG_WRITE`, `MULTI_VALUE_PROPERTIES`, `EMBEDDED_PICTURES_READ`, `EMBEDDED_PICTURES_WRITE`, `FORMAT_SPECIFIC_METADATA_READ`, `FORMAT_SPECIFIC_METADATA_WRITE`, `CHAPTERS_READ`, `CHAPTERS_WRITE`, `UNKNOWN_METADATA_PRESERVATION`, `COMMON_TAG_CREATE`, `ADVANCED_PROPERTIES_READ`, `ADVANCED_PROPERTIES_WRITE`, `EMBEDDED_PICTURES_CREATE`, `EMBEDDED_PICTURES_REPLACE`, `EMBEDDED_PICTURES_REMOVE`, `FORMAT_SPECIFIC_METADATA_CREATE`, `FORMAT_SPECIFIC_METADATA_REMOVE`, `ID3_FRAMES_READ`, `ID3_FRAMES_CREATE`, `ID3_FRAMES_WRITE`, `ID3_FRAMES_REMOVE`, `APE_ITEMS_READ`, `APE_ITEMS_CREATE`, `APE_ITEMS_WRITE`, `APE_ITEMS_REMOVE`, `ASF_ATTRIBUTES_READ`, `ASF_ATTRIBUTES_CREATE`, `ASF_ATTRIBUTES_WRITE`, `ASF_ATTRIBUTES_REMOVE`, `MP4_ITEMS_READ`, `MP4_ITEMS_CREATE`, `MP4_ITEMS_WRITE`, `MP4_ITEMS_REMOVE`, `CHAPTERS_CREATE`, `CHAPTERS_REMOVE`, `ATTACHMENTS_READ`, `ATTACHMENTS_CREATE`, `ATTACHMENTS_WRITE`, `ATTACHMENTS_REMOVE`, `CONTAINER_CHUNKS_READ`, `CONTAINER_CHUNKS_CREATE`, `CONTAINER_CHUNKS_WRITE`, `CONTAINER_CHUNKS_REMOVE`, `RAW_METADATA_READ`, `RAW_METADATA_WRITE`, `RAW_METADATA_REMOVE`, `RAW_METADATA_PRESERVATION`. | Public operation vocabulary; only values present in effective session capabilities may be treated as available. Existing first ten values and ordinals are preserved. |
| `AudioTagType` enum | `ID3V1`, `ID3V2`, `APE_V2`, `XIPH_COMMENT`, `MP4_ITEM_LIST`, `ASF_TAG`, `RIFF_INFO`, `AIFF_TAG`, `TRACKER_METADATA`, `UNKNOWN`. | Public detected-tag vocabulary; values describe detected tag families, not all possible format support. |
| `ArtworkInfo` data class | Constructor properties `index`, `sizeBytes`, `mimeType`, `description`, `type`, `nativeType`, `width`, `height`, `colorDepth`, `numberOfColors`. | Stable immutable snapshot; generated data-class ABI applies. |
| `PictureType` enum | `OTHER`, `FILE_ICON`, `OTHER_FILE_ICON`, `FRONT_COVER`, `BACK_COVER`, `LEAFLET`, `MEDIA`, `LEAD_ARTIST`, `ARTIST`, `CONDUCTOR`, `BAND`, `COMPOSER`, `LYRICIST`, `RECORDING_LOCATION`, `DURING_RECORDING`, `DURING_PERFORMANCE`, `VIDEO_CAPTURE`, `BRIGHT_COLORED_FISH`, `ILLUSTRATION`, `BAND_LOGO`, `PUBLISHER_LOGO`, `UNKNOWN`. | Public picture vocabulary with an unknown fallback; raw native identifier is available from `ArtworkInfo.nativeType`. |
| `EmbeddedPicture` class | Internal Kotlin constructor; public properties `info`, `data`, `sizeBytes`. `data` returns a defensive byte-array copy. | Public detached value; do not widen constructor visibility without review. |

### 9.3 Options and resource budgets

| Public type | Public members / constructor | Classification |
|---|---|---|
| `ResourceProfile` enum | `SAFE_DEFAULTS`, `RELAXED`. | Public policy selector. |
| `ResourceLimits` data class | Public `@JvmOverloads` constructor with `maxFileSizeBytes`, `maxSingleReadBytes`, `maxMetadataBytes`, `maxTextFieldBytes`, `maxTextFields`, `maxArtworkBytes`, `maxArtworkCount`, `maxTotalArtworkBytes`, `containerLimits`, `compressionLimits`, `scanLimits`. | Stable configuration model; constructor overloads and generated data-class ABI are sensitive. |
| `OpenOptions` class | Public `@JvmOverloads` constructor with `profile` and optional `resourceLimits`; public properties `profile`, `resourceLimits`; public static field `DEFAULT` via `@JvmField`. | Stable opening configuration; constructor overloads and static field are sensitive. |
| `ContainerLimits` data class | Public `@JvmOverloads` constructor/properties `maxContainerDepth`, `maxContainerItemsPerLevel`, `maxTotalContainerItems`. | Stable immutable budget group; generated data-class ABI applies. |
| `CompressionLimits` data class | Public `@JvmOverloads` constructor/properties `maxCompressedInputBytesPerFrame`, `maxExpandedBytesPerFrame`, `maxCompressionRatio`, `maxTotalCompressedInputBytes`, `maxTotalExpandedBytes`, `maxDecompressionOperations`. | Stable immutable budget group; generated data-class ABI applies. |
| `ScanLimits` data class | Public `@JvmOverloads` constructor/properties `maxScanBytes`, `maxScanReadOperations`, `maxScanSeekOperations`. | Stable immutable budget group; generated data-class ABI applies. |

The `ResourceLimits` constructor has five required leading parameters and six
trailing defaulted parameters. Its `@JvmOverloads` constructor therefore
exposes overloads for the full parameter list and for successively shorter
trailing-default suffixes. The three grouped budget classes and `OpenOptions`
also use `@JvmOverloads`; preserve their generated Java constructor shapes
when evolving them.

### 9.4 Write and publication results

| Public type | Public members / constructor | Classification |
|---|---|---|
| `TagWriteResult` class | Public constructor `(Map<String, List<String>>, List<String>)`; properties `unhandledProperties`, `removedUnsupportedProperties`, `isComplete`. | Stable result contract; collections are copied and unmodifiable. |
| `TagPublicationResult` data class | Constructor property `status`; nested `Status` enum; derived properties `isPublished`, `isAtomic`, `isVerified`, `isVerificationRequested`, `isDurabilityConfirmed`. | Stable publication result; generated data-class ABI and nested enum are sensitive. |
| `PublishMode` enum | `FAST`, `VERIFIED`. | Public content-URI publication mode. |

`TagPublicationResult.Status` currently contains:

- `PUBLISHED_DURABLE`
- `PUBLISHED_DURABILITY_UNCONFIRMED`
- `PUBLISHED_CONTENT_URI_DURABLE`
- `PUBLISHED_CONTENT_URI_DURABILITY_UNCONFIRMED`
- `PUBLISHED_CONTENT_URI_VERIFIED_DURABLE`
- `PUBLISHED_CONTENT_URI_VERIFIED_DURABILITY_UNCONFIRMED`
- `PUBLISHED_CONTENT_URI_VERIFICATION_UNAVAILABLE_DURABLE`
- `PUBLISHED_CONTENT_URI_VERIFICATION_UNAVAILABLE_DURABILITY_UNCONFIRMED`

### 9.5 Exception hierarchy

| Public type | Public constructor / members | Classification |
|---|---|---|
| `TagLibException` | `@JvmOverloads` constructor `(message, cause?)`; extends `IOException`. | Public base exception. |
| `TagLibSourceException` | `@JvmOverloads` constructor `(message, cause?)`; extends `TagLibException`. | Public extensible source-error category. |
| `TagLibPermissionException` | `@JvmOverloads` constructor `(message, cause?)`; extends `TagLibException`. | Public extensible permission-error category. |
| `TagLibUnsupportedFormatException` | `@JvmOverloads` constructor `(message, cause?)`; extends `TagLibException`. | Public format-error category. |
| `TagLibInvalidAudioFileException` | `@JvmOverloads` constructor `(message, cause?)`; extends `TagLibException`. | Public invalid-input category. |
| `TagLibReadException` | `@JvmOverloads` constructor `(message, cause?)`; extends `TagLibException`. | Public read-error category. |
| `TagLibResourceLimitException` | `@JvmOverloads` constructor `(resource, message, cause?, actualValue?, maximumValue?)`; properties `resource`, `actualValue`, `maximumValue`; extends `TagLibException`. | Public structured resource-error category; preserve constructor and nullable measurement semantics. |
| `TagLibSourceChangedException` | `@JvmOverloads` constructor `(message, cause?)`; extends `TagLibException`. | Public source-consistency category. |
| `TagLibCleanupException` | `@JvmOverloads` constructor `(message, cause?)`; extends `TagLibException`. | Public cleanup-error category. |
| `TagLibWritePermissionException` | `@JvmOverloads` constructor `(message, intentSender, cause?)`; property `intentSender`; extends `TagLibPermissionException`. | Public permission-recovery category. |
| `TagLibPublishException` | `@JvmOverloads` constructor `(message, destinationMayBeModified, cause?, reason = UNKNOWN)`; properties `destinationMayBeModified`, `reason`; nested `Reason` enum. | Public publication-error category; structured reason and inheritance are compatibility-sensitive. |

`TagLibPublishException.Reason` currently contains `UNKNOWN`,
`CONTENT_VERIFY_FAILED`, `CONTENT_VERIFICATION_UNAVAILABLE`, `PARTIAL_WRITE`,
`PROVIDER_REJECTED`, and `SOURCE_CHANGED`.

### 9.6 Generated and inherited JVM surface

The inventory above lists authored public Kotlin declarations. The following
compiler- or platform-derived members are also relevant to consumers and must
be included in ABI review:

- data classes expose generated `componentN()`, `copy(...)`, `equals()`,
  `hashCode()`, and `toString()` members;
- enums expose their Java enum constants and compiler-generated enum accessors;
- `@JvmOverloads` generates Java-callable overloads for the annotated
  constructors and `TagLib.open()` methods;
- `@JvmStatic` creates Java static entry points for the `TagLib` object methods;
- `@JvmField` exposes `OpenOptions.DEFAULT` as a Java field;
- `AudioTag` properties compile to JVM getter/setter methods, and
  `TagSession.close()` implements the inherited `Closeable.close()` contract;
- `@Throws` annotations affect the checked-exception declarations visible to
  Java callers, even though Kotlin does not enforce checked exceptions.

Internal Kotlin constructors on `TagSession` and `EmbeddedPicture` are not
supported consumer construction APIs. Their JVM-level visibility and
signatures must nevertheless be checked before changing implementation types,
because Java bytecode tooling may observe members that Kotlin source marks
`internal`.

### 9.7 Classification summary

Every authored public Kotlin type and member in the phase 4.6.5 source baseline
is classified above as one of:

- **current public contract** — intended for consumer use and subject to
  compatibility review;
- **public extension point** — consumer-implementable surface with additional
  compatibility risk (`AudioTag`);
- **public vocabulary** — enum identifiers whose membership does not by itself
  guarantee implementation (`AudioFormat`, `AudioCapability`, `AudioTagType`);
- **public result/configuration/snapshot model** — immutable values with
  constructor and collection semantics that must be preserved; or
- **internal construction detail** — Kotlin-internal constructors that are not
  supported consumer APIs but still require JVM visibility review.

No public Kotlin declaration found in the inspected package is intentionally
left unclassified. This inventory is a baseline, not a promise that all
TagLib 2.3.2 public C++ symbols are already exposed; upstream coverage is
tracked separately in the TagLib public API inventory and format capability
matrix.

## 10. Required review checklist for future API additions

Before a new public API is accepted, its review must answer all applicable
questions:

- [ ] Is the type in the supported public package, with a consumer-oriented
      name and intentional visibility?
- [ ] Is a read snapshot detached from TagLib/native lifetimes?
- [ ] Are arrays and nested collections defensively copied or otherwise given
      explicit ownership semantics?
- [ ] Is the edit input separate from the read model where their semantics
      differ?
- [ ] Are null, empty string, empty map/list, and clear semantics explicit?
- [ ] Are index origin, ordering, and invalid-index behavior explicit?
- [ ] Are unknown native identifiers preserved without enum-ordinal transport?
- [ ] Are partial writes and unhandled values represented explicitly?
- [ ] Are mutation, save, and publication outcomes kept distinct?
- [ ] Are resource budgets and validation applied before avoidable allocations
      and native mutation?
- [ ] Are Kotlin source, Java source, JVM ABI, behavioral, and JNI changes
      reviewed separately?
- [ ] Are constructor overloads, generated data-class methods, interface
      implementers, enum identifiers, and exception inheritance considered?
- [ ] Is experimental status applied when a family is not ready for a stable
      compatibility commitment?
- [ ] Are KDoc, migration notes, tests, and the public API inventory updated?

## 11. Explicit non-goals and follow-up gaps

This phase does not:

1. change the current `AudioFormat`, `AudioCapability`, or `AudioTagType`
   conversion to preserve unknown future identifiers;
2. introduce new generic unknown-value wrapper classes before a concrete
   metadata family requires them;
3. add experimental annotations to current APIs;
4. redesign `AudioTag`, `TagSession`, existing snapshot constructors, or
   `ResourceLimits`;
5. add an ABI validation plugin, Maven publication plugin, artifact version,
   or CI task;
6. declare a 1.0 release, a frozen API, or an existing published binary
   compatibility guarantee; or
7. alter the Gradle, AGP, Kotlin, JVM, SDK, NDK, CMake, or ABI configuration.

The next implementation work should address unknown enum transport as part of
the first affected metadata-family/API design and establish automated JVM API
compatibility validation before the 1.0 compatibility contract is frozen.
