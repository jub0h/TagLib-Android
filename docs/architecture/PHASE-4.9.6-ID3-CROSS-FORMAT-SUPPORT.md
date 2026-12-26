# Phase 4.9.6 — ID3 Cross-Format Support

## Scope

This phase closes the ID3v1/ID3v2 integration across the formats admitted by
TagLib-Android. It reuses the existing native tag accessors, frame APIs,
property snapshots, and save paths; it does not add a parser or copy TagLib
source files into this repository.

## ID3 family coverage

| Format | ID3v1 | ID3v2 | Public family identifiers |
|---|---|---|---|
| MPEG | Supported | Supported | `ID3V1`, `ID3V2` |
| WAV | Not applicable | Supported | `ID3V2` |
| AIFF | Not applicable | Supported | `ID3V2` |
| DSF | Not applicable | Supported | `ID3V2` |
| TrueAudio | Supported | Supported | `ID3V1`, `ID3V2` |
| DSDIFF | Not admitted by the Android adapter | Not admitted by the Android adapter | None |

The family identifier describes the actual metadata representation. AIFF's
underlying TagLib object is `ID3v2::Tag`, so its available and present family
is now reported as `ID3V2`. `AudioTagType.AIFF_TAG` is retained as a legacy
enum constant for source compatibility, but new snapshots do not emit it.

DSF also uses an ID3v2-backed tag. TagLib 2.3.2 does not expose a separate
`hasID3v2Tag()` method for DSF; the adapter reports a present source tag when
its parsed frame list is non-empty. An empty physical DSF ID3v2 block therefore
cannot be distinguished from the parser's empty tag object through the public
API used here. `createTag(ID3V2)` explicitly marks a new in-memory DSF tag so
shared frame creation can add its first frame without source metadata.

## Structural and frame APIs

The existing ID3v2 structural snapshot and generic/typed frame operations are
shared by MPEG, FLAC, WAV, AIFF, DSF, and TrueAudio. ID3v1 detail and genre
operations remain limited to formats whose TagLib file classes expose ID3v1
accessors: MPEG, FLAC, APE, MPC, TrueAudio, and WavPack.

WAV's `ID3v2Tag()` accessor always returns a valid tag object, even when the
source file has no ID3 chunk. Presence checks now consult
`hasID3v2Tag()` (or a non-empty in-memory tag) before returning an ID3v2
structural snapshot. This prevents an absent WAV tag from being represented
as an existing empty source tag while still allowing newly-created in-memory
metadata to be inspected before saving.

AIFF similarly provides an always-valid tag object and a separate
`hasID3v2Tag()` check. Its family accessor maps explicitly to that ID3v2 tag.

## Save and strip boundaries

The existing save path remains format-specific:

- MPEG, WAV, AIFF, and DSF expose version-selectable ID3v2.3/2.4 saves.
- TrueAudio uses its default save operation; TagLib 2.3.2 does not expose a
  version-selectable overload for it.
- ID3v1 remains part of the normal MPEG/TrueAudio save behavior where present.

Selective strip remains exposed only where the adapter has a verified
format-specific operation. MPEG, FLAC, WAV, AIFF, DSF, and TrueAudio have
ID3-aware strip paths. AIFF and DSF remove frames through the public
`ID3v2::Tag::removeFrame()` API and delegate physical metadata removal to their
concrete TagLib save implementations.

## DSDIFF boundary

TagLib 2.3.2 contains a DSDIFF parser and an ID3v2-backed tag implementation,
but TagLib-Android does not admit `DSDIFF` as an `AudioFormat`, does not
construct a `DSDIFF::File`, and does not expose a DSDIFF session. DSDIFF is
therefore documented as unsupported by the Android adapter in this phase.
Adding it requires a dedicated format-admission and parser-integration phase.

## Compatibility and non-goals

- No TagLib source files are copied into TagLib-Android.
- No new format detector or DSDIFF support is introduced.
- The legacy `AIFF_TAG` enum entry is not removed or renumbered.
- Existing ID3 frame models and codecs are unchanged.
- Existing save-version restrictions and data-loss guards are unchanged.

## Verification

The native family mapping and WAV absent-tag handling were reviewed against
TagLib 2.3.2's AIFF, WAV, DSF, and TrueAudio public headers and implementations.
The unified patch is checked with `git apply --check` and `git diff --check`.
Android compilation remains the responsibility of GitHub Actions.
