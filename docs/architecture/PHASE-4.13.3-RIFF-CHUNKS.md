# Phase 4.13.3 — RIFF Chunks

## Scope

This phase exposes read-only inspection of top-level RIFF chunks in WAV sessions. It does not add a second RIFF parser, direct descriptor access, or generic chunk mutation.

## TagLib 2.3.2 API evidence

`RIFF::File` declares the following members as `protected`:

- `chunkCount()`
- `chunkName(index)`
- `chunkOffset(index)`
- `chunkDataSize64(index)`
- `chunkPadding(index)`
- `chunkData(index)`
- `setChunkData(...)` and `removeChunk(...)`

The first six are read operations. `chunkData(index)` seeks to the chunk payload and reads it into a `ByteVector`; it changes the TagLib stream position. The mutation methods explicitly update the file immediately.

The project uses `InspectableWavFile`, a subclass of `RIFF::WAV::File`, to expose only the six read operations. `parser_factory.cpp` creates this subclass for WAV while retaining the existing base-class relationship, so existing `dynamic_cast<RIFF::WAV::File *>` checks continue to work. No upstream TagLib source is modified.

## Public API

- `TagSession.riffChunkSnapshot` returns `null` for non-WAV formats.
- `RiffChunkSnapshot.chunks` is an immutable detached list in the order TagLib parsed the top-level chunks.
- Each `RiffChunkInfo` contains its zero-based index, exact four-byte ASCII identifier, effective data size, payload offset, detected padding size, and `isKnown` flag.
- `TagSession.readRiffChunkData(index)` reads one payload and returns a detached byte array. The index refers to the current TagLib chunk list; callers should obtain a fresh snapshot after Working Copy mutations or saves that may alter chunk layout.

`offset` is the absolute position of the first payload byte, not the position of the eight-byte RIFF header. `dataSize` comes from `chunkDataSize64()`. TagLib's RIFF reader clamps certain truncated chunk sizes to the bytes available in the file, so the exposed size is not guaranteed to equal the original declared header value. Padding is the zero-or-one byte value detected by TagLib.

`isKnown` is intentionally narrow: it marks identifiers explicitly handled by TagLib's WAV parser, WAV properties reader, or generic RF64/BW64 size handling (`fmt `, `data`, `fact`, `ID3 `, `id3 `, `LIST`, `iXML`, `bext`, and `ds64`). It does not guarantee that every payload subtype is interpreted; for example, TagLib only creates a WAV INFO tag for a `LIST` chunk whose payload begins with `INFO`. The `ds64` identifier affects size handling only when it is the first chunk of an RF64/BW64 file; `isKnown` classifies the identifier and does not assert that this contextual condition was met.

## Resource and stream safety

- Chunk count must fit both configured container item limits and the JNI array limit. TagLib 2.3.2 itself has a hard upper bound of 50,000 parsed RIFF chunks.
- Every identifier must contain exactly four bytes in TagLib's accepted RIFF chunk-name range (0x20 through 0x7f).
- Offset, effective size, and padding are checked against the opened stream length with subtraction-based bounds checks.
- Individual payload reads must fit `maxMetadataBytes`, `maxSingleReadBytes`, the 32-bit `ByteVector` limit, and JNI's `jsize` limit before `chunkData()` is called.
- The native operation captures and restores the TagLib stream position around `chunkData()`, then verifies the checked stream and source identity.
- The snapshot contains metadata only. Chunk payloads are read individually, so a large `data` chunk is not copied during enumeration.

TagLib supports RF64/BW64 and can retain a 64-bit size for the `data` chunk when a valid leading `ds64` chunk is present. It reads only the fixed 28-byte `ds64` prefix and does not parse the size table for additional oversized chunk IDs. `chunkData()` returns `ByteVector` and caps its read length at `0xffffffff`; the Android API imposes smaller configured metadata and single-read ceilings as well. Oversized payloads are rejected rather than returned partially.

## Mutation boundary

No generic write, create, remove, or reorder API is exposed. Although TagLib declares `setChunkData()` and `removeChunk()`, they are protected and their implementation modifies the underlying stream immediately. Calling them from a public metadata operation would bypass the library's staged Working Copy and save lifecycle. BEXT, iXML, INFO, and ID3 operations continue to use their dedicated TagLib interfaces.

## Capability

`RIFF_CHUNKS_READ` is advertised only for WAV at the format and session levels and is available for both read-only and writable sessions. No RIFF chunk create/write/remove capability is declared.

## Explicit limitations

- Only top-level WAV chunks parsed by TagLib are listed. No recursive interpretation of `LIST` or other chunk-contained structures is provided. TagLib traverses against the physical stream length rather than enforcing the RIFF size field as a strict scan boundary, and stops at the first invalid chunk identifier; this snapshot is not a strict RIFF conformance validator.
- The original declared size of a malformed/truncated chunk is not exposed separately from TagLib's effective size.
- `ByteVector` cannot represent a complete payload larger than its 32-bit size boundary. Large RF64/BW64 `data` payloads therefore remain metadata-only and are not readable through this operation.
- Unknown chunks are exposed as payload bytes only when they fit all configured limits and TagLib's `ByteVector` representation.
- AIFF chunk traversal is not added by this phase.

## Verification boundary

The implementation is checked statically against the supplied TagLib 2.3.2 source and the exact clean repository baseline. This document does not claim an Android build or runtime media-fixture test.
