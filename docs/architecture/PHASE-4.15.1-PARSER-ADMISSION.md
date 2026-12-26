# Phase 4.15.1 — DSDIFF and Tracker Parser Admission

## 1. Scope

This phase connects native parser admission and common audio-property snapshots for five TagLib 2.3.2 formats:

- DSDIFF (`DSDIFF::File`)
- ProTracker-compatible MOD (`Mod::File`)
- Impulse Tracker (`IT::File`)
- ScreamTracker 3 (`S3M::File`)
- Extended Module (`XM::File`)

The native and Kotlin format identifiers are connected, and the common `AudioProperties` snapshot remains available after a successful open. This phase does not expose common tag maps, tag-family presence, artwork, typed format metadata, module structures, mutation, strip, or save for these formats. Those operations belong to later roadmap phases.

## 2. Build configuration and upstream APIs

TagLib 2.3.2 already includes DSDIFF in the enabled `WITH_DSF` source group and MOD, IT, S3M, and XM in the enabled `WITH_MOD` source group. The Android CMake configuration already enables both gates, so this phase does not modify CMake, the TagLib revision, or the native toolchain.

`DSDIFF::File` provides `isSupported(IOStream*)`. Tracker parser classes do not share a static `isSupported(IOStream*)` entry point, so the binding supplies conservative probes before constructing the corresponding upstream parser. All probes use `CheckedFdIOStream`; reads and seeks remain subject to the configured per-session scan budgets.

## 3. Detection probes

### 3.1 DSDIFF

The probe requires at least 28 physical bytes, reads only the 16-byte root header, and checks:

- The first four bytes are `FRM8`.
- The form type at offset 12 is `DSD `.
- The big-endian form size is at least 16 and exactly equals the physical file length minus the 12-byte FORM header.

The exact root-size check is intentionally conservative. It rejects unexplained trailing bytes rather than allowing TagLib's root-chunk traversal to interpret data beyond the declared DSDIFF form. After admission, `DSDIFF::File::isValid()` remains the final parser validity check.

### 3.2 Impulse Tracker (IT)

The probe reads the fixed 192-byte header, requires `IMPM`, and verifies that the complete order list and the four-byte instrument/sample/pattern offset tables fit in the physical file:

`192 + orderLength + 4 * (instrumentCount + sampleCount + patternCount)`

All values are read as unsigned little-endian fields from the TagLib 2.3.2 IT header layout. The upstream parser subsequently validates referenced instrument/sample records and the full file structure.

### 3.3 ScreamTracker 3 (S3M)

The probe reads the fixed 96-byte header and requires marker bytes `0x1A, 0x10` at offsets 28–29 and `SCRM` at offset 44. It verifies that the order list and two-byte sample/pattern pointer tables fit:

`96 + orderLength + 2 * (sampleCount + patternCount)`

The upstream parser remains responsible for validating referenced sample headers and remaining structure.

### 3.4 Extended Module (XM)

The probe reads the 64-byte fixed header and accepts either the normal 17-byte `Extended Module: ` signature or the all-zero 17-byte signature documented by TagLib for stripped XM files. The escape byte at offset 37 must be `0x1A` or zero. The little-endian header size at offset 60 must be at least four bytes and must fit within the physical file beginning at offset 60.

The upstream parser subsequently validates pattern and instrument structures. Its reads and seeks are bounded by the session scan limits.

### 3.5 MOD

TagLib's `Mod::File` falls back to a 15-sample NoiseTracker interpretation for every unknown four-byte marker. That fallback is too permissive for automatic format admission, so the binding accepts only explicit 31-sample marker families recognized by TagLib:

- `M.K.`, `M!K!`, `M&K!`, and `N.T.` (four channels)
- `CD81` and `OKTA` (eight channels)
- `FLTn` and `TDZn` markers with a channel digit from 1 through 9
- `nCHN` markers with a channel digit from 1 through 9
- two-digit `nnCH` and `nnCN` markers with a non-zero channel count

The probe reads the fixed 134-byte trailer beginning at offset 950, validates a song length from 1 through 128, rejects active order entries above 127, and verifies that the minimum pattern-data region is present:

`1084 + (maximumActivePattern + 1) * 64 * channelCount * 4`

Markerless 15-sample NoiseTracker files are deliberately not admitted in this phase. The remaining parser checks are delegated to TagLib.

## 4. Parser ordering and stream failure behavior

DSDIFF is probed before other format parsers because its root marker is explicit. IT, S3M, and XM are probed before MOD. MOD is probed before MPEG because its four-byte tracker identifiers can otherwise collide with broad MPEG frame-sync heuristics. Existing parser precedence for the previously admitted formats is retained.

Both standard TagLib recognizers and custom probes check `hasError()` and `resourceLimitExceeded()`. A scan-budget failure is propagated as a resource-limit failure rather than being treated as a signature mismatch. Newly constructed parser objects are checked again for stream errors/resource-limit exhaustion before being returned. The open-session path still requires the parser to be open and valid and requires a non-null common `AudioProperties` object.

## 5. Native/Kotlin format identity

The native `Format` enum appends `DSDIFF`, `MOD`, `IT`, `S3M`, and `XM` after the existing values, preserving all previous native enum ordinals. The Kotlin `AudioFormat` enum appends `DSDIFF`; tracker enum values were already present and retain their ordinals.

MIME values are:

| Format | MIME type |
|---|---|
| DSDIFF | `audio/x-dsdiff` |
| MOD | `audio/x-mod` |
| IT | `audio/x-it` |
| S3M | `audio/x-s3m` |
| XM | `audio/x-xm` |

## 6. Metadata and mutation boundary

The upstream parsers expose non-null `tag()` objects for some of these formats, including typed or stub tag objects. That pointer alone is not a safe public metadata contract. Until the later format-specific phases are complete:

- Format and session capability sets remain empty for these formats.
- `availableTagTypes`, `presentTagTypes`, and `strippableTagTypes` remain empty.
- Common `PropertyMap`/tag snapshots, tag-scoped and file-scoped complex-property reads, and artwork reads are rejected.
- `hasWritableTagSession()` is false, and `ensureWritable()` rejects mutation.
- Generic save, explicit versioned save, tag creation, strip, and publication are not enabled.
- Common `AudioProperties` (duration, bitrate, sample rate, and channels) remain available through the existing read-only audio-property snapshot path.

This deliberately avoids advertising generic metadata support before each format's tag model and write guarantees have been audited. Phase 4.15.2 handles DSDIFF structures; phases 4.15.3–4.15.4 handle tracker common metadata and format-specific properties/capabilities.

## 7. Limitations

- DSDIFF's strict declared-root-size check may reject files with trailing bytes outside the declared FORM size. This is intentional fail-closed admission.
- Markerless 15-sample NoiseTracker MOD files are not admitted because TagLib's fallback marker handling is not discriminating enough for safe automatic detection.
- The fixed-header probes do not replace full parsing. TagLib's `isValid()` result, stream checks, and session scan budgets remain mandatory.
- No claim is made that all malformed inputs are rejected before the upstream parser begins; safety relies on the bounded stream abstraction and the upstream parser's validity result as well as the preflight checks.
- This phase does not add regression fixtures or claim an Android/NDK build result. The project build remains subject to GitHub Actions validation.

## 8. Files changed

The implementation updates parser dispatch, native format identity, format capability/tag registries, generic read/write rejection boundaries, and architecture inventories. No TagLib source, Gradle configuration, CMake configuration, dependency pin, or NDK toolchain setting is changed.
