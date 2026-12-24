# Phase 4.10.2 — FLAC Metadata Blocks

## Scope

This phase exposes payload-level models and codecs for the FLAC metadata block
types that TagLib 2.3.2 makes available through its public API: `PICTURE` and
caller-supplied `UnknownMetadataBlock` values. It does not add generic metadata
block enumeration or mutation to an open FLAC file.

## Public model

`FlacMetadataBlock` is a sealed hierarchy with two variants:

- `Picture`: picture type, MIME type, description, dimensions, color metadata,
  image bytes, type code, and serialized payload length.
- `Unknown`: an opaque type code and payload supplied by the caller.

Binary getters return detached copies. Models do not expose mutable internal
arrays. `payloadLength` measures the serialized block payload only.

## Codec operations

`FlacMetadataBlockCodec` provides PICTURE decoding, PICTURE creation, opaque
UNKNOWN creation, and rendering. PICTURE parsing and serialization use
`TagLib::FLAC::Picture`; UNKNOWN construction and serialization use
`TagLib::FLAC::UnknownMetadataBlock`. The binding does not implement a second
FLAC picture serializer.

The returned byte arrays exclude the four-byte FLAC metadata block header.
The FLAC payload ceiling is `0xFFFFFF` bytes. PICTURE type values are limited
to TagLib's supported enum range of 0 through 31. UNKNOWN block codes are
limited to 7 through 126; defined block codes 0 through 6 and invalid code 127
cannot be represented as UNKNOWN.

## TagLib 2.3.2 limitations

`TagLib::FLAC::MetadataBlock` is abstract. The public FLAC file API exposes
picture-list operations but does not expose a generic metadata block list,
unknown-block enumeration, or generic block replacement/removal. Therefore:

- An UNKNOWN model represents only the code and bytes provided by the caller.
- The codec cannot discover existing unknown blocks in a FLAC file.
- PADDING, APPLICATION, SEEKTABLE, CUESHEET, and STREAMINFO are not exposed as
  generic typed block models by this phase.
- `VORBIS_COMMENT` metadata information remains covered by phase 4.10.1.
- File-level picture list/add/remove operations and iXML/BEXT integration remain
  in phase 4.10.3.

No custom FLAC file parser or alternate file-opening path is introduced. These
codec operations are independent of a file session and do not bypass the
existing checked descriptor I/O implementation.

## Validation

The Kotlin API and JNI boundary enforce payload size limits, valid picture type
ranges, non-negative image dimensions/color metadata, and UNKNOWN type-code
ranges. A bounded structural preflight rejects truncated or inconsistent PICTURE
lengths before TagLib parses the payload.
