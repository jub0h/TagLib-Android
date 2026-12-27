# Phase 4.16.1 — Matroska File, Segment, and Info

## Scope

This phase admits `Matroska::File` and exposes the technical properties that TagLib 2.3.2 makes available through its public `Matroska::Properties` API. It also introduces public read-style and write-style selectors. Matroska metadata access and guarded flat SimpleTag operations were added in phase 4.16.2; direct chapter editions, chapters, and displays were added in phase 4.16.3. Phase 4.16.4 subsequently adds metadata-only attachment enumeration, bounded selected-payload reads, guarded attachment mutations for eligible empty sources, and read-only artwork extraction for image MIME attachments. Tracks and generic EBML traversal remain deferred.

## Parser admission

- The native parser checks `Matroska::File::isSupported(IOStream*)` before constructing the parser.
- The detected native format is `MATROSKA`, with MIME type `application/x-matroska`.
- The existing `WITH_MATROSKA` build gate was already enabled; no dependency, toolchain, or upstream source changes are required.
- The parser still validates `isOpen()`, `isValid()`, and a non-null common `AudioProperties` object before publishing a session.

## Read style

`OpenOptions.matroskaReadStyle` captures one of the TagLib `AudioProperties::ReadStyle` values:

| Kotlin value | TagLib value | Behavior |
|---|---|---|
| `FAST` | `Fast` | Bounded initial scan (TagLib's Matroska implementation limits the scan to 512 KiB). This is the default. |
| `AVERAGE` | `Average` | Scans the Segment for general audio properties. |
| `ACCURATE` | `Accurate` | Performs the additional SeekHead and Cues position validation required by TagLib. |

The selected style is retained by `NativeSession` and reused when saved-copy validation reparses a file. The checked descriptor stream's single-read and cumulative scan budgets remain active. These budgets do not claim to cap every allocation internal to TagLib. Because `FAST` can stop before Tags, Attachments, or Chapters later in a Segment, the Matroska mutation eligibility check (completed in 4.16.4) disables writes on FAST sessions whose source exceeds 512 KiB; use `AVERAGE` or `ACCURATE` when mutation of a large file is required.

## Public properties

`TagSession.matroskaAudioProperties` returns a detached `MatroskaAudioProperties` snapshot:

- `docType`: EBML document type, commonly `matroska` or `webm`.
- `docTypeVersion`: EBML document type version.
- `codecName`: TagLib's CodecID string for the first audio track whose properties it recognizes.
- `segmentTitle`: the general Segment name; it is not the Matroska tag `TITLE` value.
- `bitsPerSample`: bit depth reported for that recognized audio track.

Common duration, bitrate, sample rate, and channels continue to be exposed by `TagSession.audioProperties`. Empty strings and unavailable/non-positive numeric fields become `null` in Kotlin.

## Upstream API boundary

TagLib 2.3.2 exposes no public accessor for its internal Segment or Info object, the raw `TimestampScale`, a track collection, or per-track property records. The `codecName()` and `bitsPerSample()` values are results of TagLib's aggregate audio-properties parsing, not a track inventory. No private EBML header is included in the Android wrapper and no parallel EBML parser is introduced.

## Write style and save semantics

The public `MatroskaWriteStyle` values preserve the order of TagLib's `WriteStyle` values. The JNI bridge reserves zero for a save without an explicit style and translates the public values to the matching upstream entry:

- `COMPACT`
- `DO_NOT_SHRINK`
- `AVOID_INSERT`

TagLib's `Matroska::File::save()` calls `loadAttachedFileData()` before serialization, materializing every deferred attachment payload. Phase 4.16.1 therefore retained a byte-identical no-op save for unchanged copies. Phases 4.16.2–4.16.4 enable serialization only after a guarded SimpleTag/common-tag, Chapters, or attachment mutation on an eligible source with no pre-existing Tags, Chapters, Attachments, or other complex elements, including empty structural blocks; those files have no deferred source attachments or original chapters for the serializer to materialize. All other Matroska files retain the byte-identical no-op save path. Explicit write styles now reach the upstream serializer only for eligible changed copies.

Publishing a saved Matroska Working Copy remains available. The publish path is explicitly separated from metadata mutation checks.

## Capabilities and unavailable operations

The original phase 4.16.1 implementation advertised only `MATROSKA_AUDIO_PROPERTIES_READ`. Phase 4.16.2 adds `COMMON_TAG_READ`, `MULTI_VALUE_PROPERTIES`, `MATROSKA_SIMPLE_TAGS_READ`, and conditionally `COMMON_TAG_WRITE`/`MATROSKA_SIMPLE_TAGS_WRITE`. Phase 4.16.3 adds `CHAPTERS_READ` and conditionally `CHAPTERS_WRITE`, `CHAPTERS_CREATE`, and `CHAPTERS_REMOVE`. Tag-family lists remain empty because Matroska Tags are not an ID3/APEv2-style tag family. Phase 4.16.4 now exposes image MIME attachments through the read-only generic artwork adapter and adds dedicated attachment metadata/payload operations. Generic artwork mutation remains unavailable. Tracks, cues, SeekHead, and generic EBML element access remain future work.

The follow-up work is intentionally split across roadmap phases:

- 4.16.2 — tags and `SimpleTag`.
- 4.16.3 — chapters (direct editions, chapters, and displays only; nested atoms and unmodeled references remain unavailable).
- 4.16.4 — attachments.
- 4.16.5 — tracks, cues, and SeekHead.
- 4.16.6 — bounded EBML element wrappers.

## Verification boundary

The implementation is statically checked against the supplied TagLib 2.3.2 headers and implementation. Android/NDK compilation and runtime tests against real Matroska files are performed by the project's GitHub Actions and subsequent regression work; this document does not claim those tests were run locally.
