# Phase 4.17.3 — Toolkit data types

## Scope

This phase audits and completes the Android-safe mappings for TagLib 2.3.2 toolkit value types. It does not expose live TagLib objects, borrowed buffers, iterators, or native collection references.

## Existing value mappings retained

| TagLib type | Kotlin representation | Ownership and behavior |
|---|---|---|
| `String` | `String` | Native strings cross the boundary as UTF-8 text. |
| `StringList` | `List<String>` | Detached list snapshot; no TagLib list object crosses JNI. |
| `ByteVector` | `ByteArray` | Owned byte data; public byte access returns a defensive copy where retained by a model. |
| `ByteVectorList` | `ComplexValue.BytesListValue` or format-specific list values | Each byte row is copied on input and on public access. |
| `Variant` | `ComplexValue` sealed hierarchy | Covers all 13 TagLib 2.3.2 variant kinds, including unsigned integers, strings, string lists, binary values, recursive lists/maps, and void. |
| `VariantMap` | `Map<String, ComplexValue>` / `ComplexValue.MapValue` | Detached map snapshots preserve insertion order and are exposed through unmodifiable collection views. |
| `List` / `Map` | Kotlin `List` / `Map` | Used only where a public snapshot requires them; no live native collection references are exposed. |

The Java `NativeComplexValue` transport constants are ordinal-compatible with TagLib 2.3.2 `Variant::Type` and validate recursive key/value shape. Native conversion preserves the bit patterns of `UInt` and `ULong`; the Kotlin adapter applies existing depth, count, text, and binary budgets before constructing public values.

## VersionNumber and runtime version

`toolkit.VersionNumber` is an immutable Kotlin value with three unsigned 8-bit components (`major`, `minor`, `patch`), a packed 24-bit `combinedVersion`, lexicographic ordering, and the standard dotted string representation. Constructor inputs outside `0..255` and packed values outside `0..0xFFFFFF` are rejected instead of being truncated.

`TagLib.version()` calls the linked TagLib `runtimeVersion()` implementation and transports only its packed scalar value through JNI. It does not require an open session and does not expose `TagLib::VersionNumber` or any native pointer. The returned value identifies the TagLib runtime library; the Android binding's own version remains a separate concern for the diagnostics phase.

## Picture types and constants

The existing `artwork.PictureType` enum already maps the standard TagLib picture categories. Unknown category text maps to `UNKNOWN` while the original text remains available through `ArtworkInfo.nativeType`, so no second enum or lossy integer mapping is introduced. The `TAGLIB_MAJOR_VERSION`, `TAGLIB_MINOR_VERSION`, and `TAGLIB_PATCH_VERSION` macros are represented through `TagLib.version()` rather than exported individually as public constants. Other compile-time macros remain internal.

## Safety boundaries

- No TagLib `String`, `ByteVector`, `Variant`, `StringList`, `ByteVectorList`, `List`, `Map`, iterator, reference, or pointer crosses JNI as a live object.
- Byte arrays are detached and copied according to the existing model contracts; recursive complex values remain bounded by the configured session resource limits.
- Kotlin collections returned as snapshots are immutable/unmodifiable at the public boundary where required by the existing models.
- String encoding choices and TagLib's internal encoding enums are not exposed as a second public string API; the binding uses UTF-8 at the JNI boundary.
- `FileRef`, low-level streams, `DebugListener`, binding-version diagnostics, parser diagnostics, and debug callbacks remain outside this phase.

## Verification

The source-level audit is based on the supplied TagLib 2.3.2 headers and implementations and the current Kotlin/Java/JNI/C++ transport. Static patch checks are required before delivery. Android compilation and runtime behavior remain subject to the project's GitHub Actions and media-file regression checks.
