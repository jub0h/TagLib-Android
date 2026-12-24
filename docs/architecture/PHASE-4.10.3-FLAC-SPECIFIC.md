# Phase 4.10.3 — FLAC-specific metadata and properties

## Scope

This phase completes the TagLib 2.3.2 FLAC-specific session surface without
introducing a second artwork API. Existing artwork operations are already
backed by `FLAC::File::pictureList()`, `addPicture()`, `removePicture()`, and
`removePictures()` through TagLib's `PICTURE` complex-property mapping.

## Artwork integration

The public `TagSession` artwork API remains the single entry point for FLAC
pictures: `artwork()`, `getArtwork()`, `addArtwork()`, `replaceArtwork()`,
`removeArtwork()`, and `removeAllArtwork()`. The native FLAC writer uses
TagLib's picture-list implementation. No duplicate FLAC-only picture model or
mutation methods are added. Existing artwork count, per-image, aggregate, MIME,
and description budgets remain in force.

## iXML and BEXT

`TagSession.flacIXMLData` exposes the iXML payload as UTF-8 text. Assigning
`null` or an empty string removes the iXML APPLICATION block on save.
`TagSession.flacBextData` exposes BEXT as raw bytes; assigning `null` or an
empty array removes the BEXT APPLICATION block on save. Both setters require a
Context-backed writable Working Copy.

TagLib reads iXML/BEXT from either the direct `iXML`/`bext` application IDs or
the `riff` foreign-metadata representation. On save, TagLib writes the `riff`
representation. The binding does not parse or rewrite RIFF chunks itself.

The application payload includes 12 bytes of RIFF/chunk framing when TagLib
serializes these values. The binding therefore checks both `maxMetadataBytes`
and the FLAC 24-bit metadata payload ceiling before mutation. iXML additionally
uses `maxTextFieldBytes`; BEXT remains binary and is never decoded as text.

## Metadata presence

`TagSession.flacMetadataInfo` returns the five presence flags exposed by
`FLAC::File`: ID3v1, ID3v2, XiphComment, iXML, and BEXT. It returns `null` for
non-native-FLAC formats. TagLib documents these methods as reporting metadata
present in the parsed file. After in-memory changes, the flags may continue to
reflect the original on-disk state until save and reopen.

The existing `stripTag()` API already maps FLAC's selective `strip()` flags for
ID3v1, ID3v2, and XiphComment. This phase preserves that implementation.
TagLib's `FLAC::File::strip(XiphComment)` also clears the XiphComment picture
collection, so stripping XiphComment removes embedded pictures as a side
effect of TagLib's own implementation. iXML/BEXT are APPLICATION metadata
rather than tag families and are removed through their respective setters.

## FLAC audio properties

`TagSession.flacAudioProperties` exposes `bitsPerSample`, `sampleFrames`, and
the STREAMINFO MD5 `signature` from `FLAC::Properties`. The signature is
returned as a defensive copy and contains 16 bytes when TagLib provides it; an
empty array represents an unavailable signature. An all-zero 16-byte signature
is preserved as reported by TagLib and indicates that no MD5 checksum was
recorded. The property is `null` when the session is not native FLAC or TagLib
did not read audio properties.

## Session and write safety

All operations use the existing native session handle and mutex. Mutations
require a writable Working Copy, mark the session as unsaved, and invalidate
the write state if TagLib mutation or stream verification fails. `save()` and
`publish()` remain separate operations. No alternate file-opening path or
direct descriptor access is introduced.
