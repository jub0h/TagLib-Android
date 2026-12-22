# Phase 4.7.3 — Tags and Tag Unions

## Scope

This phase exposes tag-family identity through the common Android API. It does
not flatten multiple `TagLib::Tag` objects into one metadata map. In TagLib
2.3.2, `TagUnion::properties()` selects the first non-empty tag, so the
family-aware operations below resolve a concrete tag object and call its
`Tag` interface directly.

The implementation uses the format-specific accessors (`ID3v1Tag`,
`ID3v2Tag`, `APETag`, `xiphComment`, `InfoTag`, and the format's single-tag
accessor) instead of relying on `TagUnion` slot positions. This avoids making
the public contract depend on an internal ordering detail.

## Public API

`AudioFormatInfo` reports three separate sets:

- `presentTagTypes`: families detected when the native session was opened.
- `availableTagTypes`: families that the active TagLib parser can address.
- `strippableTagTypes`: families with a verified selective strip operation in
  the concrete TagLib 2.3.2 file class.

`TagSession.tagSnapshots()` returns one immutable `AudioTagSnapshot` per
available family. A snapshot contains that family's common properties,
unsupported-data identifiers, complex-property keys, and
`presentInSource`. The snapshot is detached and does not combine sibling tags.

`TagSession.hasTag(type)` checks current presence in the parsed Working Copy.
`createTag(type)` obtains or creates the in-memory tag object where the
format-specific accessor supports it. An empty object is not guaranteed to be
serialized until metadata is added and `save()` is called.
`stripTag(type)` is available only for a family listed in
`strippableTagTypes`.

The typed overloads of `properties`, `setProperties`, `updateProperties`,
`mergeProperties`, `removeProperties`, `removeUnsupportedProperties`,
`complexPropertyKeys`, `complexProperties`, and `setComplexProperties`
operate on the selected concrete `TagLib::Tag`. Existing untyped methods keep
their previous `TagLib::File` behavior.

## TagLib 2.3.2 family matrix

| Format | Available families | Selective strip |
|---|---|---|
| MPEG | ID3v1, ID3v2, APEv2 | All three |
| FLAC | Xiph Comment, ID3v1, ID3v2 | All three |
| Ogg Vorbis, Opus, FLAC, Speex | Xiph Comment | Not exposed |
| MP4 | MP4 Item List | MP4 Item List |
| APE | APEv2, ID3v1 | Both |
| ASF | ASF Tag | Not exposed |
| WAV | ID3v2, RIFF INFO | Both |
| AIFF | AIFF Tag (ID3v2 implementation) | Not exposed |
| DSF | ID3v2 | Not exposed |
| MPC | APEv2, ID3v1 | Both |
| TrueAudio | ID3v1, ID3v2 | Both |
| WavPack | ID3v1, APEv2 | Both |
| Shorten | None | None |

MPC's ID3v2 header is deliberately not exposed as an independently readable
family: TagLib 2.3.2 can strip that header through its file flags but does not
provide an ID3v2 tag accessor for it. The implementation therefore does not
advertise it as available or selectively strippable.

ASF, AIFF, DSF, and Ogg implementations expose a single tag object but do not
provide a verified selective strip method in their public file APIs. They are
therefore not included in `strippableTagTypes`.

Ogg Opus, Vorbis, and Speex may return a null comment object when the source has
no comment packet. Their public `tag()` accessor does not create that object;
TagLib creates it internally during `save()`. Since the public API has no
family accessor through which to populate a new comment before saving,
`createTag(XIPH_COMMENT)` fails safely for those absent-comment files. Existing
Xiph comments remain readable and writable. Ogg FLAC constructs an empty
Xiph-comment object during parsing and can expose it directly.

## Mutation and persistence

Family-specific PropertyMap operations use `TagLib::Tag::properties()` and
`TagLib::Tag::setProperties()` on the selected tag. Partial updates and merges
are calculated from that tag's own property map. Unsupported-data removal is
validated against that same tag's `unsupportedData()` list.

Complex-property operations likewise use the selected tag's
`complexPropertyKeys()`, `complexProperties()`, and `setComplexProperties()`.
The existing recursive Variant transport and resource budgets from phase
4.7.2 remain in force.

Mutations require the writable Working Copy and remain pending until
`TagSession.save()`. `stripTag` delegates to the format-specific TagLib strip
flag. If a native mutation throws after it may have changed parser state, the
session is marked untrusted and rejects subsequent operations, matching the
existing fail-closed write policy. Publication remains a separate operation.

## Compatibility and boundaries

The existing `AudioTag` interface is unchanged. New methods are concrete
`TagSession` methods, so external implementations of `AudioTag` do not acquire
new abstract obligations. The original untyped APIs and their TagLib
`TagUnion` selection behavior are unchanged.

No artwork-specific public API, format-specific raw frame/item APIs, test
suite changes, CI workflow changes, or write-transaction orchestration from
phase 4.7.4 are included.
