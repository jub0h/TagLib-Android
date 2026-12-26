# Phase 4.9.3 — Generic ID3v2 Frames

## Scope

This phase exposes generic ID3v2 frame inspection and binary mutation through `TagSession`. It deliberately does not add typed wrappers for individual frame subclasses; semantic field editing belongs to a later phase.

## Public API

- `id3v2Frames()` returns detached snapshots in TagLib parsed order, including duplicate frame IDs.
- `id3v2Frames(frameId)` filters all matching three- or four-character IDs without collapsing duplicates.
- `id3v2Frame(index)` returns one frame by its parsed sequence index, or null when out of range.
- `Id3v2FrameInfo` reports the frame ID, sequence index, parsed payload/header sizes, read-only and preservation/format flags, and a defensive copy of `Frame::render()` output.
- `addId3v2Frame(frameData)` accepts exactly one complete frame representation including its frame header and rejects trailing bytes.
- `replaceId3v2Frame(index, frameData)` replaces one indexed frame.
- `removeId3v2Frame(index)` removes one frame.
- `removeId3v2Frames(frameId)` removes all frames with the given four-character ID.

## Parsing and ordering

Frame creation is delegated to TagLib 2.3.2 `ID3v2::FrameFactory::instance()->createFrame(data, tag->header())`. A frame is rejected when TagLib cannot parse it, it has no usable header, or its parsed ID is not four bytes. Mutations require an existing ID3v2.3 or ID3v2.4 tag.

TagLib's public `Tag::addFrame()` only appends; it has no positional insertion operation. Indexed replacement therefore rebuilds the pointer sequence and reinserts the replacement at the original index, preserving order. The implementation temporarily detaches frame ownership with `removeFrame(frame, false)` and then re-adds all pointers in sequence.

## Binary snapshot semantics

Frame bytes are produced by `Frame::render()`. They are a detached TagLib-rendered representation, not a promise of byte-for-byte source preservation. TagLib may normalize frame headers or payload representation. `Id3v2FrameInfo.frameData` returns a fresh byte-array copy.

## Limits and safety

- Kotlin validates non-empty frame input and caps it by `maxMetadataBytes`; native code repeats the check.
- Frame enumeration is capped by `maxTextFields`; parsed and rendered snapshot bytes are bounded cumulatively by `maxMetadataBytes`, with parsed sizes checked before rendering to avoid unnecessary large copies.
- JNI arrays are checked against the JVM array-size range.
- All mutation calls require a writable Working Copy and leave publication separate.
- Existing phase 4.9.2 save guards still apply, including structural states and frame preservation flags that TagLib cannot safely serialize.

## Format coverage

The adapter reuses the ID3v2 accessors introduced in phase 4.9.2 for MPEG, FLAC, WAV, AIFF, DSF, and TrueAudio. Frame snapshots are available for a parsed tag; binary mutation is restricted to ID3v2.3/2.4 tags. DSF has an always-valid tag object, so callers may first invoke `createTag(AudioTagType.ID3V2)` when the source has no metadata; the session then exposes that deliberately created empty tag to shared frame-creation operations. This does not add support for formats without an ID3v2 accessor.

## Limitations

- ID3v2.2 three-character frame IDs are not accepted for mutation.
- TagLib may discard or normalize unsupported frames during parsing/rendering; this API does not promise opaque byte-preserving round trips.
- Typed frame subclasses and semantic editing of their internal fields are deferred.
- Removing the final frame can leave an empty in-memory tag; actual serialization remains subject to the concrete format's TagLib save behavior.
- The API does not publish the Working Copy. Call `save()` and `publish()` separately.
