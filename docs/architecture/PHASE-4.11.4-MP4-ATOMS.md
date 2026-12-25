# Phase 4.11.4 — MP4 Atom Inspection

## Scope

This phase adds bounded, read-only inspection of the ISO BMFF atom hierarchy to MP4 sessions. It does not expose TagLib's internal `MP4::Atom` or `MP4::Atoms` objects and does not add generic atom creation, replacement, removal, or in-place editing.

TagLib 2.3.2 declares the atom tree in `mp4/mp4atom.h`, but those classes are classified as internal in the public API inventory. The binding therefore uses a dedicated scanner over the session-owned `CheckedFdIOStream`. The scanner emits detached records and never retains pointers into TagLib's private atom tree.

## Public API

`TagSession.mp4Atoms()` returns an immutable preorder list of `Mp4Atom` snapshots. Each entry exposes:

- `path`: zero-based child indexes from the file root;
- `parentPath`: the parent path, or `null` for a top-level atom;
- `type`: a four-character type when printable, Apple `©`/`®` metadata prefixes converted to UTF-8, or a stable hexadecimal representation for non-printable types;
- `offsetBytes`, `sizeBytes`, `headerSizeBytes`, and `payloadSizeBytes`;
- `depth`, `isContainer`, and `usesExtendedSize`;
- `userTypeHex` for `uuid` atoms, otherwise `null`.

`TagSession.mp4AtomPayload(atom)` reads a detached payload copy for a non-container leaf atom. It rejects containers and `mdat`, and checks the snapshot token, session owner, source identity, payload size, per-read ceiling, and cumulative stream scan budgets.

The atom object is tied to the `TagSession` instance that produced it. Passing it to another session is rejected even when both sessions happen to have the same native snapshot index and generation. Its native token is also invalidated by Working Copy mutation or save. Enumerating again after a successful save produces a fresh snapshot.

## Scanner behavior

The scanner supports:

- 32-bit atom sizes;
- 64-bit extended sizes (`size == 1`);
- size-zero atoms extending to the end of the containing region;
- `uuid` atoms with their additional 16-byte user type;
- recognized common ISO BMFF and QuickTime container types;
- the FullBox prefix in `meta`;
- the FullBox header and entry count in `stsd` and `dref`.

`stsd` sample entries and `dref` entries are represented as child leaf records. Sample-entry internals are not recursively interpreted. Unknown atom types remain opaque leaves; the scanner does not guess that an unknown payload is a container. The returned list is flattened in preorder, and `path`/`parentPath` preserve the recognized hierarchy.

The scanner rejects incomplete headers, undersized boxes, arithmetic overflow, child ranges extending beyond their parent, malformed container prefixes, excessive depth/counts, and incomplete sample-entry tables. A malformed structure is reported as an incomplete parse rather than as a successful partial snapshot.

## Resource limits and I/O

The scanner reuses the existing session budgets rather than introducing new user-configurable limits:

- `maxContainerDepth`;
- `maxContainerItemsPerLevel`;
- `maxTotalContainerItems`;
- `maxTextFields` as an additional upper bound on snapshot entries;
- `maxSingleReadBytes`;
- cumulative `maxScanBytes`, `maxScanReadOperations`, and `maxScanSeekOperations` enforced by `CheckedFdIOStream`.

Payload reads are additionally bounded by `maxMetadataBytes` and the JVM byte-array size. Reads are chunked by `maxSingleReadBytes`. The stream's logical position is restored after successful inspection/read operations when no sticky stream error has occurred.

## Working Copy and snapshot semantics

Atom inspection describes the current bytes of the session stream, not a synthesized view of unsaved TagLib object mutations. A successful mutation invalidates the current atom snapshot and blocks new enumeration/payload reads until `save()` has completed and the Working Copy has been reparsed successfully. A failed mutation/save leaves the session in its existing failed-write state. Publication does not independently invalidate a snapshot because it does not change the saved Working Copy bytes.

The session cache is generation-indexed. `NativeSession` validates the generation and record index before reading payloads; Kotlin additionally validates the originating `TagSession` identity. Paths and offsets are snapshot-relative and must not be persisted as stable atom identifiers.

## Capability

`MP4_ATOMS_READ` is appended to `AudioCapability` so existing capability ordinals remain unchanged. It is advertised only for MP4 at both the format and session levels. There are no `MP4_ATOMS_WRITE`, `MP4_ATOMS_CREATE`, or `MP4_ATOMS_REMOVE` capabilities.

## Write and preservation boundary

All atom operations in this phase are read-only. Existing specialized writers remain authoritative for MP4 items/cover art and Nero/QuickTime chapters. The generic atom scanner is not a generic editor, and it makes no promise that every unknown atom is preserved by TagLib when another structure is rewritten. `mdat` is never copied through the atom payload API.

## Files and integration

The implementation is split across `formats/mp4/mp4_atoms.*`, `operations/mp4_atom_operations.cpp`, and `jni/mp4_atoms_jni.cpp`, with detached Java/Kotlin DTOs and `NativeSession` snapshot state. CMake compiles the three new native translation units. The main JNI registration entry point and the pinned TagLib sources are unchanged.

## Validation boundary

Static host C++ syntax checks, Java DTO descriptor inspection, and patch application checks are performed for this phase. Android compilation and device/runtime behavior remain subject to the project's GitHub Actions and user-side validation. No Android build result is implied by this document.
## Phase 4.11.5 integration update

MP4 atom snapshots are used as a bounded structural preflight for the TagLib selective strip operation. The strip invalidates existing atom snapshots. After a successful save and parser reopen, a fresh snapshot can be enumerated. The preflight rejects ambiguous `moov`/`udta`/`meta` paths and any unrecognized direct child of the target `meta`, because TagLib removes that complete container while stripping `ilst`.
