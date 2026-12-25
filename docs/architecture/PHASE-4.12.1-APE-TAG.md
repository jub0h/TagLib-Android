# Phase 4.12.1 — APE Tag and Items

## Scope

This phase exposes detached, typed `APE::Tag` and `APE::Item` operations through the public Kotlin API. The supported parser families are MPEG, Monkey's Audio (APE), Musepack (MPC), and WavPack because those formats expose the existing `APE_V2` tag family in TagLib-Android.

The API does not add a second tag-creation or whole-tag stripping mechanism. It reuses `createTag(AudioTagType.APE_V2)`, `stripTag(AudioTagType.APE_V2)`, and the existing Working Copy save flow.

## Public models

- `ApeItem` contains the original item key, an `ApeItemValue`, and the item's `isReadOnly` flag.
- `ApeItemValue.Text` contains the ordered UTF-8 text values.
- `ApeItemValue.Binary`, `Locator`, and `Reserved` contain opaque byte payloads. No URL or reserved-type interpretation is attempted. Each byte-array getter returns a defensive copy; text lists are detached and unmodifiable.
- `ApeTagInfo` distinguishes immutable `presentInSource` detection from the current parsed item count. Footer fields are nullable when TagLib does not expose a valid parsed footer for the source tag; the declared item count is also unavailable if it cannot be represented by the public Kotlin `Int` transport.

`footerVersion`, header/footer flags, declared item count, `tagSizeBytes`, and `completeTagSizeBytes` describe the footer state parsed by TagLib. They are not a pre-serialization estimate of pending mutations. `parsedItemCount` reflects the current in-memory `itemListMap()`.

## Session API

`TagSession` exposes:

```kotlin
fun apeItems(): List<ApeItem>
fun apeItem(key: String): ApeItem?
val apeTagInfo: ApeTagInfo?
fun setApeItem(item: ApeItem)
fun removeApeItem(key: String)
```

Key lookup and removal follow APE's case-insensitive key semantics. Enumeration follows TagLib's `ItemListMap` order, which is normalized by key; it does not preserve the physical order in the source file. The item's own key spelling is retained where TagLib exposes it.

`setApeItem` creates an absent item or replaces an existing item in the Working Copy. It verifies that TagLib retained the expected type, read-only flag, and value after `setItem()`, because the upstream setter does not return a success status. `removeApeItem` verifies that the key is absent after `removeItem()`.

The transaction DSL supports `setApeItem` and `removeApeItem`. Both operations participate in the existing ordered preflight/execute flow and the transaction saves once; publication remains a separate explicit operation.

## Item types and validation

| Type | TagLib numeric value | Public representation |
|---|---:|---|
| TEXT | 0 | UTF-8 string list |
| BINARY | 1 | Opaque bytes |
| LOCATOR | 2 | Opaque bytes |
| RESERVED | 3 | Opaque bytes; no inferred semantics |

Keys are validated with `APE::Tag::checkKey()` in native code and independently checked in Kotlin: 2–255 printable ASCII characters, excluding the reserved names `ID3`, `TAG`, `OGGS`, and `MP+`.

Text values are UTF-8 and cannot contain embedded NUL characters because TagLib uses NUL separators between values. A write rejects an empty text list and a single empty text value; TagLib's `APE::Item::isEmpty()` would otherwise render no item while the tag writer still counts it. Empty individual values inside a multi-value text item remain representable. BINARY and LOCATOR writes require non-empty payloads. RESERVED bytes remain opaque and may be empty because TagLib's item writer treats reserved item types differently from the named types.

The implementation applies `maxTextFieldBytes`, `maxTextFields`, `maxMetadataBytes`, `maxContainerItemsPerLevel`, and `maxTotalContainerItems` to snapshots and mutations. JNI arrays are additionally bounded by the platform `jsize` limit. TagLib's APE parser has its own 50,000-item parsing ceiling; post-parse binding limits do not retroactively bound all parser-internal allocations.

## Read-only behavior

TagLib exposes `Item::isReadOnly()` but its `Tag::setItem()` and `Tag::removeItem()` do not enforce it. The binding enforces the flag before individual replacement and removal. Creating an item with `isReadOnly = true` is supported. Whole-tag `stripTag(APE_V2)` remains a separate explicit destructive operation and is not blocked by per-item flags.

## Footer and source-presence semantics

`presentInSource` is the original source-presence result captured when the session opened, matching the existing `hasTag(APE_V2)` semantics. It does not become true merely because a new in-memory APE tag is created. The footer measurements are populated only when a source footer was actually parsed and TagLib reports a non-zero version; otherwise those fields are null. The parsed count may still describe the current in-memory tag after staged edits.

TagLib's `ItemListMap` is keyed case-insensitively and normalizes map keys to uppercase. Multiple same-key entries are therefore not exposed as separate entries. The parser may skip invalid keys or stop on malformed items without exposing detailed diagnostics. The binding preserves the valid items TagLib exposes; it cannot recover bytes TagLib already discarded.

## Save behavior and limitations

`APE::Tag::render()` uses the APE footer renderer, which serializes version 2000 (APEv2). Editing an APEv1 source and saving may therefore normalize the tag to APEv2. The API does not claim APEv1 version preservation.

The typed item API is separate from the normalized APE `PICTURE` complex-property path. It does not promise a general attachment model, byte-for-byte preservation of malformed structures, retention of duplicate keys collapsed by TagLib, or preservation of metadata that the upstream parser skipped.

## Capability reporting

`APE_ITEMS_READ` is advertised for MPEG, APE, MPC, and WavPack. `APE_ITEMS_CREATE`, `APE_ITEMS_WRITE`, and `APE_ITEMS_REMOVE` are advertised for those formats only in writable sessions with a Working Copy. Unsupported formats do not advertise APE item capabilities.

## Verification boundary

The implementation is reviewed across Kotlin, Java DTO, JNI, native operations, TagLib 2.3.2 conversion code, CMake source registration, capability reporting, and architecture documentation. Android compilation and runtime media-file regression testing remain CI/device validation tasks; this phase does not claim those checks have run.
