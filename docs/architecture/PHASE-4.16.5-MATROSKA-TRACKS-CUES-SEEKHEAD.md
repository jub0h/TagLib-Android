# Phase 4.16.5 — Matroska Tracks, Cues, SeekHead, and EBML Inspection

## Scope

This phase adds detached, read-only inspection of Matroska TrackEntry records, CuePoints, SeekHead targets, and a bounded structural/scalar view of Segment EBML elements. It also fixes the missing Kotlin imports for the Matroska attachment DTO models that caused the preceding 4.16.4 CI compilation failure.

## Public API

`TagSession` exposes four operations:

- `matroskaTracks()` — ordered TrackEntry property snapshots.
- `matroskaCuePoints()` — ordered CuePoints with their per-track positions.
- `matroskaSeekHeadEntries()` — ordered SeekHead targets and positions.
- `matroskaEbmlSnapshot()` — a bounded detached descriptor view of recognized Segment elements.

`MatroskaTrack` covers identity and type, codec ID/name/language, enabled/default/forced flags, default duration, codec delay, seek pre-roll, audio frequency/channels/bit depth, and video pixel/display dimensions/display unit where parsed. The earlier `MatroskaAudioProperties` remains the aggregate properties view for the first recognized audio track; it is not replaced by the per-track collection.

`MatroskaCuePoint` preserves cue time in Segment ticks and contains ordered `MatroskaCueTrackPosition` values. Positions are Segment-relative. Optional relative position, block number, duration, codec state, and reference times are preserved as nullable/ordered data.

`MatroskaSeekHeadEntry` retains the target EBML ID and Segment-relative position. The absolute file offset is computed only when the required base and checked addition are available; otherwise it is null.

`MatroskaEbmlSnapshot` contains immutable `MatroskaEbmlElement` descriptors and a completeness flag. Element descriptors include ID, absolute offset, header/data/total sizes, depth, parent ID, payload kind, and optional decoded scalar values.

## Numeric and offset semantics

EBML unsigned 64-bit values and UIDs cross JNI as raw 64-bit bit patterns. Kotlin exposes these as `Long`; values with the high bit set therefore appear negative and must be interpreted as unsigned bit patterns by callers.

Cue timestamps and cue durations remain Segment ticks. This phase does not expose the original `TimestampScale`, so it does not invent a nanosecond conversion. Cue cluster/relative positions and SeekHead positions are relative to Segment data. SeekHead's optional absolute position is separately checked and never replaces the original relative value.

## EBML snapshot limits and payload policy

The Segment snapshot is capped at 50,000 element descriptors and depth 64. The session's container, text-field, and metadata limits are also applied before the DTOs reach Kotlin. `isComplete` is false if the source scan or bounded traversal is incomplete.

The snapshot is structural/scalar inspection, not binary extraction. Binary and deferred-binary payload bytes are never copied, `payloadBytesExposed` remains false, and no TagLib EBML object or pointer is retained by the session API.

## Capabilities and write policy

The following capabilities are added for Matroska sessions:

- `MATROSKA_TRACKS_READ`
- `MATROSKA_CUES_READ`
- `MATROSKA_SEEK_HEAD_READ`
- `MATROSKA_EBML_ELEMENTS_READ`

All four are read-only. There are no track, Cue, SeekHead, or EBML mutation APIs in this phase.

## Upstream boundary and implementation

TagLib 2.3.2 installs no public TrackEntry, CuePoint, SeekHead, Segment, or EBML element object interface. The implementation therefore applies a repository-owned, fail-closed, idempotent CMake configure-time patch to the exact pinned TagLib 2.3.2 parser source in the FetchContent build tree. The project's TagLib source archive remains untouched.

The patch captures detached parser snapshots while TagLib reads the file and exposes narrow internal accessors consumed by the native operation layer. Kotlin receives ordinary Java DTOs and immutable Kotlin models only. Unknown or unsupported fields are not represented as if they were understood, and no live native object escapes the session.

## Explicit exclusions

This phase does not implement a raw `TimestampScale` accessor, full EBML typed wrappers, VINT decoding/validation APIs, binary/deferred-binary element payload reads, general Segment/Info mutation, chapter track/segment/process references, or lossless arbitrary unknown-element rewriting. These remain for phase 4.16.6 or dedicated later work.
