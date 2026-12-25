# Phase 4.11.3 — MP4 Nero and QuickTime Chapters

## Scope

This phase exposes the two chapter representations supported by the pinned TagLib MP4 implementation:

- Nero chapters stored in `moov/udta/chpl`.
- QuickTime chapters stored as a `text` track referenced by an audio track through `tref/chap`.

The representations are independent. Every read, replacement, and removal selects `Mp4ChapterSystem.NERO` or `Mp4ChapterSystem.QUICKTIME`. The wrapper never merges both lists or silently chooses one as authoritative.

Bounded, read-only MP4 atom-tree inspection is provided by phase 4.11.4; arbitrary atom editing is not part of that phase. Advanced MP4 technical properties and structured STEM interpretation remain phase 4.11.5.

## Public model and operations

`Mp4ChapterSystem` selects `NERO` or `QUICKTIME`.

`Mp4Chapter` contains:

- `title`: UTF-8 chapter title.
- `startTimeMillis`: absolute start time in milliseconds.
- `durationMillis`: optional derived duration.

`Mp4ChapterList` contains the selected system, an `Mp4ChapterListState`, and a detached chapter list. The states are:

- `ABSENT`: no selected chapter representation is stored.
- `PRESENT`: the selected representation was parsed successfully. A valid Nero atom with zero entries is still present.
- `MALFORMED`: storage or its referenced track exists, but its structure or payload cannot be interpreted safely.

`TagSession` exposes:

```kotlin
fun mp4Chapters(system: Mp4ChapterSystem): Mp4ChapterList
fun setMp4Chapters(system: Mp4ChapterSystem, chapters: List<Mp4Chapter>): Boolean
fun removeMp4Chapters(system: Mp4ChapterSystem): Boolean
```

`setMp4Chapters(system, emptyList())` removes only the selected representation. The same operations are available from `TagWriteTransaction`; they stage mutations in declaration order and are saved once by the existing transaction mechanism.

The JNI DTO is detached. It carries state, titles, start times, and durations as primitive arrays; no TagLib object or pointer crosses the boundary.

## Duration semantics

TagLib's `MP4::Chapter` stores only a title and start time. Duration is not persisted as an independent chapter field.

The wrapper derives the duration of each non-final chapter from the next chapter's start time. The final chapter uses movie duration minus its start time only when a reliable positive movie duration is available and later than that start. Otherwise its `durationMillis` is `null`.

`durationMillis` is informational and is ignored by write operations. Only title and start time are serialized.

## Read validation and malformed storage

### Nero

The wrapper validates the `chpl` atom header and payload before interpreting chapter records. It checks the version-specific count offset, record boundaries, 100-nanosecond start-time values, UTF-8 title byte lengths, increasing millisecond start times, and the configured metadata/text budgets. It does not rely only on `NeroChapterList::read()`, because the upstream parser can report success while returning an empty or partial list for malformed payloads.

A malformed `chpl` payload remains distinguishable from an absent atom. A replacement or removal can proceed without parsing the old chapter payload when the atom and enclosing MP4 atom structure can be identified safely.

### QuickTime

The wrapper locates the audio track, its `tref/chap` reference, and the referenced `text` track. It validates the reference box structure and the chapter track's media time scale and sample tables (`stts`, `stsz`, `stsc`, and `stco`) before calling `QtChapterList::read()`. The supported reader path follows TagLib's `stco`-based sample-offset implementation; an alternate or incomplete table layout is reported as malformed rather than guessed.

The sample validation bounds table and sample allocations, verifies table counts and lengths, resolves sample offsets against the file length, checks that samples do not overlap, and validates the 16-bit text length before TagLib reads the title. The output count is checked against the sample count, allowing the single leading empty marker inserted by the TagLib writer for a first chapter that starts after zero.

A chapter reference whose track cannot be resolved to a `text` track is malformed. Absence is reported only when there is no `tref/chap` reference on the selected audio track.

Replacement and removal do not need to parse the existing QuickTime sample payload. They require a safely locatable audio/reference/track structure and bounded chunk-offset tables, then delegate the actual mutation to TagLib's `MP4::File` chapter holders. When those structural checks fail, the operation fails closed rather than claiming that malformed data was removed.

## Write validation and TagLib boundaries

All writes require a writable MP4 session and use `MP4::File::setNeroChapters()`, `setQtChapters()`, and the normal `MP4::File::save()` path. The wrapper does not call standalone chapter writers against the live file stream; this preserves TagLib's atom-tree and chapter-holder save lifecycle.

Common validation includes:

- non-negative, strictly increasing start times;
- valid UTF-8 supplied by Kotlin and no embedded NUL bytes;
- `maxTextFields`, `maxTextFieldBytes`, and aggregate `maxMetadataBytes` enforcement;
- detached Working Copy snapshots so reads after a staged mutation reflect the pending list.

Nero-specific limits:

- at most 255 chapters;
- at most 255 UTF-8 bytes per title, because the upstream writer silently truncates longer titles;
- millisecond start times must safely convert to the on-disk 100-nanosecond representation.

QuickTime-specific limits:

- at most 65,535 UTF-8 bytes per title, matching the 16-bit sample text-length field;
- chapter start times and movie duration must fit the writer's 32-bit millisecond timescale;
- a known, positive movie duration and a readable audio track are required;
- the pinned TagLib writer stores the raw movie duration in a 32-bit field internally, so unsupported version-1 `mvhd` durations are rejected instead of allowing a truncating write.

Before replacement/removal, the wrapper validates the chunk-offset tables and, for an existing QuickTime chapter track, checks that its sample tables resolve every sample into one bounded `mdat`. Malformed sample text can still be removed when its track and offsets are otherwise safe. Fragmented MP4 files containing top-level `moof` atoms are rejected for chapter mutations: TagLib's chapter writer does not update every possible `trun` data offset, so attempting an in-place rewrite would not be safe.

An explicit removal forces the relevant TagLib `ChapterHolder` to become modified even when its current cached list is empty. The temporary in-memory marker used for this purpose is replaced with an empty list before save and is never serialized.

## Working Copy and transaction behavior

Each chapter system has an independent per-session staged snapshot. After a successful setter or remover, a subsequent `mp4Chapters(system)` call returns the staged list/state rather than reparsing the original Working Copy bytes before TagLib saves the holder.

If TagLib throws after a chapter mutation has begun, the native session marks the write state failed and cannot continue as though the mutation were safely staged. The existing save/publication lifecycle remains responsible for saving, verifying, and publishing the Working Copy.

## Capabilities

MP4 advertises `CHAPTERS_READ` at the format and session levels. Writable MP4 sessions additionally advertise `CHAPTERS_WRITE`, `CHAPTERS_CREATE`, and `CHAPTERS_REMOVE`. The public capability set remains the intersection of format and session support; read-only sessions do not advertise mutations.

## Explicit limitations

- Nero and QuickTime lists may coexist and are intentionally read/written independently.
- Chapter duration is derived and cannot be set independently.
- QuickTime writes cannot be performed when the movie duration or audio track is unavailable or outside the supported TagLib representation.
- Malformed QuickTime structures can only be replaced/removed when the relevant track/reference and offset tables can be safely located.
- This phase does not expose atom snapshots, arbitrary track creation, edit lists, chapter-track sample editing, attachments, or structured STEM values. Phase 4.11.4 later adds bounded read-only atom inspection, not generic atom mutation.
## Phase 4.11.5 integration update

The MP4 item-list strip operation targets `moov/udta/meta` and the standalone `moov/udta/stem` atom. Nero chapters (`chpl`) and QuickTime chapter tracks are separate structures and are not explicitly selected by TagLib's `MP4::File::strip(MP4)` implementation. Chapter APIs and their independent storage semantics are unchanged by phase 4.11.5.
