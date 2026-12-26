# Phase 4.13.1 — WAV RIFF INFO

## Scope

This phase exposes TagLib 2.3.2 `RIFF::Info::Tag` fields for WAV sessions. It does not introduce a RIFF parser or arbitrary chunk API. BEXT/iXML payload operations are implemented in phase 4.13.2; general RIFF chunk traversal remains a separate roadmap phase.

## Public API

`WavInfoField` is a detached value containing the exact four-byte ASCII field identifier and the text decoded by TagLib.

`TagSession` exposes:

- `wavInfoFields()` — all exposed INFO fields in TagLib map-key order.
- `wavInfoField(id)` — exact identifier lookup, returning `null` when absent.
- `setWavInfoField(id, value)` — creates or replaces one field.
- `removeWavInfoField(id)` — removes one field; removing an absent field is a no-op.

`TagWriteTransaction` exposes ordered `setWavInfoField` and `removeWavInfoField` operations. All mutations target the existing Working Copy and use the existing save/verification workflow.

## Identifier and value semantics

TagLib 2.3.2 validates INFO identifiers with `RIFF::isValidChunkName`: exactly four bytes, each in the inclusive byte range 32 through 127. The wrapper repeats this validation before invoking TagLib and does not change identifier case or apply case-insensitive matching.

The default `RIFF::Info::StringHandler` decodes and encodes UTF-8. Consequently, returned values are decoded text, not original raw chunk bytes. Malformed/legacy encodings cannot be promised byte-for-byte preservation. The wrapper rejects embedded NUL characters on writes and validates Unicode and UTF-8 byte limits.

Calling `setFieldText()` with an empty string removes the field. TagLib's `render()` also omits empty values. The public method retains this upstream behavior. `removeWavInfoField()` follows `removeField()` semantics and is idempotent for a missing identifier.

## Enumeration and preservation limits

`fieldListMap()` returns a copy of TagLib's internal map. Enumeration therefore reflects TagLib map-key order rather than original physical chunk order. The parser stores fields by identifier in a map: repeated occurrences of the same identifier collapse to one entry, with the last parsed value replacing earlier values. Invalid chunk identifiers are ignored by TagLib during parsing.

Unknown identifiers that satisfy TagLib's parser validation are included in snapshots and can be edited independently of the generic `PropertyMap` view. The wrapper cannot recover invalid identifiers, duplicate source chunks, or bytes already normalized/discarded by TagLib.

## ID3v2 separation and presence

WAV can contain both an ID3v2 tag and a RIFF INFO tag. The dedicated INFO methods access only `RIFF::WAV::File::InfoTag()` and never route through `ID3v2Tag()`.

The existing `AudioTagType.ID3V2`, `AudioTagType.RIFF_INFO`, `TagSession.hasTag()`, and tag-family snapshots remain the source-presence reporting surface. Those presence snapshots describe tags detected in the opened source; they are not a live view of changes staged in the Working Copy before save.

## Resource limits

The native and Kotlin layers enforce:

- `maxContainerItemsPerLevel` and `maxTotalContainerItems` for field count;
- `maxTextFields` for field count;
- `maxTextFieldBytes` for each identifier and value;
- `maxMetadataBytes` for aggregate identifier and value bytes.

Aggregated native byte counts use checked additions. Native snapshots are validated before JNI DTO arrays are allocated, and mutation candidates are checked against the complete current field map before TagLib is changed. TagLib's `fieldListMap()` itself returns a copy, so these wrapper limits govern the detached snapshot and transport; they are not a claim of pre-allocation control over the parser's internal map construction.

## Capabilities

`RIFF_INFO_FIELDS_READ` is advertised for WAV in read-only and writable sessions. `RIFF_INFO_FIELDS_CREATE`, `RIFF_INFO_FIELDS_WRITE`, and `RIFF_INFO_FIELDS_REMOVE` are format capabilities for WAV and session capabilities only when a writable Working Copy is available. The effective public capability set remains the intersection of format and session support.

## Out of scope

- Raw WAV BEXT and iXML payload operations are covered by phase 4.13.2; structured BEXT fields and XML node editing remain out of scope.
- General RIFF chunk enumeration or mutation (phase 4.13.3).
- AIFF-specific structures (phase 4.13.4).
- Raw byte preservation or an alternative RIFF INFO string handler.
- Changes to TagLib 2.3.2, the toolchain, or dependency versions.
