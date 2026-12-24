# Phase 4.10.1 — XiphComment

## Scope

This phase exposes the parser's XiphComment vendor identifier and field count
through an immutable Kotlin snapshot. Existing `PropertyMap` operations remain
the common API for multivalue text comments, selective updates, merging, and
removal. Existing complex-property operations remain responsible for
`METADATA_BLOCK_PICTURE` artwork.

## Public API

`TagSession.xiphCommentInfo` returns `XiphCommentInfo?` with:

- `vendorId`: the UTF-8 vendor identifier returned by TagLib 2.3.2. It is
  read-only because `Ogg::XiphComment` does not expose a public vendor setter.
- `fieldCount`: the value returned by `Ogg::XiphComment::fieldCount()`. TagLib
  counts both textual field values and embedded picture records.

The property is a detached snapshot. It does not create a tag during the
query. A null result means the active parser did not expose an XiphComment
object. Some Ogg parsers maintain an in-memory comment object even when the
source has no persisted comment packet; use `formatInfo.presentTagTypes` or
`hasTag(AudioTagType.XIPH_COMMENT)` to determine source presence.

## Text comments

Text comments continue to use the existing `PropertyMap`-backed APIs:

- `properties()` reads multivalue fields.
- `setProperties()` replaces the complete common property set.
- `updateProperties()` replaces or removes only supplied keys.
- `mergeProperties()` appends supplied values to existing keys.
- `removeProperties()` removes only selected keys.

TagLib normalizes parsed Xiph keys to uppercase. Repeated values remain lists;
unknown and non-standard keys are not filtered by the Android wrapper. Invalid
keys are reported through the existing unhandled-property result.

## Artwork and limits

`PICTURE` remains exposed through the existing complex-property/artwork APIs.
The Xiph field count includes picture records, while the native snapshot query
checks textual metadata against `maxTextFieldBytes`, `maxTextFields`, and
`maxMetadataBytes`, and checks the picture count against `maxArtworkCount`.
Artwork byte and descriptive-text budgets continue to be enforced by the
existing artwork retrieval and mutation paths.

## Supported parser families

The common `XIPH_COMMENT` tag family is available for native FLAC, Ogg Vorbis,
Ogg Opus, Ogg Speex, and Ogg FLAC where the corresponding TagLib parser exposes
it. Their codec properties and container-specific APIs remain outside this
phase.
