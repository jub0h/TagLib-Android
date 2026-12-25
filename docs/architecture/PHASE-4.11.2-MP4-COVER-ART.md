# Phase 4.11.2 — MP4 Cover Art

## Scope

This phase exposes a format-specific Kotlin view of the MP4 `covr` item backed
by TagLib 2.3.2 `TagLib::MP4::CoverArt`. It builds on phase 4.11.1's detached
`CoverArtListValue` and native `NativeMp4CoverArt` transport instead of adding a
second JNI representation for the same TagLib values.

The API reads ordered images, replaces the collection, appends an image,
replaces or removes an indexed image, and explicitly removes the entire `covr`
item. Mutations affect the session Working Copy and are persisted by the
existing save operation or `TagWriteTransaction`'s single save.

## Public model

`Mp4CoverArt` contains:

- `format`: the existing `Mp4CoverArtFormat` enum, mapped to TagLib's native
  `MP4::CoverArt::Format` values (`JPEG`, `PNG`, `BMP`, `GIF`, and `Unknown`).
- `data`: a defensive copy of the original image bytes.
- `sizeBytes`: the byte count of the payload.
- `mimeType`: a conventional derived MIME type for recognized formats, or
  `null` for `Unknown`.

TagLib's `MP4::CoverArt` stores only the format enum and byte payload. It does
not store a MIME string, description, picture category, dimensions, or image
properties. The derived MIME value is not persisted as an independent field.
No image decoding or validation against the declared format is performed.

Existing empty image payloads remain readable as detached snapshots. The
write-validation path rejects empty payloads, because newly written cover art
must contain at least one byte.

## Public operations

`TagSession` exposes:

- `mp4CoverArt()` — returns detached images in the order held by TagLib's
  `CoverArtList`.
- `setMp4CoverArt(coverArts)` — replaces the complete collection; an empty list
  explicitly removes `covr`.
- `addMp4CoverArt(coverArt)` — appends one image.
- `replaceMp4CoverArt(index, coverArt)` — replaces one image at its current
  collection index.
- `removeMp4CoverArt(index)` — removes one image at its current index.
- `removeAllMp4CoverArt()` — removes the complete `covr` item, including an
  opaque or uninterpretable item retained by the phase 4.11.1 factory.

The indexed operations reject negative or out-of-range indices. The API does
not deduplicate identical images or reorder the collection.

The same operations are available in `TagWriteTransaction`, allowing callers
to combine MP4 cover-art changes with other supported mutations before one
save. Transaction outcomes report an operation as `NOT_APPLIED` when an
existing opaque `covr` value prevents a non-empty typed update.

## Typed item interoperability and opaque-data safety

The specialist API reads `covr` through `NativeSessionAdapter.mp4Item()` and
converts its existing `CoverArtListValue` into `Mp4CoverArt`. Writes build a
`CoverArtListValue` and reuse `NativeSessionAdapter.setMp4Item()` and the
phase 4.11.1 native ItemFactory, operation, DTO, and JNI path.

If TagLib-Android preserved `covr` as an opaque or otherwise uninterpretable
item, `mp4CoverArt()` throws `IllegalStateException` and directs callers to
inspect `mp4Item("covr")`. A non-empty complete replacement, append, indexed
replacement, or indexed removal does not overwrite that item. These operations
return `false` (or `NOT_APPLIED` in a write transaction) when the current `covr`
value is opaque. An explicit empty collection or `removeAllMp4CoverArt()` is a
user-directed removal and removes the complete item.

The common artwork API remains interoperable with a valid typed `CoverArtList`.
TagLib's `MP4::Tag::complexProperties("PICTURE")` maps the native enum to a
conventional MIME string and maps recognized MIME values back to the native
enum. For `Unknown`, TagLib produces `image/`; the specialist model instead
reports `mimeType == null` to avoid presenting that incomplete string as a
valid MIME type. Common artwork writes are prevented from replacing an opaque
or uninterpretable `covr` item. An explicit empty common `PICTURE` collection
continues to mean removal.

The `MP4::ItemMap` still stores one entry per key. Repeated `covr` atoms with
the same key cannot be guaranteed to survive TagLib parsing and saving. Other
custom atoms outside `ilst` can be inspected through phase 4.11.4, but that
phase does not add generic custom-atom mutation.

## Resource limits

The Kotlin preflight and the existing native MP4 item mutation path enforce:

- `maxArtworkCount` for the number of images;
- `maxArtworkBytes` for each image;
- `maxTotalArtworkBytes` for the aggregate image payload;
- `maxMetadataBytes` for the key and image payloads;
- `maxTextFields` for item/list cardinality;
- existing bounded JNI array and native allocation checks.

The native item mutation validates the resulting item map against the session
budgets, not only the new images. Parser-side allocations that occur before
TagLib invokes the custom ItemFactory remain subject to the existing parser
limits and the documented TagLib allocation boundary; this phase does not claim
a new pre-allocation cover-art ceiling.

## Capability reporting

This phase reuses the existing MP4 item and embedded-picture capability
identifiers. It does not introduce new capability names. MP4 format and session
capability sets continue to be intersected by the public `AudioFormatInfo`
contract, so write operations are not advertised on read-only sessions.

## Boundaries

- Phase 4.11.3 now provides the Nero and QuickTime chapter APIs.
- Phase 4.11.4 provides bounded, read-only MP4 atom-tree inspection and
  selected leaf-payload reads. It does not provide generic atom editing or
  custom-atom mutation outside the specialized APIs.
- Phase 4.11.5 remains responsible for MP4 technical properties and structured
  STEM interpretation.
## Phase 4.11.5 integration update

The `covr` item is part of the `ilst` metadata removed by `stripTag(MP4_ITEM_LIST)`. Before stripping, the binding validates the complete `moov/udta/meta` child set because TagLib 2.3.2 removes the whole `meta` atom rather than only `ilst`; unknown direct `meta` children cause the operation to fail closed.
