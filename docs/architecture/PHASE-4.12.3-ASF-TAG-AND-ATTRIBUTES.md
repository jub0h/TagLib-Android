# Phase 4.12.3 — ASF Tag and Attributes

## Scope

This phase exposes `TagLib::ASF::Tag`, `TagLib::ASF::Attribute`, and `TagLib::ASF::Picture` through detached Kotlin models and the existing `NativeSession`/JNI boundary. It does not change parser admission, the TagLib dependency, the native toolchain, or the common artwork subsystem.

## Public Kotlin contract

`AsfAttribute` contains an exact attribute name, one typed `AsfAttributeValue`, and unsigned 16-bit `language` and `stream` selectors represented as Kotlin `Int` values.

`AsfAttributeValue` models all seven attribute types recognized by TagLib 2.3.2:

| TagLib type | Kotlin value | Contract |
|---|---|---|
| `UnicodeType` | `Text` | UTF-8 text without embedded NUL; bounded by the text-field limit. |
| `BytesType` | `Binary` | Opaque bytes with defensive copies. A valid `WM/Picture` attribute is represented as `Picture`; an invalid picture payload remains `Binary` when TagLib retains its bytes. |
| `BoolType` | `BooleanValue` | A Boolean value. |
| `WordType` | `Word(Int)` | Unsigned 16-bit integer; constructor validates `0..65535`. |
| `DWordType` | `DWord(Long)` | Unsigned 32-bit integer; constructor validates `0..4294967295`. |
| `QWordType` | `QWord(Long)` | All 64 bits are retained in a JVM `Long`; values above `Long.MAX_VALUE` appear negative. |
| `GuidType` | `Guid(ByteArray)` | Opaque bytes with defensive copies; the public helper does not impose a fixed 16-byte length. |

`Picture` carries MIME type, description, canonical TagLib picture type text, and detached image bytes. Reads preserve the metadata exposed by TagLib, including unusual existing MIME strings. Writes require a canonical TagLib picture type, an `image/<subtype>` MIME token, a non-empty image payload, and compliance with existing artwork size/count/description/MIME budgets.

The API on `TagSession` is:

- `asfAttributes()` — detached snapshot, ordered by TagLib map-key order and per-key value order.
- `asfAttributes(name)` / `hasAsfAttribute(name)` — exact-name lookup and presence.
- `setAsfAttribute(attribute)` — replace every value under `attribute.name` with one value.
- `setAsfAttributes(name, attributes)` — replace the complete multivalue collection; every value must carry the same exact name. Empty collections are rejected; use removal instead.
- `addAsfAttribute(attribute)` — append one value.
- `removeAsfAttribute(name)` — remove the complete key and all its values.

Keys are not normalized or made case-insensitive. The map enumeration order is a detached TagLib map order, not a promise about physical on-disk order. Mutations run through the existing writable Working Copy and transaction preflight path. `TagWriteTransaction` exposes the same replacement, append, and removal operations.

## Picture and artwork integration

The typed attribute model recognizes a valid `WM/Picture` byte attribute through `ASF::Attribute::toPicture()`. Invalid `WM/Picture` bytes remain a `Binary` value when available from TagLib.

The existing generic artwork APIs continue using TagLib's normalized `PICTURE` complex-property interface. No second artwork store or image parser is introduced. The ASF format is included in existing embedded-picture mutation capability reporting; typed picture attributes and generic artwork APIs are two views over TagLib's ASF picture support.

## Resource and mutation safety

Kotlin validates strings, selector ranges, numeric ranges, attribute-name consistency, per-value limits, aggregate metadata bytes, text-field counts, container item budgets, and artwork budgets before JNI conversion. Native operations repeat validation before TagLib access, apply a scoped container budget, detach snapshots, verify requested values after mutation, and mark the session write-failed if a mutation has started but cannot be verified.

All `ByteArray` values are defensively copied at the public model and JNI DTO boundaries. Reads remain available on read-only sessions. Attribute create/replace/append/remove capabilities are advertised only when the ASF session has a writable Working Copy.

## Upstream behavior and preservation limits

TagLib's `ASF::Tag` operations are exact-key operations. `setAttribute(name, Attribute)` and `setAttribute(name, AttributeList)` replace the list for a key; `addAttribute()` appends; `removeItem()` removes the whole key. `ASF::File::save()` owns serialization and may redistribute attributes among Extended Content Description, Metadata, and Metadata Library sections according to TagLib's type, size, language, and stream rules. The binding does not promise preservation of original physical placement.

TagLib 2.3.2 recognizes attribute type codes 0 through 6. Its ASF parser drops an entry whose type code is unknown instead of retaining a generic raw record. Consequently, this wrapper cannot enumerate, preserve, or round-trip an unknown ASF type code that TagLib has already discarded. This is an upstream parser limitation, not a Kotlin/JNI limitation. Recognized `BytesType` values remain byte-preserving unless TagLib successfully parses a `WM/Picture` value.

## Out of scope

- ASF technical audio properties and additional format measurements (phase 4.12.4).
- Lower-level ASF object/descriptor structures.
- Changes to TagLib source, parser admission, dependencies, NDK, CMake, Gradle, or Kotlin toolchain.
- A separate artwork subsystem or a new image decoder.
