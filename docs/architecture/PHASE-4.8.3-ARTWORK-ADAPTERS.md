# Phase 4.8.3 — Format-Specific Artwork Adapters

## Scope

This phase adds a format-level artwork descriptor and a dedicated MPEG
ID3v2/APIC path. Existing common artwork models and operations remain the
public baseline. The general typed ID3 frame, FLAC metadata-block, ASF
attribute, and MP4 item APIs remain outside this phase.

## MPEG / ID3v2

MPEG artwork reads and writes are now routed through `MPEG::File::ID3v2Tag`
and its `PICTURE` complex-property implementation. This avoids `TagUnion`'s
combined picture view and prevents an artwork mutation from being broadcast to
ID3v1 or APE tag families. The adapter creates ID3v2 when needed and replaces
only APIC frames through TagLib's `ID3v2::Tag::setComplexProperties` path.

The upstream APIC implementation supports MIME type, description, picture
type, and text encoding. TagLib's normalized complex-property setter does not
carry the original APIC text encoding, so this phase does not claim to preserve
that value during mutation. The descriptor reports that APIC has this native
field, not that the common API exposes or round-trips it.

## Other native representations

The active parser's existing `PICTURE` complex-property implementation
continues to delegate to the corresponding TagLib representation:

- FLAC: `FLAC::Picture` metadata blocks.
- Ogg Vorbis, Opus and Speex: `Ogg::XiphComment` pictures backed by
  `FLAC::Picture`.
- ASF: repeated `WM/Picture` attributes converted through `ASF::Picture`.
- MP4: the `covr` item represented by `MP4::CoverArt`.
- APE: conventional `COVER ART (FRONT)` and `COVER ART (BACK)` binary items;
  this binding does not expose a verified APE artwork adapter, so mutation
  remains disabled.

MP4's native cover-art representation preserves only image format and bytes;
its normalized complex-property mapping does not preserve description, picture
type, or dimensions. ASF and ID3v2 do not provide the FLAC dimension fields.

## Public descriptor

`ArtworkFormatDetails` and `ArtworkStorageFormat` describe the storage adapter,
which metadata fields the representation carries, whether multiple pictures
are represented, any known maximum count, and whether this binding has a
verified format-level mutation adapter. `TagSession.artworkFormatDetails()`
returns a format-level descriptor; it is not a validation of individual image
bytes or a promise that unsupported metadata will survive a round trip.

## Capabilities

MPEG artwork mutation is enabled only through ID3v2 APIC. Existing verified
FLAC, Xiph, ASF and MP4 capabilities remain unchanged. Ogg FLAC, APE and the
remaining formats continue to have artwork mutation disabled.

## Deferred

This phase does not expose arbitrary ID3v2 frames, APIC text-encoding control,
full FLAC picture-block objects, ASF attribute collections, MP4 atoms/items,
image decoding, or conversion between image formats. Resource-policy changes
remain in phase 4.8.4.
