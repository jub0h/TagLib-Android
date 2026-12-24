# Phase 4.10.4 — Ogg Container Inspection

## Scope

TagLib-Android exposes a read-only structural snapshot of Ogg containers through
`TagSession.oggContainerInfo` and can return the exact stored bytes of one page
through `TagSession.readOggPage(index)`.

The inspection identifies Ogg-backed files through TagLib 2.3.2's `Ogg::File`
base class and reads only the bounded page-header structure needed for the
snapshot. The header fields and lacing interpretation follow TagLib's
`Ogg::PageHeader` representation. The bounded reader is necessary because
`PageHeader` reads the complete lacing table in one I/O operation, which can
exceed a caller-configured `maxSingleReadBytes` value. The codec parsers covered
are Vorbis, Opus, Speex, and Ogg FLAC.

## Public models

- `OggContainerInfo` contains the physical page list and logical streams grouped
  by their unsigned 32-bit serial number (represented as a non-negative `Long`).
- `OggPageInfo` contains the file offset, page/header/data sizes, serial and
  sequence numbers, granule position, page flags, and page-local lacing
  fragments.
- `OggLogicalStreamInfo` aggregates page count, sequence range, granule range,
  and beginning/end-of-stream flags for one serial.
- `OggPageData` contains the page information and a defensive copy accessor for
  the original page bytes.

`packetFragmentSizes` describes lacing fragments represented by one page. It
must not be interpreted as a list of complete packet sizes because packets may
continue across page boundaries.

## Original page bytes

The implementation reads page bytes from the same TagLib file object after
validating the page header and page boundary. It does not use `Ogg::Page::render`,
which reconstructs the page and recalculates its checksum. Reads are chunked
according to the session's `maxSingleReadBytes` limit, and the total returned
page is bounded by `maxMetadataBytes` and the Ogg maximum page size (65,307
bytes).

## Multiplexing and parser selection

All physical pages are enumerated and grouped by serial number. Ogg permits
multiple interleaved logical streams. TagLib does not expose the serial number
selected internally by each codec parser, so this API does not claim that any
one reported stream is the parser-selected stream.

## Safety

Page traversal validates the capture/header structure, header and data sizes,
the 65,307-byte page maximum, file boundaries, page indexes, and configured
container item limits. Underlying reads and seeks continue to pass through
`CheckedFdIOStream`, retaining the session scan budgets and I/O checks.

The API deliberately does not reconstruct complete packets. TagLib's public
`Ogg::File::packet(index)` uses an effectively unbounded maximum, while the
bounded overload is protected.

## XiphComment

The existing generic `XiphCommentInfo` path is reused for Ogg Vorbis, Opus,
Speex, and Ogg FLAC. This phase does not introduce codec-specific comment
models or duplicate XiphComment APIs.

## Limitations

- Page-header validity is not a claim that the page checksum was independently
  validated.
- Raw page bytes preserve the stored checksum but do not certify its correctness.
- Page sequence numbers are exposed as unsigned 32-bit values represented by
  `Long`; serial numbers use the same representation.
- Page enumeration is read-only; page mutation and packet writing are out of
  scope.
