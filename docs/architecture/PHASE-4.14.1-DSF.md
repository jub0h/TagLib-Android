# Phase 4.14.1 — DSF

## Scope

This phase completes the DSF-specific technical-properties snapshot and closes the missing ID3v2 creation and selective-strip paths. It reuses TagLib 2.3.2's DSF parser, existing ID3v2 frame adapter, and existing save/version routing. It does not admit DSDIFF or expose generic DSF chunk editing.

## Upstream API evidence

The implementation was checked against `taglib/dsf/dsffile.h`, `taglib/dsf/dsffile.cpp`, and `taglib/dsf/dsfproperties.h` from the pinned TagLib 2.3.2 source:

- `DSF::File::audioProperties()` returns `DSF::Properties`.
- `DSF::Properties` exposes `formatVersion()`, `formatID()`, `channelType()`, `bitsPerSample()`, `sampleCount()`, and `blockSizePerChannel()`.
- The first five technical fields except `sampleCount()` return `int`; `sampleCount()` returns signed `long long`.
- `DSF::File::tag()` returns an ID3v2 tag object. The parser constructs an empty tag when the DSF header's metadata offset is zero, so a non-null tag pointer alone does not prove source metadata is present.
- `DSF::File::save()` delegates to ID3v2.4 by default; `save(ID3v2::Version)` selects the requested version. This version-selectable save route was already connected by phase 4.9.2 and is reused here.
- TagLib does not expose a public `hasID3v2Tag()` accessor or dedicated DSF strip method. `ID3v2::Tag::removeFrame()` is public and provides the frame-level primitive required for safe selective removal.

## Public properties contract

`DsfAudioProperties` is a detached Kotlin data class exposed as `TagSession.dsfAudioProperties`. Its fields map one-to-one to the public `DSF::Properties` accessors:

| Kotlin property | TagLib source | Contract |
|---|---|---|
| `formatVersion` | `formatVersion()` | Raw TagLib integer; negative values map to null. |
| `formatId` | `formatID()` | Raw TagLib integer; no FourCC reinterpretation is performed. |
| `channelType` | `channelType()` | Raw TagLib channel-type code; common channel count remains in `audioProperties.channels`. |
| `bitsPerSample` | `bitsPerSample()` | Raw TagLib integer; negative values map to null. |
| `sampleCount` | `sampleCount()` | Signed 64-bit sample count; negative values map to null. |
| `blockSizePerChannel` | `blockSizePerChannel()` | Raw TagLib integer; negative values map to null. |

Zero is retained rather than converted to null. TagLib documents the channel-type codes as 1 mono, 2 stereo, 3 three channels, 4 quad, 5 four channels, 6 five channels, and 7 five-point-one channels. The binding preserves these source codes and does not derive the common channel count from them.

The operation uses a primitive native DTO and primitive Java constructor `(IIIIJI)V`. It copies no variable-size payload, applies no arbitrary limits to the numeric fields, and converts the signed `long long` sample count to JNI `jlong`. The public snapshot maps values outside the non-negative signed range to null.

`DSF_AUDIO_PROPERTIES_READ` is advertised at both format and session capability layers. It is available for read-only sessions because it does not require a Working Copy.

## ID3v2 creation and mutation

DSF was already admitted for generic ID3v2 snapshots, frame mutations, and versioned save. The DSF parser's always-valid empty tag object meant that `createTag(ID3V2)` could retrieve a TagLib object, but shared mutation lookup intentionally treated an empty DSF tag as absent. This phase records explicit in-memory creation in `NativeSession` so that callers can create the first frame after `createTag(AudioTagType.ID3V2)` when the source has no metadata.

The marker is session-local and does not change the opening-time `presentTagTypes` snapshot. It is cleared after a successful save/reopen and after an explicit strip. The existing ID3v2.3/2.4 versioned-save route remains unchanged.

## Selective strip and save behavior

`strippableTagTypes()` now includes `ID3V2` for DSF. `stripTag(ID3V2)` obtains the TagLib tag, copies its frame pointer sequence into a temporary vector, and calls `removeFrame()` for each pointer. Copying the pointer sequence avoids mutating the TagLib-owned frame list while iterating it; `removeFrame()` retains TagLib's default frame-deletion ownership behavior.

The DSF file's save implementation checks whether the tag is empty. For an empty tag it updates the declared file size, sets the metadata offset to zero when necessary, and truncates at the old metadata offset (or at the declared file size if there was no metadata offset). For a non-empty tag it renders the selected ID3v2 version and writes the tag at the existing metadata offset or appends it at the declared file size. Because TagLib also truncates to the declared file size when an absent-source tag is empty, the binding skips that no-op save when the source had no parsed ID3v2 frames. This avoids discarding undeclared trailing bytes when creating or stripping an empty in-memory tag.

The common ID3v2 save preflight permits an empty DSF tag to be removed without attempting to preserve source-only unsynchronisation, extended-header, or footer flags: TagLib's empty-tag branch removes the whole metadata block and does not render those structures. The normal preservation checks remain in place whenever frames are to be serialized.

## Presence limitation

TagLib 2.3.2's DSF parser reads the metadata offset from the DSF header. An offset of zero means the source has no ID3v2 metadata; otherwise it constructs the ID3v2 tag from that offset. However, the public `DSF::File` interface does not expose a presence accessor. The binding therefore reports `ID3V2` as present only when the parsed frame list is non-empty. A physically present but empty ID3v2 block cannot be distinguished from the parser's default empty tag object through this public API. A strip/save request does not rewrite an empty DSF tag unless the source was known to contain parsed ID3v2 frames, so the binding does not claim to remove an indistinguishable empty physical block.

## Parser and preservation limits

The DSF parser validates the `DSD ` header size, the declared file size, the metadata offset, the `fmt ` chunk name, and its fixed header size. It creates `DSF::Properties` and skips the DSD audio-data chunk. This phase consumes only the public properties accessors; it does not parse DSD audio payloads, modify audio samples, or expose DSF/DSDIFF chunk structures.

TagLib permits trailing bytes beyond the declared DSF file size. For a real removal of previously detected metadata, its empty-tag save implementation truncates at the old metadata offset, so undeclared trailing bytes may be discarded. The adapter skips no-op empty-tag saves when no persisted frames were detected, but it makes no byte-for-byte whole-file preservation guarantee for a real metadata rewrite. DSDIFF remains unsupported by the Android parser and no DSDIFF behavior is implied by DSF support.

## Files and verification boundary

The phase adds the public Kotlin model, Java DTO, native DTO fields, a `NativeSession` properties operation, JNI transport, and CMake source registrations. It updates tag creation/strip dispatch, ID3v2 lookup, save preflight, consumer rules, capability reporting, and the architecture/API inventories.

Static checks are limited to source consistency, JNI descriptor consistency, `git diff --check`, and applying the unified patch against the exact clean base. Android/NDK compilation and runtime verification are performed by the project's GitHub Actions workflow and device testing; this document does not claim those checks ran locally.
