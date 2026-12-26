# Phase 4.14.4 — WavPack

## Scope

Expose the format-specific technical properties provided by TagLib 2.3.2 `WavPack::Properties` and document the existing WavPack APEv2/ID3v1 tag operations. The implementation reuses TagLib's writer for parallel-tag preservation; it does not add a custom WavPack block parser or serializer.

## Public Kotlin API

`WavPackAudioProperties` is a detached immutable snapshot exposed as `TagSession.wavPackAudioProperties` for WavPack sessions. It contains:

- `version`: the raw integer returned by `WavPack::Properties::version()`, constrained to TagLib 2.3.2's accepted stream-version range (`0x402`–`0x410`).
- `bitsPerSample`: a positive value returned by `bitsPerSample()`, otherwise null.
- `isLossless`: the value returned by `isLossless()` after TagLib has accepted the initial block.
- `isDsd`: the value returned by `isDsd()` after TagLib has accepted the initial block.
- `sampleFrames`: the unsigned 32-bit count from `sampleFrames()`, widened to a non-null Kotlin `Long`. A zero is preserved.

Common duration, bitrate, sample rate, and channel count remain available through `TagSession.audioProperties` and are not duplicated.

The native adapter publishes a snapshot only when the version is within TagLib 2.3.2's accepted range (`0x402` through `0x410`) and the parsed channel count is positive. TagLib assigns the raw version before validating its supported range, so checking only for a positive version would not be sufficient. This prevents default or partially populated values from a rejected/truncated initial header from being presented as parsed mode/format information.

`sampleFrames()` can return zero when the initial header uses the unknown-count sentinel and TagLib's final-index search cannot recover the total. TagLib exposes no separate validity flag for this result, so the binding preserves the accessor value and documents the ambiguity rather than inventing a count.

## APEv2 and ID3v1 operations

`WavPack::File` already exposes:

- `APETag(create)` and `ID3v1Tag(create)` for tag access and creation.
- `hasAPETag()` and `hasID3v1Tag()` for physical source-presence detection.
- `strip(File::APE)` and `strip(File::ID3v1)` for selective removal.
- `save()` for persistence.

The existing generic format registry, APE item API, ID3v1 details, common/family-scoped properties, physical presence snapshot, creation, and selective strip paths already dispatch through these APIs. This phase does not add duplicate WavPack-specific tag wrappers.

## Parallel-tag preservation

TagLib's `WavPack::File::save()` writes the ID3v1 trailer independently, then updates the APE block. When the APE block is inserted, resized, or removed, TagLib adjusts the tracked ID3v1 location by the corresponding size delta. The binding delegates to this upstream implementation and does not write either tag family itself.

The two families remain independently addressable and selectively strippable. The binding does not promise byte-for-byte identity for the entire WavPack file after a metadata save; the preservation guarantee is limited to TagLib's current behavior for maintaining the parallel metadata families.

## Capabilities

`WAVPACK_AUDIO_PROPERTIES_READ` is advertised at the format and open-session levels, including read-only sessions. Existing APE item capabilities and writable-session mutation behavior remain unchanged.

## Out of scope and upstream limitations

- Custom WavPack block or metadata-sub-block parsing/traversal.
- Direct editing of WavPack block headers or codec bitfields.
- A separate hybrid-mode flag or DSD rate-shifter value; TagLib does not expose them through `WavPack::Properties`.
- Custom APEv2/ID3v1 serialization or offset management.
- Changes to TagLib source, dependency pins, or toolchain.
