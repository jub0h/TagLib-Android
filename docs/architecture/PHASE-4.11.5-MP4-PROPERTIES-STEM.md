# Phase 4.11.5 — MP4 Properties and STEM

## Scope

This phase completes the planned MP4-specific binding surface for TagLib 2.3.2. It exposes the format-specific audio measurements, live MP4 item-list presence, and a structurally guarded MP4 metadata strip operation. Existing STEM values remain opaque bytes; this phase does not invent a manifest parser or a structured channel/stem model.

## MP4 audio-properties snapshot

`TagSession.mp4AudioProperties` returns `Mp4AudioProperties` for MP4 sessions and `null` for other formats or when TagLib has no format-specific properties object. It contains the inherited duration, bitrate, sample rate and channel count, plus bits per sample, encryption state, the TagLib codec classification, and the sample-description codec FourCC.

The Kotlin `Mp4AudioCodec` declaration follows the pinned TagLib 2.3.2 `MP4::Properties::Codec` order: `UNKNOWN`, `AAC`, `ALAC`, `AC3`, `EAC3`, `FLAC`, `DTS`, `OPUS`. Unknown or out-of-range native enum values map to `UNKNOWN`; the codec FourCC is transported independently. Non-positive measurements become null rather than being exposed as zero.

The snapshot is detached and contains no TagLib pointers. `ADVANCED_PROPERTIES_READ` is advertised for MP4 at the format and session levels.

## STEM representation

TagLib 2.3.2 exposes `MP4::Stem::data()` as a `ByteVector` and does not provide a parser for the contents. `Mp4ItemValue.StemValue` therefore remains the public representation: an opaque byte array with defensive ownership and the existing `maxMetadataBytes`/`maxTextFields` checks. STEM writes use the standalone `stem` key and the existing MP4 ItemFactory path. No structure, channels, stems, or manifest semantics are inferred.

TagLib's MP4 strip implementation removes the standalone `stem` atom in addition to the `ilst` metadata. This is an upstream behavior of `MP4::File::strip(MP4)`, not a separate STEM parser or removal API.

## Live MP4 tag presence

`TagSession.hasMp4Tag()` delegates to `MP4::File::hasMP4Tag()`, which checks the parsed `moov/udta/meta/ilst` path. It is distinct from `hasTag(AudioTagType.MP4_ITEM_LIST)`, which reports whether the family was present in the source when the session opened. It does not indicate whether a standalone STEM atom or chapter representation exists.

## Guarded MP4 strip behavior

The existing `TagSession.stripTag(AudioTagType.MP4_ITEM_LIST)` uses TagLib's `MP4::File::strip(MP4)` implementation. In the pinned source, `MP4::Tag::strip()` clears the item map, removes the complete `meta` atom containing `ilst`, and removes the standalone `stem` atom. It does not explicitly remove Nero `chpl` chapters or QuickTime chapter tracks.

The target metadata `meta` atom is a container, so removing it also removes all direct children. Before mutation, the binding scans the session-owned checked stream and rejects:

- multiple top-level `moov` atoms or ambiguous `udta`/`meta` paths;
- multiple `stem` or `ilst` targets;
- a `meta` atom without exactly one direct `ilst` child;
- more than one direct `hdlr` or `keys` child;
- any unrecognized direct `meta` child other than `hdlr`, `keys`, `ilst`, or `free`.

This preflight is bounded by the existing container and scan limits. It runs before atom-snapshot invalidation and before TagLib mutates the Working Copy. A failed preflight leaves the write state unchanged.

TagLib's `MP4::Tag::save()` always serializes an `ilst` atom, even when the item map is empty. Therefore, once a strip has been requested, the native session remembers that intent and reapplies the strip after `MP4::File::save()`. The result is checked with `hasMP4Tag()` and a fresh bounded atom scan, which also verifies that no `stem` or target `meta` atom remains. The pending strip remains active across repeated saves until the caller explicitly creates or writes non-empty MP4 item metadata. Removal-only operations do not cancel it.

`FORMAT_SPECIFIC_METADATA_REMOVE` is advertised for MP4 format support and writable sessions. Read-only sessions do not advertise removal.

## Resource and failure behavior

The properties FourCC is checked against `maxTextFieldBytes` and `maxMetadataBytes`. STEM data continues to use the MP4 item path's existing byte, field-count, and metadata limits. Strip preflight reuses the bounded MP4 atom scanner, container ceilings, and `CheckedFdIOStream` scan budgets. Malformed or resource-exhausting scans fail before stripping. A failure after TagLib begins mutating the Working Copy marks the native session write-failed, following the existing write lifecycle.

## Files and integration

The public snapshot is defined in `Mp4AudioProperties.kt` and transported through `NativeMp4AudioProperties.java`. `mp4_properties_operations.cpp` implements the native properties, presence, and strip-structure operations; `mp4_properties_jni.cpp` provides the JNI entry points. `NativeSession` stores pending strip intent, while `save_operations.cpp` reapplies and verifies it after TagLib save. No TagLib source, toolchain, dependency, or pin changes are made.

## Completed 4.11.x surface

- 4.11.1 — typed MP4 items and opaque unknown-item preservation.
- 4.11.2 — dedicated `covr` cover-art operations.
- 4.11.3 — independent Nero and QuickTime chapter operations.
- 4.11.4 — bounded read-only atom hierarchy and payload inspection.
- 4.11.5 — MP4-specific audio properties, opaque STEM byte transport audit, live tag presence, and guarded metadata stripping.
