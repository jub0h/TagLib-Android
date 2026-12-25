# Phase 4.11.1 — MP4 Tag and Items

## Scope

This phase exposes detached typed access to `TagLib::MP4::Tag::itemMap()`.
The public `TagSession` API can enumerate items, look up one item by key,
inspect the ItemFactory handler selected for a key, create or replace an item,
and remove an item. Mutations affect the session Working Copy and are persisted
only by the existing save operation or a write transaction that performs one
save.

The item map is TagLib's abstraction, not a byte-for-byte listing of every MP4
atom. It includes the standalone `stem` item when the MP4 tag parser finds one
under `moov/udta/stem`. Items nested under `moov/udta/meta/ilst` are represented
by their TagLib item-map keys. The map is ordered by key, not by original atom
order.

## Public API

The public models are:

- `Mp4Item`: item key, detached value, atom data type, and stable handler enum.
- `Mp4ItemType`: the represented TagLib item value type.
- `Mp4ItemHandler`: stable names for TagLib ItemFactory handlers.
- `Mp4ItemValue`: a sealed value hierarchy for booleans, signed integers,
  integer pairs, unsigned bytes, unsigned 32-bit integers, signed 64-bit
  integers, string lists, binary lists, cover-art lists, raw STEM bytes, and
  opaque uninterpreted payloads.
- `Mp4CoverArtValue` and `Mp4CoverArtFormat`: detached cover-art bytes and the
  encoding identifiers exposed by TagLib 2.3.2.

All byte arrays are defensively copied when entering or leaving the public
models. `UInt` is represented by Kotlin `Long` and validated in the inclusive
range `0..0xFFFF_FFFF`. `Byte` is represented by Kotlin `Int` and validated in
`0..255`. TagLib's `Int` and `IntPair` handlers serialize signed 16-bit values,
so writes are restricted to `Short.MIN_VALUE..Short.MAX_VALUE`. The special
`gnre` integer handler is further restricted to TagLib 2.3.2's supported
one-based genre-index range (`1..192`) so the value remains parseable after save.

The public operations are:

- `mp4Items()` — detached snapshots of the current item map.
- `mp4Item(key)` — one detached item snapshot, or `null` when absent.
- `mp4ItemHandler(key)` — the stable handler identifier selected by the
  project's TagLib ItemFactory adapter.
- `setMp4Item(item)` — create or replace an item-map entry in the Working Copy.
- `removeMp4Item(key)` — remove an item-map entry from the Working Copy,
  including the standalone `stem` entry.

`TagWriteTransaction` supports `setMp4Item` and `removeMp4Item` so callers can
combine item changes with other supported metadata mutations and save once.

## TagLib type and handler mapping

`TagLib::MP4::Item::Type` maps to the Kotlin value hierarchy as follows:

| TagLib type | Kotlin value |
|---|---|
| `Bool` | `BooleanValue` |
| `Int` | `IntValue` |
| `IntPair` | `IntPairValue` |
| `Byte` | `ByteValue` |
| `UInt` | `UIntValue` |
| `LongLong` | `LongValue` |
| `StringList` | `StringListValue` |
| `ByteVectorList` | `ByteVectorListValue` |
| `CoverArtList` | `CoverArtListValue` |
| `Stem` | `StemValue` |
| Invalid/unsupported item | Not exposed as a valid item |

The custom `Mp4ItemFactory` adapter translates the protected upstream
`ItemHandlerType` enum into stable string names before JNI transport. Native
enum ordinals are not part of the Kotlin contract. The factory remains owned
by the native parser and has static lifetime; no TagLib pointers or item objects
cross JNI.

TagLib normalizes the `gnre` atom to the canonical `©gen` key in its item map,
where the value is a `StringList`. The adapter preserves that behavior so
`MP4::Tag::properties()` continues to expose the generic `GENRE` property. A
separate lookup for the literal key `gnre` reports the `GNRE` handler, but an
item parsed from a file is enumerated under TagLib's normalized `©gen` key.

## Unknown and malformed item preservation

The custom factory intercepts four-character item names that have neither an
explicit ItemFactory handler nor a property-map entry. It stores the complete
item payload (the bytes after the outer item-atom header) in an opaque
`Stem` item variant with a private internal marker. It also falls back to
opaque preservation when a known handler cannot parse its payload.

Malformed free-form (`----`) items are retained using a synthetic key of the
form `----:taglib-android:opaque-<atom-offset>`. The original complete
free-form payload is retained; rendering uses the original `----` atom name
and payload rather than reconstructing the malformed header.

Opaque values use TagLib's `Stem` item variant as an internal payload holder
and a private marker in its `AtomDataType` field. The dedicated STEM renderer
uses the `Stem` payload and does not serialize that field. Kotlin reports
`atomDataType = -1` for `OpaqueValue`; it is not a user-visible MP4 data type.
Public `StemValue` inputs retain TagLib's default data type (`255`). All byte
values from `0` through `255` remain available for ordinary MP4 data items.
Empty opaque payloads and empty raw STEM payloads remain valid snapshots and
can be written back without being changed. Opaque items that collide with a
normal `PropertyMap` key are exposed as unsupported data to the generic
property API, avoiding an invalid conversion to the normal typed value.

Preservation has explicit limits:

- `TagLib::MP4::Tag::ItemMap` stores one value per key. Repeated atoms with the
  same key are therefore collapsed by TagLib and duplicate occurrences cannot
  be guaranteed to survive a save.
- Opaque preservation applies to factory-routed items parsed from `ilst`. The
  standalone `stem` item uses TagLib's dedicated STEM representation. Arbitrary
  custom atoms elsewhere in the MP4 atom tree are outside this API and belong
  to phase 4.11.4.
- Items outside TagLib's item-map model are not exposed by this phase.
- TagLib's canonical key/value normalization (including `gnre` to `©gen`) is
  intentionally retained.

## Resource limits and validation

Kotlin validates input before JNI. Native code repeats validation and remains
authoritative. The operations enforce:

- key and text encoding/size limits through `maxTextFieldBytes`;
- item/list cardinality through `maxTextFields`;
- aggregate key, text and binary payload size through `maxMetadataBytes`;
- cover-art count, per-image bytes, and aggregate image bytes through
  `maxArtworkCount`, `maxArtworkBytes`, and `maxTotalArtworkBytes`;
- safe JNI array lengths and bounded allocation before copying arrays;
- legal MP4 key shape, supported item/handler combinations, numeric widths,
  and recognized cover-art format identifiers.

Container parsing continues to use the session-scoped TagLib container budget.
The item API does not bypass parser, stream, compression, artwork, or metadata
budgets already configured for the session.

TagLib 2.3.2's `MP4::Tag` constructor reads each `ilst` item payload into a
`ByteVector` before invoking the `ItemFactory::parseItem()` virtual hook. As a
result, `maxMetadataBytes` is enforced while creating detached snapshots and
before JNI transport or mutation, but this adapter cannot use that budget to
prevent TagLib's initial per-item `readBlock()` allocation. Preventing that
allocation requires an upstream parser change and is not claimed by this phase.

## Capabilities

`MP4_ITEMS_READ` is exposed by MP4 format and session capabilities for both
read-only and writable sessions. `MP4_ITEMS_CREATE`, `MP4_ITEMS_WRITE`, and
`MP4_ITEMS_REMOVE` are exposed by the format capability set, but appear in the
session capability set only when the opened session has a writable tag and
Working Copy. The effective public capability set remains the intersection of
those two layers.

## Boundaries to later phases

- **4.11.2 — Cover Art:** completed by the dedicated `Mp4CoverArt` API, which
  specializes the existing `CoverArtList` transport with native-format access,
  ordered collection mutations, and interoperability with common artwork. The
  specialized API reuses this phase's typed JNI item transport.
- **4.11.3 — Chapters:** Nero and QuickTime chapter APIs.
- **4.11.4 — Atoms:** general atom-tree enumeration, editing and preservation
  outside `ilst`.
- **4.11.5 — Properties and advanced structures:** MP4 technical properties,
  structured STEM access, and remaining advanced APIs.
## Phase 4.11.5 integration update

The `StemValue` entry is the opaque byte transport for TagLib `MP4::Stem::data()`; it is not a structured manifest model. Writes require the standalone `stem` key and retain the existing metadata-byte and field-count limits. TagLib 2.3.2's `MP4::File::strip(MP4)` clears the item map and removes both the `ilst` metadata container and the standalone `stem` atom. The binding preflights the complete target `meta` container before allowing that operation and reapplies the strip after save.
