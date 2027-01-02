# TagLib-Android

An Android audio metadata library in Kotlin and C++ built on **TagLib 2.3.2**, designed around **data safety, automatic lifecycle management, and zero manual file-descriptor or `Context` leaks**.

## Design Principles

* **Managed source descriptors:** The public API accepts `File`, filesystem paths, supported Android `Uri` sources, and caller-opened `ParcelFileDescriptor` instances. Descriptor-backed openings duplicate the caller's descriptor and retain only the session-owned copy.
* **Isolated write-capable sessions:** Openings with an Android `Context` create a private Working Copy and construct the native parser over its writable stream. The original source descriptor remains read-only and is retained for identity checks. Metadata mutation, TagLib saving, and local publication are separate explicit operations. Openings without `Context` remain read-only.
* **Checked native I/O (`CheckedFdIOStream`):** The native layer uses a POSIX-backed stream (`pread` / `pwrite` / `ftruncate`) with sticky error tracking to distinguish EOF from real I/O failures.
* **Session serialization & source checks:** Each session serializes parser operations and closure, while source identity checks detect observable concurrent modifications.
* **No `Context` retention:** The source resolver prepares Android descriptors and the private working-directory path before creating a native session; the session owns and closes its source and Working Copy resources.

## Quick Start

```kotlin
TagLib.open(file).use { session ->
    val properties = session.audioProperties
    println("Duration: ${properties.durationSeconds}s")

    val textMetadata = session.properties()
    val artwork = session.artwork()

    if (artwork.isNotEmpty()) {
        val picture = session.getArtwork(0)
        val imageBytes = picture.data
        // Persist imageBytes in the application's private storage if needed.
    }
}
```

## Descriptor-backed Source Opening (Phase 4.17.5)

Applications that already resolved a source through a picker, provider, or
other Android API can pass its `ParcelFileDescriptor` directly. The binding
duplicates the descriptor synchronously, so the caller keeps ownership of the
original and may close it as soon as `TagLib.open()` returns:

```kotlin
val session = ParcelFileDescriptor.open(
    file,
    ParcelFileDescriptor.MODE_READ_ONLY
).use { descriptor ->
    TagLib.open(descriptor)
}

session.use { opened ->
    println("Detected format: ${opened.formatInfo.format}")
}
```

Descriptor-backed sessions are read-only and have no publication destination.
The descriptor must refer to a regular, seekable file; pipes, sockets,
non-seekable streams, `InputStream`, and offset-based `AssetFileDescriptor`
views are not accepted. Use the Context-backed `File` or `Uri` overloads when
Working Copy mutation and publication are required. Detection uses the source
content through the binding's bounded parser dispatcher; it does not open a
native filesystem path or rely on a filename extension.

## Common Metadata Mutation API (Phase 4.5.4)

`TagSession` implements `AudioTag`. Common textual metadata can be modified
only in sessions opened with an Android `Context`, because those sessions own
a private writable Working Copy. A session opened without `Context` remains
read-only and mutation calls fail with `IllegalStateException`.

```kotlin
TagLib.open(context, file).use { session ->
    val result = session.setProperties(
        mapOf(
            "TITLE" to listOf("A new title"),
            "ARTIST" to listOf("Artist One", "Artist Two"),
            "ALBUM" to listOf("An album")
        )
    )

    if (!result.isComplete) {
        // Decide how to handle properties the active format did not apply.
        println(result.unhandledProperties)
    }

    session.title = "A convenience-field update"
    session.unsupportedData.firstOrNull()?.let { identifier ->
        session.removeUnsupportedProperties(setOf(identifier))
    }
}
```

`setProperties()` replaces the complete common-property set represented by
the supplied map. Values remain multi-valued lists, and properties TagLib
cannot apply are returned in `TagWriteResult.unhandledProperties`. Unsupported
metadata is not implicitly removed; callers must explicitly select entries
from `unsupportedData`. TagLib 2.3.2 implements Shorten metadata as a
non-writable stub, so those sessions do not advertise `COMMON_TAG_WRITE`.

These operations modify TagLib's in-memory tag representation over the
private Working Copy. Call `save()` to persist those changes to the Working
Copy; `save()` then constructs a fresh parser over the saved bytes and verifies
that the file remains valid. The original destination is still untouched.

## Safe Local Publication API (Phase 4.5.5)

Saving and publishing are deliberately separate. `save()` only updates the
private Working Copy. `publish()` requires a successful save and atomically
replaces a local `File`/filesystem-path destination using a temporary file in
the already-open parent directory and `renameat()`.

```kotlin
TagLib.open(context, file).use { session ->
    session.title = "Updated title"
    session.save()

    val result = session.publish()
    if (!result.isDurabilityConfirmed) {
        // The replacement is visible, but parent-directory durability
        // could not be confirmed. Do not report this as an unpublished file.
    }
}
```

Context-backed local File/path openings reject symbolic-link destinations and
files with multiple hard links. Publication verifies the original file identity
immediately before the atomic replacement, copies with bounded memory, preserves
ordinary rwx permission bits, fsyncs the temporary file, and attempts to fsync
the parent directory. Ownership, ACLs, extended attributes, and timestamps are
not promised to survive the replacement. TagLib's detected format controls
whether `save()` succeeds; for example, TagLib 2.3.2's Ogg FLAC writer rejects
files without an existing Vorbis-comment packet. FLAC and Ogg FLAC metadata
block sizes are preflighted to avoid upstream writers silently dropping
oversized picture or broadcast-metadata blocks. A
`PUBLISHED_DURABILITY_UNCONFIRMED` result means `renameat()` succeeded and the
replacement is visible, but the directory fsync failed. There is no fallback
to in-place copying or copy-and-delete. Sessions opened through the URI
overload can save their private Working Copy but do not have a local publication
target; provider-specific `content://` publication is handled by phase 4.5.6.

> **Performance note:** Opening, metadata access, mutation, saving, and publication are synchronous. Run them off the Android main thread (for example, on `Dispatchers.IO`).

## Embedded Artwork Read API (Phase 4.4.1)

```kotlin
TagLib.open(file).use { session ->
    // Read ordered metadata without exposing image bytes.
    val artwork = session.artwork()

    // Retrieve only the selected image as a detached byte snapshot.
    val frontCoverIndex = artwork.indexOfFirst {
        it.type == PictureType.FRONT_COVER
    }
    if (frontCoverIndex >= 0) {
        val picture = session.getArtwork(frontCoverIndex)
        val imageBytes = picture.data
        // Store imageBytes in the application's private files directory as needed.
    }
}
```

`OpenOptions.resourceLimits` exposes `maxArtworkBytes`, `maxArtworkCount`, and
`maxTotalArtworkBytes`. The defaults are provisional and must be validated
against a representative real and adversarial audio corpus before they become
a frozen compatibility contract. The API returns original embedded bytes and
metadata; it does not decode or validate the image content.

The artwork budgets are enforced on TagLib's normalized `PICTURE` result before
bytes are transferred through JNI. TagLib may already have allocated internal
picture data while parsing or constructing its complex-property result. The
existing source-size and maximum-single-read controls remain separate defenses;
this phase does not claim a hard cap on every internal TagLib allocation.

## Layered API

1. **Common tags (`TagSession` / `AudioTag`):** Backed by `PropertyMap` (multi-value lists, explicit reporting of unhandled properties, and convenience fields such as `title`, `artist`, `album`, `year`, and `track`).
2. **Complex structures (`TagSession.artwork()` / `getArtwork(index)`):** Embedded-picture metadata and detached bytes guarded by configurable per-image, count, and aggregate resource budgets.
3. **Format-specific APIs (`audio.asMp3()`, `audio.asFlac()`, `audio.asMp4()`, etc.):** Typed access to `ID3v1` / `ID3v2` (`USLT`, `SYLT`, `POPM`, `UFID`), `XiphComment`, `MP4` items and chapters (Nero and QuickTime), `APE` items, and more.

## Android `content://` Publication and Write Permissions

A Context-backed `TagLib.open(context, uri)` session edits only its private Working Copy.
After `save()`, `publish()` opens the original content URI in `rw` mode and checks
that the provider exposes a regular, seekable destination with explicit truncation
support before writing. Publication is sequential and **not atomic**: a provider or
process failure after the first write can leave the destination partially modified.
`TagLibPublishException.destinationMayBeModified` reports whether that risk was
reached. The Working Copy remains available while the session stays open; a retry
is accepted only when the destination still passes the source/version preflight.

The no-argument `publish()` uses `PublishMode.VERIFIED` for content URIs. It hashes
the saved Working Copy with SHA-256 using a fixed-size buffer, closes the writable
provider descriptor after publication, then reopens the URI for reading and compares
the complete byte count and digest. `TagPublicationResult.isVerified` is true only
when this read-back matches. If the provider does not allow read-back, publication
is still reported as completed but `isVerificationRequested` is true and
`isVerified` is false; inspect the `PUBLISHED_CONTENT_URI_VERIFICATION_UNAVAILABLE_*`
status rather than treating it as verified. A mismatch throws
`TagLibPublishException` with reason `CONTENT_VERIFY_FAILED` and
`destinationMayBeModified = true`.

Applications that deliberately prefer the previous lower-overhead behavior can
call `publish(PublishMode.FAST)`. FAST retains the native provider capability,
write, truncation, synchronization, and final-size checks but skips the SHA-256
read-back. Neither mode makes content URI publication atomic or guarantees that
the provider has durably committed bytes beyond the guarantees it exposes.

* **API 24–28:** Uses the standard permission model (system-picker URI grants or the
  permissions applicable to the source). A denied write is reported as a permission
  failure; no recoverable IntentSender flow exists on these versions.
* **API 29+:** Throws `TagLibWritePermissionException` carrying the recoverable
  `IntentSender` when the provider requests user approval while opening the writable
  descriptor. The consuming Activity/Fragment launches it and retries `publish()`.
* **API 30+:** `TagLib.requestWritePermission(context, uris)` creates a batch request
  for MediaStore URIs and returns its `IntentSender`; the application launches it.
  This helper does not apply to Storage Access Framework URIs.

## Compatibility & Tooling

| Component | Version |
|---|---|
| `minSdk` | **24** |
| `compileSdk` | **37.2** |
| JVM target | **17** |
| Kotlin | **AGP-integrated Kotlin (no standalone Kotlin plugin)** |
| Android Gradle Plugin (AGP) | **9.6.0-rc01** |
| Gradle | **9.9.4** |
| NDK | *30.0.16248370* (r30)** |
| CMake | **4.5.2** |
| Binding version | `taglibAndroidVersion` Gradle property (default `0.0.0-dev`) |
| ABIs | **arm64-v8a, armeabi-v7a, x86_64, x86** |

The native library forces 16 KiB ELF segment alignment for the 64-bit
`arm64-v8a` and `x86_64` ABIs, and 4 KiB alignment for the 32-bit
`armeabi-v7a` and `x86` ABIs. The 16 KiB-aligned binaries remain compatible
with devices using 4 KiB pages.

## Runtime Versions and Session Diagnostics

The library exposes the linked TagLib runtime version separately from the
TagLib-Android binding version:

```kotlin
val tagLibVersion = TagLib.version()
val bindingVersion = TagLib.bindingVersion()
```

`bindingVersion` is configured through the Gradle property
`taglibAndroidVersion` (the repository default is `0.0.0-dev`; release builds
should override it with their artifact version).

An open session provides a detached snapshot of the counters recorded by the
checked native stream and resource-budget helpers:

```kotlin
TagLib.open(file).use { session ->
    val metrics = session.ioMetrics
    println("Read ${metrics.bytesRead} bytes")
}
```

Native-originated failures represented by the `TagLibException` hierarchy may
carry a structured `diagnostic` with a stable error category, operation label,
optional POSIX errno, and measured resource-limit values. These diagnostics
supplement the exception type and message; they do not replace them. Session
metrics do not represent total TagLib heap usage or un-instrumented native work.

## Licenses

* **Library code (Kotlin API + JNI/C++ bridge):** [Apache License 2.0](LICENSE).
* **TagLib 2.3.2:** Used under the **MPL 1.1** option of its dual license (MPL 1.1 / LGPL 2.1). The build fetches the pinned upstream revision and applies eight narrow, fail-closed source patches. Their scopes and affected upstream files are documented in [`THIRD_PARTY.md`](THIRD_PARTY.md). The Android AAR bundles the TagLib notice and complete MPL-1.1 license text.

> Apache 2.0 applies to TagLib-Android's own JNI and API code, not to TagLib itself. See [`THIRD_PARTY.md`](THIRD_PARTY.md) and `lib/src/main/assets/third_party/` for attribution and license details.

## Native Adversarial Validation

The repository includes a host-native regression corpus, 13 format-specific
Clang libFuzzer targets, a checked-stream fault-injection target, and an API-sequence
fuzzer. The parser targets cover ID3, FLAC, Ogg Vorbis/FLAC/Opus/Speex, MP4,
APE, ASF, WAV, AIFF, DSDIFF, and Matroska.
The workflow runs deterministic fixtures under AddressSanitizer and
UndefinedBehaviorSanitizer, then performs bounded fuzzing through the
production `CheckedFdIOStream → parser` path and a test-only in-memory stream. See
[`tests/native/README.md`](tests/native/README.md) for local invocation and
corpus maintenance. Host validation does not replace Android NDK or
instrumented-device testing on the supported ABIs.
