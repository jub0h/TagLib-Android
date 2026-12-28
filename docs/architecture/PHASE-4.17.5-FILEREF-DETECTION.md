# Phase 4.17.5 — FileRef and generic detection

## Scope

This phase audits TagLib 2.3.2 `FileRef`, `FileTypeResolver`, and
`StreamTypeResolver`, then completes the Android descriptor-backed generic
open surface without exposing native paths or process-global resolver state.

## TagLib parity decision

`FileRef` is a lightweight, implicitly shared wrapper around a native `File*`.
It offers generic tag, property-map, complex-property, audio-property, and save
operations. TagLib-Android already provides the equivalent useful application
operations through `TagSession`: detached tag/property/audio-property models,
common property mutation, complex property access, and Working Copy save.
`FileRef` itself is not exposed because its pointer-backed lifetime is not an
appropriate Android/JNI ownership contract.

TagLib's `FileRef(FileName)` resolver tries registered resolvers, then a file
extension, then content detection. Its `FileRef(IOStream*)` overload tries stream
resolvers, the stream name, extension detection, and finally content detection.
The file extension list is only a convenience hint and is not a reliable source
of format identity.

`FileTypeResolver` and `StreamTypeResolver` are not exposed. TagLib 2.3.2 stores
resolver pointers in a process-global list without synchronization or ownership.
A public registration API could introduce use-after-free, cross-session
resolver interference, and races with concurrent opens. The binding therefore
does not call `addFileTypeResolver()` or `clearFileTypeResolvers()`.

## Android generic open and detection

The existing `TagLib.open(File)`, `TagLib.open(String)`, and
`TagLib.open(Context, Uri)` methods already provide the Android equivalent of
generic FileRef detection/open. They resolve Android sources through the
binding-owned `FileSourceResolver`; the native parser dispatcher checks the
content using bounded parser probes, validates the selected parser, and reports
the detected family through `TagSession.formatInfo`. It intentionally does not
trust a file extension as a substitute for the source bytes.

This implementation is not a direct call to `TagLib::FileRef`: the parser
dispatcher includes the project's stricter tracker and DSDIFF probes, Matroska
read-style handling, guarded WAV parser, and stream/resource-budget checks. A
TagLib `FileRef` created beside the session would introduce a second parser and
stream owner and could bypass those admission and safety rules.

## Caller-owned ParcelFileDescriptor input

`TagLib.open(ParcelFileDescriptor, OpenOptions)` now supports applications that
already hold an Android descriptor. `FileSourceResolver.duplicate()` first
checks that the supplied `FileDescriptor` is valid and creates an independently
owned `ParcelFileDescriptor` duplicate. The caller retains the original and may
close it immediately after `TagLib.open()` returns. The `TagSession` owns and
closes the duplicate during normal close or constructor-failure cleanup.

The resulting session is read-only. It has no Android `Context`, source path,
source identity suitable for publication, or destination handle. Callers that
need Working Copy mutation and publication must use the existing Context-backed
`File` or `Uri` overloads.

The native `CheckedFdIOStream` requires a regular, seekable file and uses
`pread()`/`pwrite()` with its own logical position, so parser reads do not alter
the caller's shared descriptor offset. The native open path validates the source
file type and seekability and continues to enforce the existing file-size,
single-read, scan, container, and decompression budgets. A pipe, socket, or
other non-seekable descriptor is rejected.

No `InputStream` overload is added: a generic Java stream does not guarantee
random access or a stable seekable descriptor. No `AssetFileDescriptor` overload
is added because its declared start offset and length would require an explicit
bounded-slice stream contract that the current native session does not support.

## Public contract summary

| Source API | Resolution | Session mode |
|---|---|---|
| `TagLib.open(File)` / `TagLib.open(String)` | `FileSourceResolver` | Read-only |
| `TagLib.open(Context, File)` / `TagLib.open(Context, String)` | `FileSourceResolver` plus private Working Copy | Writable Working Copy; explicit local publication |
| `TagLib.open(Context, Uri)` | `FileSourceResolver` plus provider/local destination handling | Writable Working Copy; publication follows URI/local-target contract |
| `TagLib.open(ParcelFileDescriptor)` | Duplicate caller-owned descriptor via `FileSourceResolver` | Read-only; no publication target |

All paths use the same bounded, content-based native parser dispatcher. The
detected parser family and effective capabilities remain available from
`TagSession.formatInfo`. Unsupported content and malformed recognized files
retain the existing typed `TagLibException` behavior; no nullable `FileRef`
result is introduced.

## Files and verification

- `TagLib.kt` exposes the descriptor overload without changing existing overloads.
- `FileSourceResolver.kt` duplicates, but does not consume, caller-owned descriptors.
- `TagSession` and JNI already retain the source descriptor and duplicate it
  again for native session/stream ownership; no JNI signature change is needed.
- `CheckedFdIOStream` already uses positional I/O and existing resource budgets.
- `NativeSessionAdapter.open()` and the native parser dispatcher remain the
  single parser-admission path.

Static validation for this phase consists of source/API consistency checks and
`git apply --check` against the ZIP's clean `main` HEAD. Android Gradle/NDK
compilation and runtime descriptor integration remain GitHub Actions/device
validation responsibilities.
