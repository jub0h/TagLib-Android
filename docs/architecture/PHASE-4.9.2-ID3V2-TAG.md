# Phase 4.9.2 — ID3v2 Tag

## Scope

This phase exposes a detached structural view of an existing ID3v2 tag and adds explicit ID3v2.3/2.4 selection to the session save operation where TagLib 2.3.2 provides a concrete versioned overload. Typed frame objects and frame mutation remain in phase 4.9.3.

## Public API

- `TagSession.id3v2TagInfo()` returns `Id3v2TagInfo?`; absent tags return `null`.
- `Id3v2TagInfo` reports major/revision version, the four header indicators exposed by `ID3v2::Header`, declared body and complete sizes, extended-header size when available, derived padding when the arithmetic is consistent, and ordered frame identifiers.
- `frameCount` is derived from the immutable `frameIdsInOrder` list. Repeated frame identifiers are retained.
- `Id3v2WriteVersion` and `TagSession.save(version)` request ID3v2.3 or ID3v2.4. The existing no-argument `save()` is unchanged.

## TagLib 2.3.2 boundaries

`ID3v2::Header` exposes major version, revision, unsynchronisation, extended-header presence, experimental indicator, footer presence, body size and complete size. It does not expose the raw flags byte. `ID3v2::ExtendedHeader` exposes only its parsed size. The binding does not synthesize unavailable flag bits or extended-header internals.

`ID3v2::Tag::frameList()` is used because it preserves parsed frame order. Frame identifiers are copied into owned strings; frame contents and native pointers do not cross JNI. The frame list is bounded by the session metadata-item budget.

Padding is calculated as declared body size minus parsed extended-header bytes and the sum of each frame's parsed payload size plus frame-header size. A negative or inconsistent result is represented as `null`. Padding is also reported as `null` when tag- or frame-level unsynchronisation is present or TagLib converted a frame to a different version during parsing.

The ID3v2 body uses a 28-bit synchsafe size, with a maximum representable body of `0x0FFFFFFF` bytes. The header is 10 bytes and the footer, when declared, adds 10 bytes to the complete tag size. After TagLib renders the Working Copy, the adapter checks the in-memory rendered body size and rejects an oversized result before synchronization and saved-copy validation; TagLib has already performed its render allocation at that point, so this is a publication-safety check rather than a pre-allocation ceiling.

## Versioned save support

TagLib 2.3.2 provides explicit versioned save overloads for:

| Format | Versioned save |
|---|---|
| MPEG | Yes |
| WAV | Yes |
| AIFF | Yes |
| DSF | Yes |
| FLAC | No; default v4 rendering only |
| TrueAudio | No; default v4 rendering only |

A request on another format is rejected before saving. The default `save()` path remains unchanged. MPEG retains its default all-tag duplication policy; WAV retains its all-tag save policy.

## Data-loss guards

Before any save, the adapter rejects an existing ID3v2 tag when its header declares tag-level unsynchronisation, an extended header, or a footer. TagLib 2.3.2's renderer does not serialize these structures and clears the corresponding flags. The header renderer also writes revision zero, so non-zero source revision values are normalized during save. The adapter also rejects frames with identifiers whose length is not four bytes and frames marked with tag-alter-preservation because the renderer skips them.

TagLib's ID3v2.3 downgrade path can discard frames not supported by that version. The API exposes version selection but does not promise lossless conversion of every ID3v2.4 frame.

## Format family identifiers

The structural accessor is independent of the public tag-family naming. AIFF reports its underlying tag as `ID3V2`, matching the actual `ID3v2::Tag` implementation. The legacy `AIFF_TAG` enum value remains available for source compatibility but is no longer emitted by the format snapshot.

## Verification

The patch is checked against the exact phase 4.9.1 baseline with `git apply --check` and `git diff --check`. Android compilation remains the responsibility of the project's GitHub Actions workflow.
