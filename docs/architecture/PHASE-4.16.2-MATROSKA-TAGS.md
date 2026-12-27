# Phase 4.16.2 — Matroska Tags and SimpleTags

## Scope

This phase adds common Matroska PropertyMap reads and a detached Kotlin/JNI model for the direct-child SimpleTag list exposed by TagLib 2.3.2. It also adds guarded creation, replacement, indexed removal, and clear operations for eligible Working Copies. It does not expose recursive nested SimpleTags, attachments, tracks, Cues, SeekHead, or arbitrary EBML elements. Direct Matroska chapter editions, chapters, and displays are handled separately by phase 4.16.3.

## Public API

`TagSession.matroskaSimpleTags()` returns an immutable list of `MatroskaSimpleTag` values. Each value carries its name, either UTF-8 text or a defensive copy of binary bytes, target-type value, language, default-language flag, and track/edition/chapter/attachment UIDs. UID values preserve their raw unsigned 64-bit bit pattern in Kotlin `Long`; values with the high bit set appear negative.

The session also exposes `addMatroskaSimpleTag`, `replaceMatroskaSimpleTag`, `removeMatroskaSimpleTag`, and `removeAllMatroskaSimpleTags`. These Boolean operations return `false` when the current session does not advertise `MATROSKA_SIMPLE_TAGS_WRITE`, or when the selected indexed record does not exist. Input validation and mutation failures are still reported through the standard TagLib exception surface.

Common `TagSession` fields and `properties()` use TagLib's Matroska common PropertyMap projection. `COMMON_TAG_READ` and `MULTI_VALUE_PROPERTIES` are advertised for Matroska. `COMMON_TAG_WRITE` is session-gated by the same source-eligibility rule as SimpleTag mutations.

## TagLib 2.3.2 boundary

The public `Matroska::Tag::simpleTagsList()` returns a flat list. In the supplied upstream implementation, `EBML::MkTags::parse()` visits only the direct SimpleTag children of each Tag and does not recursively materialize nested SimpleTag children. `Matroska::Tag::renderInternal()` reconstructs the Tags block from this flat collection, emitting the recognized text/binary value, language, default-language flag, and Tag-level target/UID metadata. It does not preserve unmodeled nested SimpleTag children or arbitrary unknown EBML children from the original Tags block when rewritten.

The binding therefore refuses mutations when the original source already has a Tags block. This avoids rewriting a source Tags block through an incomplete flattened representation. The current `Matroska::SimpleTag` model stores target type and UIDs per record in the public TagLib API, so those values are returned and passed back individually; the upstream writer groups/serializes them according to its own Tag implementation.

## Safe-write eligibility

A Matroska session advertises `COMMON_TAG_WRITE` and `MATROSKA_SIMPLE_TAGS_WRITE` only if all of the following are true at session creation:

- the source has no pre-existing Tags block (`Matroska::File::tag(false)` is null);
- TagLib's `Matroska::File::complexPropertyKeys()` reports no complex elements;
- the read style scanned the complete Segment. A `FAST` session is considered incomplete for mutation when the source is larger than TagLib's 512 KiB FAST scan window;
- the private Working Copy and checked stream are writable.

The complex-key preflight identifies attachments and chapter metadata without requesting attachment payload bytes. It may lazily allocate an empty in-memory common Tag object through TagLib's base `File::complexPropertyKeys()` implementation; it does not alter the source bytes. Because `FAST` can stop before a Tags, Attachments, or Chapters element later in a large Segment, those sessions remain read-only even when no such elements were seen in the scanned prefix. Open a large source with `AVERAGE` or `ACCURATE` when mutation is required. A source with pre-existing Tags, attachments, chapters, other reported complex values, or an incomplete FAST scan remains readable but does not expose mutation capabilities.

Once a new Tags block is created by this session, it contains only data authored through the flat public model. The same in-memory session remains eligible for later changes after a successful save. A newly opened session over that now-tagged file is intentionally read-only for Matroska tag mutation because the binding cannot prove that an arbitrary external Tags block has no nested or unknown children.

## Save and artwork behavior

Unchanged Matroska Working Copies continue to use a byte-identical save checkpoint. When a guarded metadata mutation is pending, `save()` calls `Matroska::File::save()` or the selected `save(WriteStyle)` overload, validates the saved copy by reopening it with the session's Matroska read style, and clears the dirty flag only after validation succeeds. The serializer's eager attachment-data loading is safe under the eligibility rule because the source had no reported attachments.

At the time of phase 4.16.2, Matroska pictures were not connected to the artwork API. Phase 4.16.4 now exposes image MIME attachments through bounded, read-only generic artwork extraction and keeps generic `ArtworkInput` mutation disabled. Selected reads use the dedicated attachment adapter rather than `Matroska::File::complexProperties("PICTURE")` or the eager public `File::attachments()` accessor.

## Resource limits

The flat SimpleTag list is bounded by `maxContainerItemsPerLevel`, `maxTotalContainerItems`, and a minimum nesting depth of one when non-empty. UTF-8 names, language strings, and text values use `maxTextFieldBytes`, the aggregate text/binary snapshot uses `maxMetadataBytes`, and text-field count uses `maxTextFields`. Binary input is copied into an owned `ByteVector` only after checking the metadata and JNI-array ceilings. These limits bound the detached snapshot and mutation transport; they do not prevent allocations already performed internally by TagLib while parsing. No recursive nesting is claimed because TagLib's public API does not expose it.

## Capabilities

- Always available on Matroska sessions: `COMMON_TAG_READ`, `MULTI_VALUE_PROPERTIES`, `MATROSKA_AUDIO_PROPERTIES_READ`, `MATROSKA_SIMPLE_TAGS_READ`.
- Available only for eligible writable sessions: `COMMON_TAG_WRITE`, `MATROSKA_SIMPLE_TAGS_WRITE`.
- Not advertised by this SimpleTag API: embedded pictures, attachments, tracks, Cues, SeekHead, generic EBML elements, or tag-family operations. Chapter capabilities are added separately in phase 4.16.3.

## Verification boundary

The implementation is checked against the supplied TagLib 2.3.2 source and repository contracts. Android/NDK compilation and runtime validation against real MKV/MKA files remain part of the project's GitHub Actions and integration workflow; this document does not claim those builds or runtime tests were run locally.
