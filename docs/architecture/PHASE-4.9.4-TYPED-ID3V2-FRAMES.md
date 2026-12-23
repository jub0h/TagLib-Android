# Phase 4.9.4 — Typed ID3v2 frame models

## Scope

This phase adds a Kotlin semantic layer over the generic ID3v2 frame snapshots and mutation operations introduced in phase 4.9.3. It does not add new JNI methods or replace TagLib's frame factory. The Kotlin codec operates on the complete rendered frame representation returned by the existing native bridge.

## Typed frame coverage

- Text identification (`T***`), including user-defined `TXXX` descriptions and multiple values.
- URL links (`W***`), including user-defined `WXXX` descriptions.
- Comments (`COMM`).
- Unsynchronized lyrics (`USLT`).
- Synchronized lyrics (`SYLT`) with timestamp format, content type and timestamped segments.
- Attached pictures (`APIC`) with defensive image-byte copies.
- Unique file identifiers (`UFID`).
- Popularimeters (`POPM`) with variable-width counter bytes.
- Private frames (`PRIV`).
- General encapsulated objects (`GEOB`).
- Ownership (`OWNE`).
- Relative volume adjustment (`RVA2`) with channel adjustments and peak bit data.
- Event timing codes (`ETCO`).
- Chapters (`CHAP`) and table of contents (`CTOC`) with recursively represented embedded frames.
- Podcast frames (`PCST`) using the raw field data exposed by TagLib.
- Unknown IDs and malformed recognized payloads as opaque snapshots.

## Public operations

- `TagSession.id3v2TypedFrames()` returns an immutable, detached list in parsed frame order.
- `TagSession.addId3v2TypedFrame(frame)` appends an encoded typed frame.
- `TagSession.replaceId3v2TypedFrame(index, frame)` replaces one frame while retaining its sequence position through the existing generic native operation.

The existing `id3v2Frames()`, `addId3v2Frame()`, `replaceId3v2Frame()`, and removal operations remain unchanged.

## Encoding behavior

- The codec supports existing ID3v2.3 and ID3v2.4 tags.
- ID3v2.3 frame lengths are encoded as four-byte big-endian integers; ID3v2.4 frame lengths use four-byte synchsafe integers.
- ID3v2.3 accepts Latin-1 and UTF-16 with BOM; ID3v2.4 accepts Latin-1, UTF-16 with BOM, UTF-16BE and UTF-8.
- Newly encoded typed frames use zero frame flags. Replacing a frame with a typed model therefore does not preserve the previous frame's grouping, compression, encryption, unsynchronisation, data-length-indicator or preservation flags.
- `CHAP` and `CTOC` child frames are recursively encoded with the same ID3v2 frame version. Nesting is limited by `maxContainerDepth` and an additional implementation ceiling of 16 levels; nested frame decoding is capped at 4,096 total frames and the configured per-level item budget.
- A typed frame's rendered bytes are not guaranteed to match the source bytes. The generic binary API remains the appropriate interface when the caller must supply a complete frame representation including specific flags.

## Resource and validation behavior

- The complete encoded frame is bounded by `maxMetadataBytes`; native mutation also enforces the existing frame-count and cumulative metadata budgets.
- Text values, descriptions and identifiers are bounded by `maxTextFieldBytes`; repeated values/events/segments are bounded by `maxTextFields`.
- APIC image bytes, count, aggregate bytes, MIME type and description use the configured artwork budgets.
- Binary payloads such as UFID, POPM, PRIV and GEOB are bounded by `maxMetadataBytes`.
- Nested chapter and table-of-contents frames are bounded by the configured container depth and per-level item budgets.
- Frame IDs, language codes, encodings, picture types, event/timestamp values, channel fields, offsets and NUL-delimited strings are validated by the Kotlin models and codec.

## Explicit limitations

- Malformed payloads for recognized IDs are returned as opaque frames. They are not silently normalized into partial semantic models.
- TagLib's rendered representation is the input to this codec; the codec cannot recover source bytes that TagLib has already normalized or discarded.
- Typed frame creation/replacement writes zero frame flags. Use the generic binary API when nonzero frame flags or an exact caller-built frame representation must be retained.
- Podcast support exposes the raw field data provided by TagLib 2.3.2; no additional podcast metadata fields are invented.
- No Android compilation or runtime media-fixture tests were performed as part of this phase. The patch is statically checked against the supplied clean repository baseline.
