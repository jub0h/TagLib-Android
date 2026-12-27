# Phase 4.16.4 — Matroska Attachments

## Scope

This phase adds metadata-only attachment enumeration, bounded extraction of one attachment payload, and guarded attachment creation, replacement, and removal for Matroska sessions. It also exposes image attachments through the existing read-only generic artwork API.

## Public API

- `MatroskaAttachment` is a detached metadata snapshot containing the ordered attachment index, filename, media type, optional description, raw 64-bit UID bit pattern, and payload byte count.
- `MatroskaAttachmentInput` owns a defensive copy of a non-empty payload and the metadata required to create or replace an attachment. A zero UID requests a generated unique UID; replacement with zero preserves the selected attachment UID.
- `TagSession.matroskaAttachments()` returns metadata without loading or transporting binary payloads.
- `TagSession.readMatroskaAttachment(index)` reads one attachment under per-item and single-read byte limits.
- `TagSession.addMatroskaAttachment`, `replaceMatroskaAttachment`, `removeMatroskaAttachment`, and `removeAllMatroskaAttachments` use TagLib's public attachment objects only for eligible Working Copies.

## Deferred payload access

TagLib 2.3.2's public `Matroska::File::attachments()` calls `loadAttachedFileData()` and materializes all deferred attachment payloads. It is therefore unsuitable for metadata enumeration and selected-item extraction. The build applies a repository-owned, fail-closed CMake patch to the fetched pinned TagLib source. It adds a metadata snapshot method with an explicit count ceiling and a single-item reader that checks the declared size, seeks to the deferred data range, reads one payload, and restores the original stream position. The supplied `taglib-2.3.2/` reference archive is never modified by this phase.

## Write-preservation boundary

The existing Matroska mutation gate remains in force: only complete writable sources without pre-existing Tags, Chapters, Attachments, or other reported complex elements may be modified. This prevents `Matroska::File::save()` from eagerly loading unbounded source attachments and avoids rewriting unsupported or unknown source EBML children. Session-created attachments are owned in-memory payloads and are covered by the attachment count and byte budgets before serialization.

## Budgets

`ResourceLimits` adds `maxAttachmentBytes`, `maxAttachmentCount`, and `maxTotalAttachmentBytes`, with independent absolute ceilings. Metadata fields are validated against the session text/metadata limits. Payload extraction also respects `maxSingleReadBytes` and the JNI byte-array maximum. Enumeration returns metadata only, while aggregate payload accounting is performed without reading the payload bytes.

## Artwork mapping

Attachments whose MIME type begins with `image/` are included in `TagSession.artwork()` and can be extracted through `TagSession.getArtwork()`. The adapter reports `PictureType.OTHER`, no native picture type, and no image dimensions because Matroska Attachments do not represent those fields. Generic `ArtworkInput` writes remain disabled; attachment-aware writes use `MatroskaAttachmentInput`.

## Explicit limitations

- Image MIME metadata does not validate or decode the bytes.
- TagLib does not expose generic PictureType or dimensions for an attachment.
- Existing Attachments blocks are read-only through this binding because the upstream serializer reconstructs them and does not provide a lossless guarantee for arbitrary/unknown EBML children.
- The new configure-time source patch is pinned to the TagLib 2.3.2 source shape and fails closed if its expected header or implementation anchors change.
- This phase does not expose Tracks, Cues, SeekHead, or arbitrary EBML elements; those remain later roadmap work.
