# Resource Security Policy for New Metadata Structures

## 1. Purpose and scope

This document defines the resource-security contract that every future metadata
family and parser structure must follow. It maps the existing TagLib-Android
resource controls to the structures they actually protect, distinguishes
pre-allocation checks from post-materialization checks, and records the gaps
that must be closed before broader metadata support is admitted.

This is an architectural policy document. It does not change runtime limits,
parser admission, TagLib source, CMake patch scripts, JNI methods, or public API
behavior. Existing numeric limits remain provisional until they are validated
against the real and adversarial corpus.

The policy applies to untrusted source files and metadata, including values
whose declared lengths, counts, nesting, or compressed sizes originate in the
file. A format's upstream parser limit is defense in depth; it is not evidence
that every allocation made by that parser is bounded.

## 2. Security invariants

Every newly supported structure must satisfy all applicable invariants:

1. **Bound before allocation:** validate untrusted sizes and counts before
   allocating or reserving memory based on them whenever the parser exposes a
   suitable interception point.
2. **Bound individual and aggregate work:** a per-item ceiling does not replace
   a cumulative per-session ceiling.
3. **Bound nesting:** recursive or nested structures require an explicit depth
   ceiling before descending.
4. **Use checked arithmetic:** validate additions, multiplications, offsets,
   and conversions before performing them; avoid overflow-prone
   `current + requested > maximum` checks when subtraction-based checks are
   possible.
5. **Fail closed:** malformed, overflowing, unsupported, or over-budget input
   must not be treated as valid empty metadata, ordinary EOF, or a successful
   partial parse unless the public contract explicitly defines that outcome.
6. **Make exhaustion sticky:** once a session budget is exhausted, later
   operations must not silently reset or bypass the failure state.
7. **Keep ownership bounded:** temporary native objects, buffers, and JNI
   references must be released on every success and failure path.
8. **Do not claim unmeasured protection:** metrics and snapshot limits must not
   be described as a hard bound on TagLib's total heap usage.
9. **Preserve unknown data by default:** do not discard or reinterpret unknown
   metadata as a side effect of reading or editing known fields. Removal must
   be explicit.

## 3. Resource-control layers

The current implementation has several distinct protection layers. They are
complementary and must not be conflated.

| Layer | Existing control | What it bounds | Important limitation |
|---|---|---|---|
| Source admission | `maxFileSizeBytes` | Accepted source length when a finite ceiling is configured. | `null` disables only this source-size ceiling; other controls remain active. |
| Individual source read | `maxSingleReadBytes` | One checked stream read request/allocation. | Does not cap all parser-owned allocations or total source traversal. |
| Session traversal | `maxScanBytes`, `maxScanReadOperations`, `maxScanSeekOperations` | Cumulative bytes read through `readBlock()`, non-empty `readBlock()` calls counted by the stream, and `seek()` invocations counted by the stream for the session. | Does not measure bytes copied or allocated internally outside the checked stream. |
| Text snapshot/input | `maxTextFieldBytes`, `maxTextFields`, `maxMetadataBytes` | UTF-8 text values and aggregate textual metadata handled by the common-property snapshot and mutation paths. | Snapshot limits are checked after TagLib has produced its property model and after each value is converted to UTF-8. They are not parser-allocation ceilings. |
| Artwork transfer | `maxArtworkCount`, `maxArtworkBytes`, `maxTotalArtworkBytes` | Artwork count, each picture's byte count, and cumulative picture bytes accepted for the detached JNI snapshot. | TagLib's normalized complex-property list and each `ByteVector` may already have been materialized before these checks. |
| Container traversal | `ContainerLimits` | Instrumented structure count, selected per-level counts, and selected nesting depth. | Coverage is format/path-specific; the three values are not applied to every TagLib container. |
| Compressed ID3v2 frame expansion | `CompressionLimits` | Compressed input per frame, expected output per frame, ratio, cumulative compressed/expanded bytes, and decompression attempts. | Applies to the patched ID3v2 compressed-frame path, not every compression algorithm or binary payload in TagLib. |

The source traversal counters are cumulative for the lifetime of the native
session. Container and compression states are owned by `NativeSession`; scoped
thread-local hooks only make the correct session state available while a
TagLib operation is running. A scope must restore the previous thread-local
pointer when it exits.

## 4. Current resource profiles and absolute ceilings

The following values are read from the current Kotlin value objects and
`ResourceLimitProfiles`. They describe the current implementation, not a
claim that these values are optimal or universally safe.

### 4.1 Profile values

| Resource | `SAFE_DEFAULTS` | `RELAXED` | Absolute accepted maximum |
|---|---:|---:|---:|
| Source size | 8 GiB | 32 GiB | 64 GiB |
| Single read | 16 MiB | 64 MiB | 256 MiB |
| Text metadata aggregate | 64 MiB | 256 MiB | 512 MiB |
| Text field | 1 MiB | 4 MiB | 16 MiB |
| Text field count | 10,000 | 50,000 | 250,000 |
| Artwork per item | 8 MiB | 32 MiB | 32 MiB |
| Artwork count | 16 | 64 | 256 |
| Artwork aggregate | 24 MiB | 64 MiB | 64 MiB |
| Container depth | 32 | 128 | 256 |
| Container items per level | 4,096 | 16,384 | 65,536 |
| Total container items | 16,384 | 65,536 | 1,000,000 |
| Compressed input per ID3v2 frame | 64 MiB | 256 MiB | 256 MiB |
| Expanded output per ID3v2 frame | 64 MiB | 256 MiB | 256 MiB |
| Compression ratio | 64 | 256 | 1,024 |
| Cumulative compressed input | 64 MiB | 256 MiB | 1 GiB |
| Cumulative expanded output | 64 MiB | 256 MiB | 1 GiB |
| Decompression operations | 50,000 | 200,000 | 1,000,000 |
| Scan bytes | 1 GiB | 4 GiB | 8 GiB |
| Scan read operations | 1,000,000 | 4,000,000 | 16,000,000 |
| Scan seek operations | 1,000,000 | 4,000,000 | 16,000,000 |

The optional source-size value may be `null`; the other resource values must
remain positive and within their absolute ceilings. Cross-field validation
requires the per-frame compressed and expanded ceilings not to exceed their
respective cumulative ceilings, and the configured container per-level ceiling
not to exceed its total-item ceiling.

### 4.2 Policy for changing values

Do not raise a default or absolute ceiling solely because a valid file was
rejected. A proposed change must include:

- representative real files demonstrating the compatibility need;
- adversarial fixtures around the old and proposed boundaries;
- evidence that checks happen before the allocation or traversal they intend
to bound;
- memory and execution-cost measurements on supported Android ABIs;
- review of interactions with cumulative and cross-field budgets; and
- updated documentation and regression tests.

`RELAXED` remains finite. It is not an unbounded or trusted-input mode.

## 5. Structure coverage matrix

The matrix below distinguishes current upstream/parser ceilings, the session
hooks added by TagLib-Android, and remaining coverage gaps. “Upstream ceiling”
means a constant or structural check in the pinned TagLib 2.3.2 source; it does
not imply a configurable per-item byte ceiling.

| Structure | Current upstream / parser protection | TagLib-Android session protection | Coverage status and gap |
|---|---|---|---|
| ID3v2 frames | `MAX_ID3V2_FRAME_COUNT` = 50,000. | Each top-level parsed frame is counted by `maxTotalContainerItems`. | No general per-frame payload-byte ceiling is added by the container hook. Compressed frames have the separate decompression policy below. Nested CHAP/CTOC subframe trees do not have a dedicated chapter/subframe budget in this phase. |
| APE items | `MAX_APE_ITEM_COUNT` = 50,000. | Each parsed item is counted by `maxTotalContainerItems`. | No independent per-item binary payload or aggregate APE-value byte budget is added here. |
| ASF header objects | Header object count is checked against `MAX_ASF_HEADER_OBJECT_COUNT` = 50,000. | Declared header object count is checked against the session total ceiling; parsed header-extension child objects are counted cumulatively. | No general ASF attribute byte budget or attachment-specific budget is implemented. |
| MP4 atoms | `MAX_MP4_ATOM_COUNT` = 50,000 globally, `MAX_MP4_ATOM_COUNT_PER_LEVEL` = 50,000, and `MAX_MP4_ATOM_DEPTH` = 64. | Atom visits are counted cumulatively; nested depth and per-level child count are checked against session limits. | This is the current path with explicit use of all three container dimensions. Atom payload bytes are not given a separate generic session byte budget by these hooks. |
| FLAC metadata blocks | `MAX_FLAC_METADATA_BLOCK_COUNT` = 50,000. | Each scanned metadata block is counted cumulatively. | No per-block binary byte budget is introduced by the count hook. |
| RIFF chunks | `MAX_RIFF_CHUNK_COUNT` = 50,000. | Each indexed chunk is counted cumulatively. | No separate aggregate chunk-payload byte budget is introduced by the count hook. |
| Xiph comment fields | `MAX_XIPH_COMMENT_FIELD_COUNT` = 50,000 and a consistency check against the remaining serialized data length. | The declared field count is checked against `maxTotalContainerItems`. | The current hook checks the declared count but does not increment the shared total-item counter once per comment field. Text snapshot limits apply later when common properties are converted. |
| Ogg pages | No equivalent fixed page-count ceiling was identified in the patched `readPages()` path. | Each newly indexed page is counted against the total-item and per-level session ceilings. | The hook is active only while the session budget scope is installed. Packet payload size and source traversal are governed by their separate parser/stream controls. |
| Compressed ID3v2 frame | TagLib's original fixed output/ratio checks are replaced by the session-aware bounded decompressor. | Per-frame input/output, ratio, cumulative input/output, and operation limits are checked before the expanded output buffer is allocated. | This does not cover arbitrary compressed fields in other formats. |
| Chapters (`CHAP` / `CTOC`) | ID3v2 top-level frame parsing has the frame-count ceiling. | The outer ID3v2 frame is covered by the ID3 frame count hook. | No independently configured chapter count, subframe count, chapter nesting depth, or chapter-specific byte budget exists. Do not infer that the outer frame count fully bounds every nested chapter allocation. |
| Attachments / embedded arbitrary objects | TagLib has format-specific object concepts, but the current public TagLib-Android API does not expose a general attachment family. ID3 GEOB is a TagLib complex property, not a general attachment API in this project. | No general attachment-specific count or byte budget exists. | A future attachment family must define per-item and aggregate bytes, count, MIME/name/text limits, extraction behavior, and pre-allocation enforcement before admission. |
| Embedded pictures | TagLib's format parser materializes the relevant picture structures. | `maxArtworkCount`, `maxArtworkBytes`, and `maxTotalArtworkBytes` are checked in the native snapshot/transfer path. | These checks bound the detached snapshot and JNI transfer, not every allocation made while TagLib builds the picture list or picture `ByteVector`s. |

The current container hook implementations are intentionally narrower than
their public configuration names might suggest:

- `containerBudgetCountTotal()` increments a session-wide count and is used by
  the ID3v2, APE, ASF extension-child, FLAC, RIFF, MP4, and Ogg page hooks.
- `containerBudgetCheckDeclared()` compares a declared count to the configured
  total ceiling without reserving or incrementing that many items. It is used
  for the ASF header-object count and Xiph comment-field count.
- `containerBudgetCheckDepth()` records the maximum observed depth and checks
  the configured depth ceiling. The current patch uses it for MP4 atoms.
- `containerBudgetCheckLevel()` checks the current level count. The current
  patch uses it for MP4 children and indexed Ogg pages.

A future family must not assume that every `ContainerLimits` field is
automatically enforced merely because the family calls one container hook.
The exact hook and the point at which it runs must be reviewed per structure.

## 6. Binary payload and decompression policy

### 6.1 Binary data budgets

Every future binary payload family must define at least:

- maximum bytes for one item;
- maximum aggregate bytes for all items in one session operation;
- maximum number of items;
- whether bytes are copied, decoded, expanded, or streamed;
- the earliest point at which the size is known; and
- whether the limit is enforced before allocation, after parser materialization,
  or only before JNI transfer.

Do not reuse `maxMetadataBytes` as a generic binary budget. It currently bounds
textual metadata snapshots and validated textual mutation inputs. Do not reuse
artwork limits for non-picture attachments without explicitly extending and
validating the contract.

When a length is read from untrusted input, validate it against the relevant
per-item and aggregate ceilings and against the remaining source/container
extent before allocating. For cumulative arithmetic, prefer:

`requestedBytes <= maximumBytes - min(consumedBytes, maximumBytes)`

or an equivalent checked-add helper. Never trust a declared size merely
because it fits in the native integer type.

### 6.2 Compressed data

The current decompression implementation is specific to compressed ID3v2
frames. It checks the operation count, compressed payload bounds within the
already available frame buffer, per-frame input size, cumulative input size,
expected output size, cumulative expanded size, compression ratio, and zlib
input representability before allocating the output `ByteVector`.

The compressed input is referenced in-place in the existing frame buffer; it
is not copied into a second input-sized `ByteVector` by the helper. The output
buffer is allocated only after the checks. Allocation failures are recorded as
`nativeCompressionAllocation`; zlib memory failures use the same resource
failure classification. Malformed or inconsistent compressed data is
classified separately from a resource-limit failure.

Future compressed structures must additionally consider streaming expansion
when the format permits it. If the expanded size is not reliably declared,
output must be produced through a bounded sink that refuses writes before the
aggregate output ceiling is exceeded. Never decompress into an unbounded
intermediate buffer and check its size afterward.

### 6.3 Recursive and nested structures

Any recursive parser or nested list/map/tree must declare:

- maximum nesting depth;
- maximum children per node;
- maximum total nodes per session;
- maximum serialized bytes per node and in aggregate, where applicable; and
- a checked strategy for declared child counts and offset arithmetic.

The existing `maxContainerDepth` is currently enforced by the MP4 atom patch,
not universally. A new parser must install and consult the relevant depth hook
before descending. A post-parse depth measurement is diagnostic only and is not
an enforcement mechanism.

## 7. Text and metadata policy

Text limits apply to UTF-8 byte length, not merely Kotlin character count.
Malformed surrogate sequences and embedded NUL characters are rejected on the
common metadata mutation path. Native snapshots count UTF-8 bytes and fields
while building the detached common-property result.

Future textual metadata families must define:

- maximum UTF-8 bytes per field;
- maximum field count;
- aggregate UTF-8 bytes;
- maximum key/name/description length;
- handling of invalid encodings and embedded NULs; and
- whether the parser has already materialized the source string before the
  application-level check.

If a format exposes both a declared field count and actual parsed fields,
validate the declared count before reserve/allocation and count actual entries
as they are accepted. A declared-count guard alone is not a cumulative
accounting mechanism.

## 8. Unknown metadata: preserve, report, do not interpret, explicit removal

The default policy for future metadata APIs is:

### Preserve

Reading known fields or editing a known common property must not intentionally
remove unrelated unknown metadata. Use TagLib operations whose preservation
behavior is understood for the specific format and mutation. Preservation must
be verified per format and write path; this policy does not claim that every
TagLib rewrite preserves every unknown byte sequence.

### Report

If TagLib exposes an unsupported property or an unknown identifier through the
current operation, return it through the established unsupported/unhandled
reporting mechanism. Do not fabricate a decoded value when the raw value is not
available.

### Do not interpret

Unknown frame IDs, item types, attribute types, atom types, block types,
attachment kinds, enum values, or discriminants must not be coerced into a
known variant based only on a similar numeric value or name. Preserve their
stable raw identifier where the transport contract allows it.

### Remove only on explicit request

Destructive cleanup of unsupported/unknown metadata must be a separate,
explicit operation. It must not be hidden inside ordinary common-property
writes, normalization, or snapshot conversion. The existing
`removeUnsupportedProperties` operation is explicit for the unsupported
property identifiers it accepts; it is not a universal raw-frame or raw-object
removal API.

## 9. Fail-closed TagLib upstream patch policy

The project pins TagLib `v2.3.2` and applies three source modifications during
CMake configuration:

| Script | Upstream target | Purpose |
|---|---|---|
| `apply_taglib_compression_patch.cmake` | `taglib/mpeg/id3v2/id3v2frame.cpp` | Routes compressed ID3v2 frame expansion through the session-aware bounded decompressor. |
| `apply_taglib_container_patch.cmake` | MP4, FLAC, RIFF, ASF, ID3v2, APE, and Xiph parser sources | Connects existing parser count/depth checks to the session container-budget hooks. |
| `apply_taglib_scan_patch.cmake` | `taglib/ogg/oggfile.cpp` | Counts indexed Ogg pages against the session container budget. |

### 9.1 Required patch properties

Every future upstream patch must:

1. target the exact pinned TagLib source version;
2. modify the smallest practical source region;
3. verify every expected source file and replacement anchor;
4. fail configuration if an anchor is missing, duplicated unexpectedly, or has
   changed in a way that makes the patch unsafe;
5. distinguish pristine, fully patched, and partially patched source states;
6. reject a partially patched state instead of silently skipping the remaining
   replacements;
7. be idempotent only after verifying all expected modifications, not merely
   one marker token;
8. have validation for pristine source, already-patched source, partial source,
   and upstream drift; and
9. document the affected parser path, enforcement point, and limitations.

### 9.2 Audit of the three current scripts

The three scripts were executed in their CMake order against a fresh extraction
of the supplied TagLib 2.3.2 source archive. All three completed successfully
and applied their expected modifications to the pinned source.

The audit also identified a hardening gap in their already-patched detection:

- the compression script sees its include marker and checks for the presence
  of `decompressId3Frame`, then returns without verifying every replacement;
- the container script sees its header marker and checks for any
  `containerBudget` reference, then skips the remaining replacements for that
  source file; and
- the Ogg scan script uses the same marker-plus-one-reference pattern.

Consequently, a source file containing the marker and one expected symbol but
missing another replacement could be treated as already patched. The scripts
fail when an expected replacement anchor is missing on a pristine source, but
their current idempotency guards do not prove completeness of an already
modified source. A synthetic partial-state check reproduced this for all three
scripts: after one injected replacement was removed while its marker and
another expected symbol remained, rerunning the corresponding script completed
successfully and skipped the missing replacement. This is a documented gap,
not a claim that the scripts are fully partial-state-safe.

Hardening these guards is a separate implementation task. It must validate
all expected markers for each target file and add explicit pristine,
complete, partial, and upstream-drift checks. No upstream script is modified
by this documentation phase.

## 10. Error and exhaustion behavior

A resource rejection must use the existing structured native error path and a
stable resource name. Do not encode programmatic identity only in a message
string. When a numeric measurement is available, report the attempted value
and configured maximum; use the existing unavailable-value convention only
when no reliable measurement exists.

Resource exhaustion must be distinguishable from malformed input, ordinary
unsupported format, I/O failure, and allocation failure. Do not convert a
budget failure into an empty list, null metadata value, successful truncated
snapshot, or EOF.

If TagLib's API cannot propagate a specific failure directly, the session-owned
budget state must retain the first failure and the JNI boundary must inspect
it after the operation, as the existing container and compression paths do.
Every newly added scope must restore thread-local state on all exits.

## 11. Mandatory admission checklist for every new metadata family

A family is not ready for implementation review until its design answers all
applicable questions below.

### Structure and count

- [ ] What are the individual objects (frames, items, attributes, blocks,
      atoms, chunks, chapters, attachments, nested entries)?
- [ ] What is the maximum count per item/level and total per session?
- [ ] Are counts declared by untrusted input? Are they checked before reserve
      or allocation?
- [ ] Are actual accepted elements counted, rather than only checking the
      declared count?

### Size and bytes

- [ ] What is the maximum serialized size of one object?
- [ ] What is the maximum decoded/expanded payload size?
- [ ] What is the aggregate byte budget across the operation/session?
- [ ] Is the payload copied, decoded, expanded, streamed, or retained?
- [ ] Does the check run before the allocation it is intended to prevent?

### Nesting and arithmetic

- [ ] Can the structure recurse or contain child structures?
- [ ] What depth and per-level limits apply, and are they enforced before
      descending?
- [ ] Are offset, length, count, multiplication, and cumulative additions
      overflow-checked before use?
- [ ] Are declared extents validated against the remaining source/container?

### Unknown and malformed data

- [ ] Are unknown identifiers preserved and reported where possible?
- [ ] Are unknown discriminants left uninterpreted rather than coerced?
- [ ] Are malformed/truncated inputs distinguished from resource exhaustion?
- [ ] Is deletion of unknown data possible only through an explicit operation?

### Native/JNI lifecycle

- [ ] Are snapshots detached from TagLib object lifetimes?
- [ ] Are native temporaries and JNI local/global references released on every
      path?
- [ ] Are session budgets installed around every parser operation, including
      lazy parsing and write validation where applicable?
- [ ] Is the first resource failure sticky and checked before returning success?
- [ ] Are large collections transported without creating avoidable duplicate
      copies?

### Verification

- [ ] Are boundary fixtures present at limit - 1, limit, and limit + 1?
- [ ] Are overflow, truncated, inconsistent-count, deep-nesting, and repeated
      item fixtures covered?
- [ ] Are real-world files from the supported corpus included?
- [ ] Are the production upstream patch scripts tested against pristine,
      already-patched, partially-patched, and changed upstream sources?
- [ ] Are memory and execution costs measured on the supported ABIs?

## 12. Explicit gaps and follow-up work

This phase records policy and current coverage; it does not close the following
implementation gaps:

1. Add a generic, pre-allocation binary payload budget for metadata families
   that are not covered by artwork or compressed ID3v2 controls.
2. Add dedicated chapter and nested ID3 subframe count/depth/byte controls
   before exposing chapter editing or extraction.
3. Define attachment-specific count, per-item, aggregate-byte, and text/MIME
   limits before exposing a general attachment API.
4. Extend or refine parser instrumentation where a structure currently has
   only a declared-count check or a post-materialization snapshot check.
5. Strengthen all three upstream patch scripts so already-patched detection
   verifies every replacement and rejects partial states.
6. Add the real/adversarial regression coverage assigned to the roadmap's
   validation phases; current defaults remain provisional until then.
7. Evaluate whether future formats such as Matroska can enforce the same
   admission contract before they are added to the supported parser set.

## 13. Non-goals

This policy does not promise a hard cap on total process RSS or every internal
TagLib allocation. Such a guarantee would require comprehensive instrumentation
of every allocation path or isolation in a separately constrained process.
It also does not guarantee preservation of every unknown byte across every
format rewrite, nor does it admit formats or metadata families that are not
currently exposed by the public API.

The enforceable claim must always be stated narrowly: each named limit bounds
the exact operation, structure, and point in the data path where its check is
implemented.
