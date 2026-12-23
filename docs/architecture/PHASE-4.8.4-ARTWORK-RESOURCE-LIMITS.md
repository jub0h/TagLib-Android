# Phase 4.8.4 — Artwork Resource Limits

## Scope

This phase hardens artwork mutation and detached artwork snapshots without
adding image decoding, image conversion, or a new dependency. Artwork remains
an opaque byte payload accompanied by untrusted metadata.

## Session budgets

`ResourceLimits` now includes two additional byte ceilings:

| Limit | SAFE_DEFAULTS | Absolute maximum |
|---|---:|---:|
| `maxArtworkBytes` | 8 MiB | 32 MiB |
| `maxArtworkCount` | 16 | 256 |
| `maxTotalArtworkBytes` | 24 MiB | 64 MiB |
| `maxArtworkMimeBytes` | 127 bytes | 1 KiB |
| `maxArtworkDescriptionBytes` | 64 KiB | 1 MiB |

The MIME and description ceilings are appended after the existing grouped
resource-policy constructor parameters, preserving the order of the previous
source, text, artwork, container, compression, and scan parameters. JNI
receives and independently validates both new primitive limits when opening a
session.

Artwork data is also charged against `maxMetadataBytes` when it is transported
as a complex-property input. Existing per-image, count, aggregate, general text,
and container limits continue to apply.

## Input and mutation validation

`ArtworkInput` rejects empty data and validates MIME syntax, valid UTF-16 text,
NUL exclusion, and absolute MIME/description byte ceilings before taking its
owned payload copy. The session adapter then validates the session-specific
limits before building JNI transport objects.

Generic `PICTURE` complex-property writes receive the same write-side checks:

- Every record must contain non-empty binary data.
- An optional MIME field must be a string within the artwork-specific and
  general text limits. The generic `PICTURE` path preserves absent/non-standard
  native MIME values, including TagLib's `image/` marker for an unknown MP4
  cover format.
- `ArtworkInput` separately requires a syntactically valid `image/<subtype>`
  MIME string.
- An optional description must be a string and fit both the artwork-specific
  and general text limits.
- Per-image, count, aggregate artwork bytes, metadata bytes, and container
  budgets are checked before JNI transport.
- Native code repeats the artwork-specific checks after JNI conversion and
  before calling TagLib's format-specific setter.

Read-side validation deliberately permits an existing zero-length picture
payload and does not require its MIME string to match the write-side syntax.
This allows malformed legacy metadata to remain inspectable. A replacement
write validates the complete resulting collection; therefore an untouched
malformed record can prevent a partial replacement from being applied. Calling
`removeAllArtwork()` remains the explicit way to remove the complete collection.

Duplicate pictures are preserved in their original order. No byte-based
deduplication is performed because equal image payloads can have different
picture types or descriptions. Unknown picture categories continue to map to
`PictureType.UNKNOWN`, with their original native string retained in
`ArtworkInfo.nativeType`.

## Copy boundaries

`ArtworkInput` retains one owned copy at construction and exposes defensive
copies through its public `data` property. Its internal mutation conversion
makes one owned copy for `ComplexValue.BytesValue`; the JNI transport DTO then
owns its own byte-array clone. This removes redundant intermediate Kotlin
copies without exposing the immutable input's backing array.

For indexed reads, the JNI-created byte array is adopted by the internal
`EmbeddedPicture` snapshot rather than copied immediately a second time. The
public `EmbeddedPicture.data` accessor remains defensive.

Metadata-only artwork enumeration and save preflight no longer retain a second
vector of native picture payloads. Indexed extraction retains only the
requested picture in its detached native result rather than retaining every
picture in the file. These paths still use TagLib's normalized
`complexProperties("PICTURE")` result, which itself materializes picture
payloads; the bridge does not claim zero-copy parsing or zero-copy metadata
enumeration.

## TagLib parser allocation boundary

The artwork budgets are enforced after TagLib has parsed the relevant picture
structures and produced normalized picture values. TagLib 2.3.2 currently
materializes image bytes in its format handlers:

- ID3v2 APIC exposes the frame's picture `ByteVector`.
- FLAC `Picture` parses and stores its picture `ByteVector`.
- Ogg Xiph comments Base64-decode `METADATA_BLOCK_PICTURE` before parsing the
  FLAC picture block (and also accept the legacy `COVERART` payload).
- ASF `Picture::parse` extracts the declared picture byte range into a stored
  byte vector.
- MP4 `covr` is represented as `CoverArt` values containing image bytes.

Consequently, `maxArtworkBytes`, `maxArtworkCount`, and
`maxTotalArtworkBytes` bound the accepted artwork snapshot, mutation transport,
and subsequent native operations, but cannot retroactively prevent every
allocation made inside TagLib while parsing a source file. Existing file-size,
single-read, container, and compression budgets remain independent parser-side
defenses. A hard per-picture pre-allocation ceiling would require targeted
upstream parser instrumentation or a maintained TagLib patch; this phase does
not claim such a guarantee.

## No image decoding

The library does not decode image contents, verify that bytes match their MIME
type, infer dimensions, convert formats, or rewrite image bytes. Positive
caller-supplied dimensions remain metadata only. TagLib-reported MIME,
description, dimensions, and picture categories remain untrusted file data.
