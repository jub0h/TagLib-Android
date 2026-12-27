# Phase 4.16.3 — Matroska Chapters

## Scope

This phase exposes detached snapshots for the Matroska chapter editions, direct chapters, and localized chapter displays that TagLib 2.3.2 makes available through its public `Matroska::File::chapters()` API. It also adds complete in-session replacement and removal for eligible Working Copies. It does not add a parallel EBML parser.

## Public API

- `TagSession.matroskaChapterEditions()` returns an immutable list of `MatroskaChapterEdition` values in source order.
- `MatroskaChapterEdition` exposes the raw UID bit pattern, default and ordered flags, and ordered direct chapters.
- `MatroskaChapter` exposes start and optional end timestamps in nanoseconds, raw UID bits, hidden state, and ordered localized displays.
- `MatroskaChapterDisplay` exposes the display text and language.
- `TagSession.setMatroskaChapterEditions(editions)` replaces the in-session Chapters collection. An empty list clears the collection. It returns `false` when the session does not advertise `CHAPTERS_WRITE`.

UIDs are unsigned 64-bit EBML values transported losslessly as raw bits through Kotlin `Long`; a UID with its high bit set appears negative. TagLib exposes chapter timestamps as unsigned nanoseconds. Because the public Kotlin model uses signed `Long`, snapshots and inputs outside the non-negative signed Long range are rejected rather than truncated. A zero end timestamp is represented as `null` because TagLib uses zero for an absent end time.

## TagLib 2.3.2 boundary

The public model represents only what TagLib exposes: edition UID/default/ordered flags, direct chapter UID/start/end/hidden fields, and display text/language. It does not expose nested `ChapterAtom` hierarchies, `ChapterTrack`, `ChapterSegmentUID`, `ChapterProcess`, country/language extensions beyond the public display language, or arbitrary unknown EBML children. The parser's chapter model is therefore not a lossless representation of every Matroska Chapters element.

The binding permits mutation only for an eligible source that had no pre-existing Tags block and no reported complex elements, including Chapters and Attachments, at session creation. This avoids asking TagLib's renderer to rewrite chapter or other metadata that its public model cannot preserve. After this session creates chapters through the supported flat model, the same session can continue replacing them. A newly opened session over the saved file is read-only for Matroska chapter/tag mutation because it cannot establish that the file contains only the wrapper-authored flat representation.

`FAST` sessions whose source exceeds TagLib's 512 KiB scan window are not eligible for mutation because unseen complex elements may exist later in the Segment. `AVERAGE` or `ACCURATE` is required for large-source mutation eligibility.

## Save behavior and attachments

A chapter mutation marks the Matroska Working Copy dirty and enters the existing guarded `Matroska::File::save(WriteStyle)` path. The unchanged-copy byte-preserving save checkpoint remains in place. The safe-write eligibility check excludes sources with attachments, so the upstream serializer does not need to materialize deferred attachment payloads for a chapter write.

At the time of phase 4.16.3, image extraction and attachment mutation were deferred. Phase 4.16.4 adds independent attachment count and byte limits, metadata-only enumeration, bounded selected-payload reads, and read-only image-artwork adaptation. Existing source Attachments blocks remain ineligible for mutation.

## Resource limits

Edition, chapter, and display counts are bounded by `maxContainerItemsPerLevel` and `maxTotalContainerItems`; their structural depth is checked against `maxContainerDepth`. Display text and language use `maxTextFieldBytes`, the aggregate UTF-8 payload uses `maxMetadataBytes`, and display text/language fields use `maxTextFields`. The JNI transport checks array sizes and strings before constructing native records. These limits constrain the detached snapshots and mutation transport; they do not claim to cap every allocation already performed internally by TagLib's parser.

## Capabilities

- Available on Matroska sessions: `CHAPTERS_READ`.
- Available only on eligible writable sessions: `CHAPTERS_WRITE`, `CHAPTERS_CREATE`, and `CHAPTERS_REMOVE`.
- Not advertised: nested ChapterAtom access, chapter-track or segment references, chapter processes, generic EBML elements, attachments, or artwork.

## Verification boundary

The implementation is statically checked against the supplied TagLib 2.3.2 headers and implementation. The previous 4.16.1/4.16.2 Kotlin compilation error is corrected by using positional arguments for the Java `NativeMatroskaSimpleTag` constructor; Kotlin does not allow named arguments for Java constructors. Android/NDK compilation and runtime validation against real MKV/MKA files remain part of GitHub Actions and the project's integration workflow. This document does not claim an Android build was run locally.
