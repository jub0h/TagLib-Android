# Phase 4.7.2 — Generic ComplexProperty API

## Objective

Expose TagLib 2.3.2's generic complex-property interface through a detached,
typed Kotlin API without flattening binary or nested values into text.

## Public API

`TagSession` exposes:

- `complexPropertyKeys()` to return the keys advertised by the active parser.
- `complexProperties(key)` to read the records associated with one advertised key.
- `setComplexProperties(key, values)` to replace all records for an advertised key.

The setter returns TagLib's boolean result. A `false` result means the active
format did not apply that complex-property key. Mutations affect only the
private Working Copy and remain pending until `save()`.

## Variant transport

`ComplexValue` mirrors every TagLib 2.3.2 `Variant` type:

| TagLib type | Kotlin representation |
|---|---|
| `Void` | `ComplexValue.VoidValue` |
| `Bool` | `ComplexValue.BooleanValue` |
| `Int` | `ComplexValue.IntValue` |
| `UInt` | `ComplexValue.UIntValue` |
| `LongLong` | `ComplexValue.LongValue` |
| `ULongLong` | `ComplexValue.ULongValue` |
| `Double` | `ComplexValue.DoubleValue` |
| `String` | `ComplexValue.StringValue` |
| `StringList` | `ComplexValue.StringListValue` |
| `ByteVector` | `ComplexValue.BytesValue` |
| `ByteVectorList` | `ComplexValue.BytesListValue` |
| `VariantList` | `ComplexValue.ListValue` |
| `VariantMap` | `ComplexValue.MapValue` |

Unsigned integer values preserve their full bit patterns. Binary values are
copied at API boundaries. Lists and maps are detached and exposed as immutable
snapshots. Nested values are transported recursively through dedicated JNI
DTOs; no JSON or text conversion is used for binary or typed values.

## Key admission and format behavior

`complexPropertyKeys()` reports keys currently present in the parsed file; it
is not a complete capability list. TagLib 2.3.2's concrete format implementations
also accept certain keys before any values exist. Reads and writes therefore use
a native allowlist derived from the actual TagLib 2.3.2 format implementations:
`PICTURE` for all admitted formats except Shorten, `GENERALOBJECT` for MPEG,
WAV, AIFF, DSF, and TrueAudio (the admitted ID3v2-backed formats), and `STEM`
for MP4. Arbitrary keys are rejected. Key matching follows TagLib's
case-insensitive key handling for these implementations.

The setter delegates to `TagLib::File::setComplexProperties()`. Its boolean
result is returned without claiming that every format supports every key.
The generic API does not expose TagLib's internal stream or concrete tag
implementation objects.

## Resource limits

The bridge validates both input and output transport using the existing session
budgets:

- `maxTextFieldBytes` and `maxTextFields` for text fields and map keys.
- `maxMetadataBytes` for aggregate UTF-8 and binary payload bytes.
- `maxContainerDepth`, `maxContainerItemsPerLevel`, and
  `maxTotalContainerItems` for records and nested lists/maps.

The checks are repeated in native code before allocating JNI arrays or copying
binary payloads. Unknown `Variant` type identifiers fail closed rather than
being converted to strings. This phase does not add fields to `ResourceLimits`.

## Session and write safety

Each JNI operation is serialized by the native session mutex and the Kotlin
session lock. A successful mutation remains in the private Working Copy until
`save()`. If a native mutation throws after entering TagLib's setter, the
session is marked untrusted using the existing `writeFailed_` policy and later
operations fail closed.

## Scope boundary

This phase exposes the common `File` complex-property surface. It does not add
format-specific artwork editing semantics, tag-family selection, tag creation,
or tag stripping. Those remain in their roadmap phases.
