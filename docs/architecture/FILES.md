# Project File Registry

This document records the responsibilities of the files currently present in the repository.

It must be updated whenever the project structure or file responsibilities change.

## Root Configuration

| File | Responsibility |
|---|---|
| `settings.gradle.kts` | Defines plugin and dependency repositories, the root project name, and included modules. |
| `gradle.properties` | Defines global Gradle, AndroidX, and Kotlin build properties. |
| `README.md` | Documents the library's purpose, intended architecture, usage examples, compatibility, and licensing. |
| `LICENSE` | Contains the project's Apache License 2.0 terms for TagLib-Android code. |
| `THIRD_PARTY.md` | Records third-party components, versions, licenses, and distribution notices. |

## Gradle Wrapper

| File | Responsibility |
|---|---|
| `gradlew` | Unix Gradle Wrapper launcher used by local environments and CI. |
| `gradlew.bat` | Windows Gradle Wrapper launcher. |
| `gradle/wrapper/gradle-wrapper.jar` | Gradle Wrapper bootstrap implementation. |
| `gradle/wrapper/gradle-wrapper.properties` | Defines the Gradle distribution used by the Wrapper. |

## GitHub Actions

| File | Responsibility |
|---|---|
| `.github/workflows/android-ci.yml` | Builds the Android library and runs Android Lint on pushes and pull requests targeting `main`, with manual execution support. |

## Library Module

| File | Responsibility |
|---|---|
| `lib/build.gradle.kts` | Configures the Android library module, SDK levels, Java/Kotlin targets, NDK version, supported ABIs, CMake integration, dependencies, and consumer R8 rules. |
| `lib/consumer-rules.pro` | Preserves JNI bridge methods, native exception metadata, and transport DTO members accessed from C++. |
| `lib/src/main/assets/third_party/taglib-notice.txt` | Packages the TagLib 2.3.2 MPL-1.1 attribution and source-availability notice with the Android library. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagLib.kt` | Provides the public entry point for opening local files, filesystem paths, and supported Android URIs with immutable open options. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Owns the Android descriptor and opaque native handle; serializes metadata reads, artwork enumeration/extraction, and closure; exposes detached audio-property, format, common-tag, and embedded-picture snapshots. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/OpenOptions.kt` | Defines immutable open options, resource profiles, and centralized provisional source, read, text, and artwork budgets. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagLibException.kt` | Defines the public exception hierarchy for source, parser, resource-limit, source-change, and cleanup failures. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/AudioProperties.kt` | Defines the public immutable snapshot of common technical audio properties, including duration, bitrate, sample rate, and channel count. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/Artwork.kt` | Defines public embedded-picture metadata, standardized picture categories, and a detached picture-byte snapshot with defensive array copies. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/AudioFormatInfo.kt` | Defines public audio format, capability, and tag-family identifiers, together with an immutable format information snapshot. The format identifiers include the currently admitted DSF, Musepack, Ogg Speex, Shorten, TrueAudio, and WavPack families. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/AudioTag.kt` | Defines the common metadata read/write contract. Mutation methods remain unconnected until safe working-copy support is implemented. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagWriteResult.kt` | Defines the immutable result intended for common metadata write operations. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/FileSourceResolver.kt` | Resolves `File`, filesystem paths represented as files, `file://`, and `content://` sources into parcel descriptors. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeExceptionMapper.kt` | Maps stable internal JNI error codes into the public Kotlin exception hierarchy. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Keeps package-private Java JNI classes behind a Kotlin adapter and converts native audio, artwork, and metadata transport snapshots into public Kotlin models. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/IoMetricsSnapshot.kt` | Defines the internal detached snapshot of native stream read and seek counters for tests and diagnostics. |

## Internal Java JNI Contract

| File | Responsibility |
|---|---|
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares package-private native entry points, loads the JNI library on demand, and exposes backend version, session, metadata, I/O metrics, and reserved mutation calls. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeErrorCode.java` | Defines stable numeric error codes exchanged between JNI and the Kotlin adapter. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeTagLibException.java` | Carries structured native error information, including code, operation, message, optional POSIX errno, and resource name. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeAudioProperties.java` | Transports common technical audio measurements from JNI to the Kotlin adapter. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeFormatInfo.java` | Transports detected format, MIME type, capabilities, and present tag types from JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeTagSnapshot.java` | Transports common textual property keys, multivalue rows, and unsupported metadata as a detached snapshot. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeIoMetrics.java` | Transports per-session native stream read and seek counters for internal diagnostics and regression tests. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeArtworkInfo.java` | Transports detached embedded-picture metadata and byte counts from JNI without exposing native TagLib objects. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeArtwork.java` | Transports one embedded picture's detached byte array and normalized metadata from JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeWriteResult.java` | Transports properties that the future native TagLib mutation implementation cannot apply. |

## Native C++ Layer

| File | Responsibility |
|---|---|
| `lib/src/main/cpp/CMakeLists.txt` | Configures the Android native library, retrieves the exact TagLib `v2.3.2` source revision, applies the checked ID3v2 decompression patch, the container structure budget patches, and the Ogg page traversal patch, adds the native compression-budget and container-budget implementations to TagLib, exposes upstream headers, and builds TagLib statically with C++ exceptions enabled. |
| `lib/src/main/cpp/checked_fd_io_stream.h` | Declares the checked POSIX descriptor-backed implementation of TagLib's `IOStream` interface, including the known source-length bound, per-session cumulative scan budgets (`ScanBudgetLimits`), resource-limit status with the exhausted budget name, and per-session I/O counters. |
| `lib/src/main/cpp/checked_fd_io_stream.cpp` | Implements positional reads/writes, checked seeking and truncation, block insertion/removal, EOF tracking, sticky I/O errors, single-read allocation limits, cumulative scan-byte/read-operation/seek-operation budgets, source-length-bounded read allocation, direct reads into `TagLib::ByteVector`, and I/O counters. |
| `lib/src/main/cpp/taglib_android_compression_budget.h` | Declares the thread-local, parser-construction-scoped ID3v2 decompression budget and strict frame-expansion interface. |
| `lib/src/main/cpp/taglib_android_compression_budget.cpp` | Implements bounded zlib expansion, per-frame and cumulative compressed-input/output limits, expansion-ratio checks, operation counting, and strict stream validation. |
| `lib/src/main/cpp/taglib_android_container_budget.h` | Declares the session-scoped container structure budget (depth, per-level and total element limits) and the RAII scope installed during parser construction. |
| `lib/src/main/cpp/taglib_android_container_budget.cpp` | Implements the thread-local container budget and the admission hooks consulted by the patched TagLib container parsers. |
| `lib/src/main/cpp/apply_taglib_container_patch.cmake` | Applies the fail-closed container structure budget patches to the fetched TagLib 2.3.2 container parsers; aborts the build if upstream code differs. |
| `lib/src/main/cpp/apply_taglib_scan_patch.cmake` | Applies the fail-closed Ogg page traversal budget patch to the fetched TagLib 2.3.2 page indexer; aborts the build if upstream code differs. |
| `lib/src/main/cpp/apply_taglib_compression_patch.cmake` | Applies an idempotent, fail-closed source patch to the pinned TagLib 2.3.2 ID3v2 frame parser so decompression uses exact frame payload boundaries and the session budget. |
| `lib/src/main/cpp/native_bridge.cpp` | Implements JNI error translation, UTF-8/UTF-16 conversion, descriptor duplication, controlled concrete-parser detection, session-scoped ID3v2 decompression-budget activation and error propagation, audio-stream parser admission, native session registration, metadata snapshots, source-change checks, and idempotent handle removal. Admitted parsers include MPEG, FLAC, Ogg Opus/Vorbis/FLAC/Speex, MP4, APE, MPC, ASF, WAV, AIFF, DSF, Shorten, TrueAudio, and WavPack. |

## Architecture Documentation

| File | Responsibility |
|---|---|
| `docs/architecture/FILES.md` | Maintains this source-of-truth inventory of project files and their responsibilities. |

## Implemented Native Read Path

The native read path currently supports parser admission for these concrete TagLib 2.3.2 formats:

- MPEG audio.
- Native FLAC.
- Ogg Opus.
- Ogg Vorbis.
- Ogg FLAC.
- Ogg Speex.
- MP4/M4A.
- APE.
- Musepack (MPC).
- ASF.
- RIFF/WAV.
- AIFF.
- DSF.
- Shorten.
- TrueAudio (TTA).
- WavPack.

Detection uses the concrete parsers' `isSupported(IOStream*)` checks and constructs the matching parser directly. The admission sequence resets the stream before each detector, checks sticky stream errors after detection, validates `isOpen()` and `isValid()`, and requires a non-null audio-properties object before publishing a session. It does not use `FileRef` as the sole format or validity check.

Matroska, DSDIFF, and tracker module formats (MOD, IT, S3M, XM) are deliberately not admitted yet. TagLib 2.3.2's Matroska reader can load a complete segment into memory under the default read style; DSDIFF maintains an input-derived chunk collection without a TagLib-Android item-count budget; tracker parser classes do not expose a common `isSupported(IOStream*)` detector. These formats need dedicated bounded-admission work rather than speculative parser construction or extension-based detection.

A native session owns a duplicated descriptor through `CheckedFdIOStream`; TagLib's `File` object borrows that stream and is destroyed first. Opaque handles are resolved through a mutex-protected registry into `shared_ptr` session state. A per-session mutex serializes parser access and close. The registry removes handles before physical destruction, while outstanding operations retain safe shared ownership.

The public Kotlin session exposes read-only technical properties, detected format/capabilities, common textual property snapshots, unsupported-data identifiers, ordered embedded-picture metadata, and indexed detached picture-byte snapshots. Returned collections are detached immutable snapshots. Native I/O counters are available internally for regression tests and diagnostics.

## Resource Policy Status

`OpenOptions` captures immutable per-session settings. The provisional `SAFE_DEFAULTS` and `RELAXED` profiles centralize these currently implemented limits:

- Source file size, checked with `fstat()` before parser construction.
- Maximum individual `CheckedFdIOStream` read request, checked before allocation.
- Read allocation is additionally capped to the bytes remaining in the regular-file length bound; the stream reads directly into `TagLib::ByteVector` to avoid a second full-size temporary copy.
- A native stream allocation failure is translated to the structured `RESOURCE_LIMIT` error with resource name `nativeAllocation`.
- Maximum textual metadata snapshot size, text-field size, and text-field count, checked before data is copied through JNI.
- Maximum embedded-picture count, maximum bytes per picture, and aggregate artwork bytes, checked against TagLib's normalized `PICTURE` complex-property result before picture bytes cross JNI.
- ID3v2 compressed-frame input and output limits, a maximum expansion ratio, cumulative compressed-input and expanded-output budgets, and a decompression-operation ceiling. These provisional native limits are enforced during parser construction, before the expanded frame buffer is allocated.

The metadata/text and artwork budgets validate detached results after TagLib has parsed the source. They do not prevent allocations already performed internally by TagLib while parsing or constructing complex properties. The existing source-size and per-read limits remain separate parser-side defenses. The ID3v2 compressed-frame limits are enforced inside TagLib's frame parser; their provisional values are currently native constants and are not yet configurable through `OpenOptions`. Container-depth/item and scan budgets remain planned. All provisional numeric defaults require validation against a representative real and adversarial corpus before the 1.0 compatibility contract is frozen.

The bridge currently accepts seekable regular-file descriptors. Non-regular and non-seekable sources are rejected rather than being passed to a parser that requires random access. A future source-spooling path may broaden this behavior.

## Compressed Metadata Budgets (Phase 4.4.2)

The current implementation hardens the only zlib decompression path found in the pinned TagLib 2.3.2 C++ sources: compressed ID3v2 frames in `taglib/mpeg/id3v2/id3v2frame.cpp`.

The CMake configuration applies an idempotent, fail-closed patch to the fetched `v2.3.2` source. The patch:
- Captures the compressed frame's declared payload size separately from its data-length indicator.
- Restricts the compressed input slice to the current frame payload instead of passing the remaining ID3v2 tag bytes to zlib.
- Routes decompression through the TagLib-Android budget helper.
- Rejects a frame whose declared compressed payload is not fully available.

The helper performs strict zlib expansion and enforces provisional limits of 64 MiB per compressed input, 64 MiB per expanded frame, a 64:1 expansion ratio, 64 MiB cumulative compressed input, 64 MiB cumulative expanded output, and 50,000 decompression operations per parser construction. The cumulative budget is thread-local and scoped to one parser construction, so concurrent opens do not share counters. Resource-limit failures become `RESOURCE_LIMIT`; malformed or incomplete compressed streams become `PARSER_INCOMPLETE`.

These limits currently apply to ID3v2 compressed frames wherever TagLib uses its ID3v2 frame parser, including supported containers that expose ID3v2 tags. They do not claim to bound the initial allocation of the complete ID3v2 tag read by TagLib. Public `OpenOptions` configuration and metrics integration remain assigned to phase 4.4.5. Adversarial corpus tests remain assigned to phase 4.4.6.

## Scan and Traversal Budgets (Phase 4.4.4)

`CheckedFdIOStream` enforces cumulative traversal budgets for the whole session
lifetime, not only while a parser is being constructed:

- `maxScanBytes`: total bytes returned by `readBlock()`.
- `maxScanReadOperations`: accepted `readBlock()` calls.
- `maxScanSeekOperations`: accepted `seek()` calls.

The provisional defaults are 1 GiB, 1,000,000 read operations, and 1,000,000 seek
operations. TagLib's `File::find()` and `File::rfind()` traverse a source in 1 KiB
blocks, so the operation ceilings are deliberately far above the byte ceiling
divided by 1 KiB. A read that would exhaust the byte budget is rejected before its
`ByteVector` is allocated, so an exhausted policy is never reported as a truncated
source or as EOF.

Budget rejection is sticky, survives `clear()`, and records the exhausted budget
name. `throwStreamFailure()` maps it to `RESOURCE_LIMIT` with that name
(`maxScanBytes`, `maxScanReadOperations`, `maxScanSeekOperations`, or the existing
`maxSingleReadBytes`). Internal working-copy transfer reads performed by
`insert()`/`removeBlock()` are not traversal and are not counted; the write path
belongs to phase 4.5.

The CMake configuration applies one additional fail-closed patch to
`taglib/ogg/oggfile.cpp`. Ogg page indexing was the only admitted traversal that
retained one heap object per traversed element without an upstream element
ceiling. Each indexed page is counted against the session container budget
(`containerBudgetCountTotal()` and `containerBudgetCheckLevel()`), so a multiplexed
or hostile stream cannot grow an unbounded page list during parser construction.
Outside parser construction no container budget is installed and the cumulative
stream budgets remain the backstop.

These values are native constants. `OpenOptions` configuration and metrics
exposure remain assigned to phase 4.4.5; adversarial corpus and regression tests
remain assigned to phase 4.4.6.

## Planned Structure and Remaining Work

The following areas remain planned or incomplete:

- Native working-copy creation in `noBackupFilesDir`, orphan cleanup, and safe publication.
- Functional common metadata setters, unsupported-data removal, and `save()`; the JNI declarations are reserved but are not implemented or called.
- Full `OpenOptions` / `ResourceLimits` configuration and metrics coverage for the compressed-metadata budgets, complex containers, and scan budgets; artwork budgets and the public read API were introduced in phase 4.4.1, while native ID3v2 compressed-frame enforcement was introduced in phase 4.4.2.
- Format-specific parser admission for Matroska, DSDIFF, and tracker modules (MOD, IT, S3M, XM), after bounded container/item handling and reliable signature detection are designed.
- A stable diagnostic API for exposing resource-policy snapshots, if required by the public contract.
- Automated native regression fixtures for malformed files, source mutation, and every supported format.
- Fuzzing and sanitizer CI for the complete `CheckedFdIOStream → parser` path.
- Native stress tests for concurrent close/read, resource conflicts across sessions, and source changes.
- Integration tests against real Android `ParcelFileDescriptor` sources and both target ABIs.
- Native working-copy and safe-publish integration with the existing public `AudioTag` mutation contract.

TagLib 2.3.2 is retrieved from its upstream `v2.3.2` Git tag during the native build. Its source is not vendored or modified by this project. The project selects the MPL-1.1 option from TagLib's dual license.

The native build targets `arm64-v8a` and `armeabi-v7a`. Host C++/JNI compilation and smoke checks do not replace Android NDK builds or physical-device validation.

## Embedded Artwork API (Phase 4.4.1)

The public `TagSession.artwork()` method returns an ordered, detached list of
`ArtworkInfo` records. `TagSession.getArtwork(index)` returns one
`EmbeddedPicture` containing original image bytes and metadata. The byte array
is defensively copied when exposed to application code. No image decoding is
performed by TagLib-Android.

The native bridge uses TagLib 2.3.2's normalized `PICTURE` complex-property
interface. It enforces `maxArtworkCount`, `maxArtworkBytes`, and
`maxTotalArtworkBytes` before transferring picture bytes through JNI. MIME type,
description, picture category, and dimensions are treated as untrusted metadata;
unknown picture categories preserve their original TagLib string in
`ArtworkInfo.nativeType`.

These budgets constrain the artwork snapshot and JNI transfer. They do not
retroactively prevent all allocations performed inside TagLib while its parser
constructs the normalized complex-property list. The existing source-size and
single-read limits remain separate parser-side defenses. A hard pre-allocation
artwork ceiling would require upstream parser instrumentation or a maintained
TagLib patch and is not claimed by this phase.
