# Phase 4.15.2 — DSDIFF Metadata and Chunk Inspection

## Scope

This phase completes the DSDIFF metadata surface on top of the bounded parser admission added in phase 4.15.1. It exposes TagLib 2.3.2's DIIN and embedded ID3v2 tag families, DSDIFF-specific audio properties, and bounded read-only inspection of root and immediate child chunks.

The implementation uses the supplied TagLib 2.3.2 public APIs. It does not modify the upstream TagLib source, dependency pin, Android toolchain, or native parser admission probe.

## Public Kotlin API

- `TagSession.dsdiffAudioProperties` returns a detached `DsdiffAudioProperties` snapshot containing `bitsPerSample` and `sampleCount`. Non-positive bit depth and negative/unrepresentable signed sample counts are represented as `null`. A valid zero sample count is preserved. Common duration, bitrate, sample rate, and channel count remain available through `TagSession.audioProperties`.
- `TagSession.dsdiffChunkSnapshot` returns a detached `DsdiffChunkSnapshot` for DSDIFF sessions and `null` for other formats. Its `chunks` collection is flattened in depth-first file order. Root entries have `parentIndex == null`; child entries refer to their root container record. `rootChunks` provides the root-only view.
- `DsdiffChunkInfo.offset` is the absolute file offset of the chunk payload, excluding its 12-byte chunk header. `dataSize` is the declared payload size and `paddingSize` is the padding byte count observed by the scanner. Unknown chunk identifiers are included and retained as opaque records.
- `TagSession.readDsdiffChunkData(index)` returns a detached byte array for one payload selected by its index in the current flattened snapshot. Callers should request a fresh snapshot after a metadata mutation that can rewrite chunk positions.

## Chunk traversal and resource boundaries

The scanner validates the `FRM8`/`DSD ` form header and exact declared form size before traversing the root chunks. It reads root chunks and immediate child chunks inside `PROP`, `DIIN`, and `DST`; the `PROP` payload begins with the required four-byte `SND ` marker, which is not exposed as a child record. Child entries are emitted directly after their parent in depth-first order.

Chunk header IDs must contain four printable ASCII bytes. Header sizes, payload ranges, parent boundaries, offsets, and alignment padding are checked with overflow-safe arithmetic. Incomplete child headers, invalid identifiers, or a chunk extending beyond its container are reported as malformed input rather than silently omitted. The scan preserves the stream position on successful completion.

Traversal is bounded by `maxContainerDepth`, `maxContainerItemsPerLevel`, `maxTotalContainerItems`, and the checked stream's scan-byte/read/seek budgets. A payload read is independently limited by `maxMetadataBytes`, `maxSingleReadBytes`, TagLib `ByteVector` limits, and the JNI byte-array limit. Kotlin validates the detached record count, four-character IDs, indexes, parent references, offsets, sizes, padding, and per-level/total item budgets again before publishing the snapshot.

`isKnown` indicates that the identifier is one of the chunk IDs explicitly interpreted or handled by the TagLib 2.3.2 DSDIFF parser. It does not promise that TagLib understands every payload field or that every unrecognized chunk will be semantically preserved by every rewrite.

## Tag families and DIIN semantics

`AudioTagType.DIIN` is appended without changing existing enum ordinals. DSDIFF exposes the `DIIN` and `ID3V2` families through the existing generic family API. Source presence uses TagLib's physical `hasDIINTag()` and `hasID3v2Tag()` checks. Family creation, snapshots, family-scoped property writes, and selective stripping reuse the public `DSDIFF::File` accessors and strip flags.

`DSDIFF::DIIN::Tag` supports only `TITLE` and `ARTIST`. Other standard tag getters return empty strings or zero, and their setters are ignored. `setProperties()` handles one value for each supported field; additional values and unsupported keys are returned as unhandled. DIIN has no artwork support. Common `File::setProperties()` continues to use the `TagUnion` path provided by TagLib; callers that need to address a specific family use the family-scoped API.

## Embedded ID3v2 and artwork

Existing ID3v2 tag-level and frame operations are reused for the embedded DSDIFF ID3v2 tag: physical presence, structural information, frame enumeration, binary frame mutation, and creation of a missing tag are routed through `DSDIFF::File::ID3v2Tag()`.

Artwork reads and mutations are scoped to ID3v2 `APIC` frames. No picture is read from or written to DIIN. Explicit ID3v2 version selection is supported by TagLib's `DSDIFF::File::save(tags, strip, ID3v2::Version)` overload for versions 2.3 and 2.4.

## Save and strip behavior

Default save delegates to `DSDIFF::File::save()`. Explicit `TagSession.save(Id3v2WriteVersion)` delegates to `save(DSDIFF::File::AllTags, TagLib::File::StripOthers, version)`. `stripTag(ID3V2)` and `stripTag(DIIN)` use the corresponding public `DSDIFF::File::strip()` family flags. TagLib applies strip changes to the Working Copy stream immediately; the normal save/verify/publication workflow remains separate.

TagLib maintains its parsed root and child chunk indexes while updating the supported metadata families. Duplicate ID3v2 chunks may be consolidated during save. The binding does not promise byte-for-byte preservation of the complete file after metadata rewriting.

## Generic chunk mutation boundary

The upstream `removeRootChunk`, `removeChildChunk`, `setRootChunkData`, and `setChildChunkData` helpers are private members of `DSDIFF::File`. Their implementation updates nested chunk sizes, global FORM size, offsets, padding, and internal root/child indexes. Reimplementing this logic outside TagLib would create a second serializer and risk corrupting the DSDIFF structure.

For that reason, this phase intentionally exposes chunk enumeration and bounded opaque payload reads only. It does not expose arbitrary chunk creation, replacement, or removal, despite that broader capability being listed as a roadmap objective. Tag-family strip remains available through TagLib's public API. The gap is recorded in the capability matrix and remains deferred unless a safe public upstream API becomes available.

## Capabilities

- `COMMON_TAG_READ` and `COMMON_TAG_WRITE` follow the existing session/Working Copy rules.
- `DSDIFF_AUDIO_PROPERTIES_READ` is available at format and session levels, including read-only sessions.
- `CONTAINER_CHUNKS_READ` is available at format and session levels; no chunk create/write/remove capability is advertised.
- `ID3V2` and `DIIN` are available tag families; physical source presence and strippability are reported separately.
- Embedded-picture reads are exposed for DSDIFF, and embedded-picture writes are available only when the session is writable because the adapter writes ID3v2 APIC frames.

## Files and implementation layers

The public Kotlin models are `DsdiffAudioProperties`, `DsdiffChunkInfo`, and `DsdiffChunkSnapshot`. `NativeSessionAdapter` validates detached DTO values and resource budgets. Java DTOs provide package-private JNI transport. Native operations read `DSDIFF::Properties` and scan bounded root/child chunk layouts through `CheckedFdIOStream`. The tag registry, ID3v2 adapter, complex-property operations, and save operations reuse TagLib's public DIIN/ID3v2 APIs.

## Verification boundary

The phase patch is statically checked against the exact clean repository baseline. C++ syntax, Java/JNI descriptors, and Kotlin model/adapter compilation are checked independently where the local toolchain permits. These checks do not replace an Android Gradle/NDK build or runtime testing with DSDIFF fixtures; final Android compilation is confirmed by the project's GitHub Actions workflow.
