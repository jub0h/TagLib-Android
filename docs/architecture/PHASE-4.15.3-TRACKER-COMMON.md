# Phase 4.15.3 — Tracker Common Metadata

## Scope

This phase connects TagLib 2.3.2's shared `Mod::Tag` common metadata surface for MOD, IT, S3M, and XM. It reuses the existing `AudioTag`, `PropertyMap`, `TagSession`, Working Copy, and save lifecycle. It adds no separate public model because the four parsers share the same `Mod::Tag` contract and the existing `AudioTagType.TRACKER_METADATA` identifier already represents that family.

## Common tag map

`Mod::Tag::properties()` exposes `TITLE` and `COMMENT`; `TRACKERNAME` is included when non-empty. `Mod::Tag::setProperties()` accepts only the first value for each recognized key and reports extra values and unsupported keys as unhandled. Artist, album, genre, year, and track are not implemented: getters return empty/zero values and setters are no-ops. The binding therefore advertises `COMMON_TAG_READ` and `COMMON_TAG_WRITE`, but not `MULTI_VALUE_PROPERTIES`.

`TRACKER_METADATA` is intrinsic to each module header. It is listed by `availableTagTypes()` and represented in `tagSnapshots()`, but it cannot be separately created. TagLib provides no physical family-presence flag for these module files, so `presentInSource` is inferred from non-empty persisted fields: title/comment for MOD, IT, and S3M, plus the persisted tracker-name field for XM. The parser-derived MOD/IT/S3M tracker name is not treated as persisted metadata. TagLib provides no family-specific strip operation for these modules, so `strippableTagTypes()` remains empty and `stripTag(TRACKER_METADATA)` is rejected.

## Field and persistence semantics

| Format | Persisted title | COMMENT mapping | TRACKERNAME |
|---|---|---|---|
| MOD | 20-byte title field | Newline-delimited instrument names, each stored in a 22-byte field; omitted names are cleared | Derived from the module marker; read-only |
| IT | 25-byte title plus NUL | Lines map to instrument names, then sample names; remaining lines become the message, limited to 7999 bytes plus NUL | Derived as `Impulse Tracker`; read-only |
| S3M | 27-byte title plus NUL | Newline-delimited sample names, each stored in a 27-byte field; omitted names are cleared | Derived as `ScreamTracker III`; read-only |
| XM | 20-byte title | Lines map to instrument/sample-name fields, up to the size declared by the module headers (at most 22 bytes per slot) | 20-byte tracker-name header field; writable |

**Important:** For all four formats, `COMMENT` is not an independent free-form comment. It is TagLib's multiline projection of module names; IT additionally appends the module message. Writing or clearing COMMENT can overwrite or clear instrument/sample names. This semantic is documented on the public `AudioTag.comment` property.

MOD/IT/S3M `TRACKERNAME` is parsed from format markers and is not serialized by their `save()` implementations. The native adapter rejects attempts to change/remove it and preserves it when callers replace or partially mutate the common property map. XM stores the tracker name in its file header and supports writing it.

## Save behavior and upstream documentation discrepancy

The public headers contain Doxygen notes stating that saving tracker tags is unsupported. The actual TagLib 2.3.2 source implementations of `Mod::File::save()`, `IT::File::save()`, `S3M::File::save()`, and `XM::File::save()` do write the limited fields described above. This phase relies only on those concrete source implementations and exposes no broader metadata guarantee. A failed save follows the library's existing failed-write invalidation policy.

## Capabilities and restrictions

- `COMMON_TAG_READ` is advertised for all four formats and available in read-only and writable sessions.
- `COMMON_TAG_WRITE` is advertised at format level; it is available in a session only when a writable Working Copy exists.
- `MULTI_VALUE_PROPERTIES` is not advertised. Additional values are returned as unhandled by TagLib.
- Artwork and complex properties remain unsupported; tracker `PICTURE` is not exposed.
- No ID3v1, ID3v2, APEv2, Xiph, or other separate tag family is invented.
- `createTag(TRACKER_METADATA)` is rejected because the metadata is intrinsic to the module header.
- `strippableTagTypes()` remains empty. Clearing fields through common-property writes is not equivalent to stripping a separate tag family.
- `TRACKERNAME` is immutable for MOD/IT/S3M and writable only for XM.
- Format-specific module properties, patterns, instruments, samples, channels, orders, and effects remain out of scope for phase 4.15.4.

## Implementation boundary

The native registry dispatches the existing concrete `File::tag()`, `File::properties()`, `File::setProperties()`, and `File::save()` APIs. No custom tracker parser, module serializer, artwork adapter, strip implementation, or TagLib source modification is added.
