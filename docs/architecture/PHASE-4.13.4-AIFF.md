# Phase 4.13.4 — AIFF

## Scope

This phase exposes AIFF/AIFF-C technical properties, uses the existing ID3v2 API for AIFF tags, enables selective ID3v2 stripping, and documents the RIFF chunk behavior of TagLib's AIFF save path. It does not add a second AIFF parser or generic chunk mutation.

## TagLib 2.3.2 API evidence

`RIFF::AIFF::File` provides:

- `tag()` returning a valid `ID3v2::Tag *` even when no ID3v2 chunk was present.
- `hasID3v2Tag()` for physical source-tag presence.
- `audioProperties()` returning `RIFF::AIFF::Properties *` when properties were read.
- `save()` and `save(ID3v2::Version)`. The default save selects ID3v2.4.

`RIFF::AIFF::Properties` provides `bitsPerSample()`, `sampleFrames()`, `isAiffC()`, `compressionType()`, and `compressionName()`. `sampleFrames()` is an unsigned 32-bit count. `compressionType()` is empty for standard AIFF and four bytes for a parsed AIFF-C COMM record. The compression name is parsed by TagLib using its Latin-1 string path.

TagLib's AIFF implementation reads the first `ID3 ` or `id3 ` chunk and logs/ignores duplicates. Its save overload removes all chunks with both spellings; it writes a single `ID3 ` chunk only when the tag is non-empty. The inherited `RIFF::File::setChunkData()` and `removeChunk()` methods update the RIFF chunk layout for the affected chunk.

## Public API

- `TagSession.aiffAudioProperties` returns a detached `AiffAudioProperties` snapshot for AIFF and null for other formats or when TagLib did not create a properties object.
- `bitsPerSample` is null when TagLib reports no positive value. `sampleFrames` preserves TagLib's unsigned count, including zero, and is widened to Kotlin `Long`.
- `isAiffC` reports TagLib's AIFF-C detection. `compressionType` contains the raw four-byte identifier or an empty array for standard AIFF; it is defensively copied on construction and every getter access. `compressionName` is the TagLib-decoded name and is empty for standard AIFF.
- Common duration, bitrate, sample rate, and channel count remain available through `TagSession.audioProperties`.
- Existing `id3v2TagInfo`, frame enumeration/mutation, `AudioFormatInfo.presentTagTypes`, and `save(Id3v2WriteVersion)` paths are reused. AIFF presence is detected with `hasID3v2Tag()`.
- `stripTag(AudioTagType.ID3V2)` snapshots frame pointers into a non-owning `std::vector`, removes each frame using the public `ID3v2::Tag::removeFrame()` method, and relies on `AIFF::File::save()` to remove the ID3 chunk(s). The operation remains staged in the Working Copy until `save()`.
- When the AIFF ID3v2 tag is empty, the common save preflight skips source-header/frame preservation checks because `AIFF::File::save()` removes the old ID3 chunk without rendering that tag. Those checks remain active for non-empty ID3v2 tags and for every other format.

## Unknown-chunk behavior and limits

The AIFF save route delegates chunk rewriting to TagLib's RIFF implementation. Updating/removing ID3 metadata operates on the ID3 chunk entries; other parsed chunks remain under TagLib's own chunk list and stream-rewrite behavior. This is not a byte-for-byte whole-file preservation guarantee. Chunk order/offsets and padding may be updated, malformed/truncated chunks remain subject to TagLib's parser behavior, and duplicate ID3 chunks collapse to the single tag representation emitted by save. No API is added for arbitrary chunk reads, writes, deletion, or reordering.

AIFF has no dedicated `strip()` member. `ID3v2::Tag::removeFrame()` is used for selective removal, followed by the concrete AIFF save implementation. The implementation copies frame pointers into `std::vector` rather than copying TagLib's auto-deleting `FrameList`, avoiding accidental ownership of the frames while they are removed.

TagLib 2.3.2 does not expose AIFF INFO, BEXT, or iXML accessors. Those WAV-oriented APIs are not emulated by interpreting arbitrary AIFF chunks. The RIFF chunk inspection methods are protected and the RIFF mutation methods modify the stream immediately, so neither generic AIFF chunk traversal nor generic mutation is introduced by this phase.

## Resource and stream safety

- The compression identifier must be empty or exactly four bytes before JNI transport.
- The compression name is checked against `maxTextFieldBytes` and `maxMetadataBytes`, converted to an owned UTF-8 string, and rejected if it contains an embedded NUL.
- `sampleFrames()` is at most `UINT32_MAX` in TagLib's API and is widened safely to `jlong`. Non-positive bit-depth results are represented as null in Kotlin; a zero sample-frame count is retained.
- JNI returns detached DTO fields and copies the compression identifier into a Java byte array. Kotlin copies it again for the public snapshot.
- The operation runs under the existing native session mutex and verifies the checked stream before returning.

## Capability

`AIFF_AUDIO_PROPERTIES_READ` is advertised at both format and session capability layers for AIFF sessions, including read-only sessions. Existing ID3v2 capability, presence, frame, and versioned-save paths are reused. The existing `ID3V2` tag family is reported; the legacy `AIFF_TAG` enum remains reserved.

AIFF ID3v2 is added to `strippableTagTypes()`. No generic RIFF chunk create/write/remove capability is declared.

## Explicit limitations

- No AIFF INFO, BEXT, or iXML-specific API exists in TagLib 2.3.2; no such public operations are added.
- AIFF chunk enumeration remains unavailable in this phase.
- No arbitrary chunk mutation, raw descriptor access, compression editing, or byte-exact file preservation is promised.
- Duplicate ID3 chunks are ignored after the first when read and removed/replaced by the TagLib save path.
- The public API exposes the properties TagLib actually parses; it does not independently decode COMM/SSND chunks or infer additional codec metadata.

## Verification boundary

The implementation is checked statically against the supplied TagLib 2.3.2 source and the exact clean repository baseline. This document does not claim an Android build or runtime media-fixture test.
