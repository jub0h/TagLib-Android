# Phase 4.17.4 — Utilities and diagnostics

## Scope

This phase completes cross-format utility and diagnostic surfaces without
exposing live TagLib objects, process-global logging callbacks, or Android
objects to native code.

## Runtime and binding versions

- `TagLib.version()` continues to return the version reported by the linked
  TagLib `runtimeVersion()` implementation as a detached `VersionNumber`.
- `TagLib.bindingVersion()` returns the binding version configured for this
  build. The Gradle property is `taglibAndroidVersion`; its repository default
  is `0.0.0-dev` because this project snapshot does not declare a release
  artifact version. Release builds can override it with
  `-PtaglibAndroidVersion=<version>`.
- The binding version is generated into the Android library's `BuildConfig`.
  It is independent from TagLib's runtime version and does not require JNI or
  an open session.
- The accepted value uses version-safe alphanumeric, dot, plus, and hyphen
  characters. Empty values and characters requiring BuildConfig string
  escaping are rejected during Gradle configuration.

## Structured native diagnostics

`TagLibException.diagnostic` is an optional detached `TagLibDiagnostic`
snapshot for failures translated from the JNI boundary. Existing typed
exception classes and their human-readable messages remain the primary
failure contract.

The diagnostic contains:

- `code`: a stable Kotlin category corresponding to the native error catalog.
- `nativeCode`: the original numeric JNI error code, retained even when an
  older Kotlin enum maps an unrecognized value to `UNKNOWN`.
- `operation`: the native operation label for troubleshooting; it is
  diagnostic context, not a stable public method identifier.
- `nativeErrno`: an optional platform-specific POSIX error number.
- `resourceName`, `actualValue`, and `maximumValue`: optional measured resource
  context when the native failure reports it.

The JNI error-code assignments remain stable. Unknown future native codes are
preserved in `nativeCode` and mapped to `TagLibDiagnosticCode.UNKNOWN`. The
existing `IllegalArgumentException` and `IllegalStateException` mappings are
unchanged; diagnostics are exposed through the `TagLibException` hierarchy and
may be null for failures created by Kotlin or Android-side validation.

No parser warning stream or speculative parser message is synthesized. The
diagnostic reports only information already captured by the native error
translation boundary.

## Per-session I/O and resource metrics

`TagSession.ioMetrics` returns an immutable, detached `TagSessionMetrics`
snapshot. Access is serialized with other session operations and requires the
session to remain open. Values are cumulative for the lifetime of the native
session and are sampled when the property is read.

| Counter | Meaning |
|---|---|
| `bytesRead` | Bytes returned by the checked session stream. |
| `readCalls` | Non-empty `readBlock` requests observed before size/traversal budget checks; rejected requests may be included. |
| `seekCalls` | Seek requests observed by that stream, including requests rejected by its seek budget. |
| `containerElements` | Elements charged to the session container budget. |
| `maxContainerDepthReached` | Maximum nesting depth observed by the container budget. |
| `decompressionOperations` | Operations charged to the session compression budget. |
| `compressedInputBytes` | Compressed input bytes charged to that budget. |
| `expandedOutputBytes` | Expanded output bytes charged to that budget. |
| `artworkCount` | Artwork payload transfers recorded by the session. |
| `artworkBytesTransferred` | Sum of artwork payload bytes transferred by the session. |

All values are non-negative `Long` counters. They may saturate at
`Long.MAX_VALUE`. A zero counter means that its instrumentation recorded no
work at snapshot time; it does not prove that the format lacks the
corresponding structure.

These metrics do not represent TagLib's total heap usage, native allocations,
Android process I/O, provider-side work, or parser work that bypasses the
instrumented helpers. The API intentionally does not claim a complete memory
or CPU profile. Configured resource ceilings remain controlled by
`OpenOptions.resourceLimits`.

## DebugListener and TDebug decision

TagLib 2.3.2 exposes `setDebugListener(DebugListener *)` as a process-global
setter. Its implementation stores one unsynchronized raw pointer in the
global `TagLib::debugListener` variable; `debug()` calls that pointer directly.
The API has no session identity, callback ownership mechanism, or lifecycle
synchronization.

A Kotlin listener, even if labelled opt-in, could therefore receive messages
from unrelated sessions, race with replacement/destruction, or be invoked
after an Android owner is no longer valid. Holding a JNI global reference
would merely prolong an Android object's lifetime and would not solve the
cross-session or process-global ownership problem.

For these reasons, `DebugListener` and `TDebug` remain internal and no
session-level debug callback is exposed. The binding does not install or
replace TagLib's global listener and does not use it as a logging mechanism.
The default TagLib listener remains untouched.

## Safety and compatibility

- No Android `Context`, Activity, listener, or callback is retained by native
  code.
- Version and metrics values cross API boundaries as strings and primitive
  snapshots only.
- Native parser failures retain their existing typed exception mappings.
- Metrics are read under the existing `TagSession` lock and native session
  mutex; no background callback is introduced.
- No toolchain, TagLib source, native CMake, or dependency version is changed.

## Verification

Static verification must check BuildConfig version wiring, Kotlin diagnostic
and metrics models, JNI-to-Kotlin metrics field order, native error-code
mapping, source inventory updates, and clean patch application. Android
compilation and runtime behavior remain subject to the repository's GitHub
Actions build and media-file regression checks.
