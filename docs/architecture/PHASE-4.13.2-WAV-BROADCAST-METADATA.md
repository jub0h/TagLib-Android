# Phase 4.13.2 — WAV Broadcast and iXML Metadata

## Scope

This phase exposes the BEXT and iXML payload operations that TagLib 2.3.2 makes public through `RIFF::WAV::File`. It does not add a RIFF parser, structured BEXT-field model, XML parser, or arbitrary chunk API. Reads and writes continue through the existing WAV parser and Working Copy save workflow.

## Upstream API and representation

The binding uses these TagLib 2.3.2 members:

- `BEXTData()` / `setBEXTData()` transport a `TagLib::ByteVector` without parsing BEXT fields.
- `iXMLData()` / `setiXMLData()` transport a `TagLib::String`; the binding converts it to/from UTF-8.
- `hasBEXTData()` / `hasiXMLData()` report chunk presence.

TagLib does not expose a structured BEXT parser or an XML node API here. The wrapper deliberately exposes complete payload replacement only. It does not claim that the contents are well-formed BEXT or XML.

## Public Kotlin API

`WavBroadcastInfo` is a detached presence snapshot with `hasBextData` and `hasIXMLData`. `TagSession.wavBroadcastInfo` returns `null` for non-WAV sessions and includes pending Working Copy presence changes for WAV sessions.

`TagSession.wavBextData` exposes BEXT as a defensive `ByteArray?`; `TagSession.wavIXMLData` exposes iXML as a nullable UTF-8 `String`. For either getter, `null` means the chunk is absent, while an empty value means that TagLib reports a present-empty chunk. The corresponding setter treats `null` or an empty payload as a request to remove the chunk when saved. A non-empty value creates or replaces it.

`TagWriteTransaction.setWavBextData()` and `setWavIXMLData()` participate in the existing ordered transaction mechanism. BEXT arrays are copied when the operation is registered and again at the public session boundary. All queued operations are preflight-validated before transaction execution.

## Pending presence and save behavior

TagLib updates `hasBEXTData()` and `hasiXMLData()` during parsing and saving, rather than immediately after setters. The native session therefore keeps optional pending-presence overrides. A non-empty setter stages `true`; an empty/null setter stages `false`. Reads and `wavBroadcastInfo` use the override when one exists. Overrides are cleared only after a successful save, saved-copy parser validation, and installation of the validated parser.

### Present-empty preservation guard

TagLib 2.3.2's WAV save implementation removes the BEXT/iXML chunk when its stored payload is empty. Consequently, an originally present-empty chunk would be silently discarded by an ordinary save even if the caller did not edit it. To avoid that loss, `saveAndVerify()` rejects saving while an unmodified present-empty BEXT or iXML chunk remains. The caller must explicitly replace it with non-empty content or explicitly remove it before saving. An explicit removal is safe because it reflects caller intent; an explicit non-empty replacement is serialized by TagLib.

This guard is specific to WAV BEXT/iXML and does not change the general save pipeline. The existing save-failure policy marks the Working Copy untrusted after a rejected save, so callers must inspect `wavBroadcastInfo` and the payload properties and explicitly replace or remove present-empty chunks before the first save attempt. If save or validation fails, pending-presence overrides are not reset.

## Preservation boundaries

- BEXT is exposed as the exact `ByteVector` payload returned by TagLib. The wrapper does not parse Description, Originator, dates, time reference, coding history, or other BEXT fields.
- iXML is converted through `TagLib::String` and UTF-8. A byte-exact round-trip is not promised, particularly for malformed or non-canonical source encodings. Embedded NUL or malformed Unicode is rejected on writes; a parsed iXML value containing NUL is rejected on read.
- TagLib stores one in-memory BEXT and iXML representation. Repeated physical chunks with the same identifier collapse into that representation, and save emits at most one chunk for each kind. Duplicate physical chunks are not preserved.
- The WAV save implementation handles BEXT, iXML, ID3 and INFO through TagLib's normal RIFF chunk mechanism. Other RIFF chunks remain under TagLib's chunk-preservation behavior; the wrapper does not claim byte-for-byte preservation beyond TagLib's contract.
- A present-empty BEXT/iXML chunk can be read and reported before save, but TagLib provides no distinct API to create or preserve a present-empty chunk. Empty setter values mean removal on save.

## Resource limits

The binding reuses the session resource ceilings:

- BEXT bytes: `maxMetadataBytes`.
- iXML UTF-8 bytes: `maxTextFieldBytes` and `maxMetadataBytes`.
- BEXT/iXML payload size: the unsigned 32-bit RIFF chunk data-size maximum.
- JNI byte arrays and UTF-16 strings: the `jsize` maximum.

The native and Kotlin layers validate mutation inputs before modifying TagLib. JNI output and the save preflight validate payload sizes against the configured budgets before transport allocation or serialization. TagLib loads chunks while parsing and `BEXTData()` returns a copy; these wrapper limits therefore protect the additional transport/copy and future writes, not TagLib's initial parser allocation.

## Capabilities

`WAV_BROADCAST_METADATA_READ` is advertised for WAV in read-only and writable sessions. `WAV_BROADCAST_METADATA_CREATE`, `WAV_BROADCAST_METADATA_WRITE`, and `WAV_BROADCAST_METADATA_REMOVE` are advertised only for WAV sessions with a writable Working Copy. The public capability set remains the intersection of format and session support.

## Out of scope

- Structured BEXT field parsing or mutation.
- XML validation, XML parsing, and individual node editing.
- Generic RIFF chunk enumeration or arbitrary chunk mutation (phase 4.13.3).
- AIFF-specific structures.
- Changes to TagLib 2.3.2, the toolchain, CMake/NDK versions, or dependency pins.
