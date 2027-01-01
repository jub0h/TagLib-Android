# Native host test suite

This host-only suite exercises the production `CheckedFdIOStream`, the
session-scoped compression/container budget helpers, selected TagLib parser
paths, and a deterministic functional matrix across every format family
enabled by the library. It is built separately from the Android JNI shared
library.

## Shared production configuration

Both `lib/src/main/cpp/CMakeLists.txt` and this test project include
`lib/src/main/cpp/taglib_android_upstream.cmake`. That file is the single source
of truth for:

- The exact TagLib source revision used by the Android production build.
- The enabled TagLib format options.
- All eight fail-closed source patches used by production.
- The session-scoped compression/container budget sources and include paths.
- The TagLib header include-directory list.

The source is pinned to commit
`deadc2990767dfbda0701e0ab35fdeea653db08f`. It is pinned by commit hash rather
than the moving `v2.3.2` tag, so a tag update cannot silently change the test
backend. Both build graphs apply the same patches in the same order:

1. ID3v2 decompression budget.
2. Short-file guard for TagLib's ID3v1 backward seek.
3. Container traversal budget.
4. Ogg page traversal budget.
5. Bounded Matroska attachment inspection.
6. Matroska track/cue/SeekHead/EBML inspection snapshots.
7. Matroska EBML safety and separately budgeted binary reads.
8. `PropertyMap::removeEmpty()` preservation of unsupported metadata entries.

Each patch validates its expected upstream source and stops configuration
rather than silently applying against an unexpected source layout.

## 4.19.1 parser and resource regression baseline

The deterministic regression suite covers:

- **MPEG/ID3v2:** header and frame truncation, synchsafe-size rejection,
  compressed-frame decompression budgets, and large frame-count limits.
- **FLAC:** STREAMINFO placement/length, metadata-block truncation, picture
  header truncation, and metadata-block count limits.
- **Ogg Vorbis:** capture/header truncation, lacing boundaries, packet
  truncation, page traversal and page-count limits.
- **MP4/M4A:** normal and extended atom headers, invalid sizes, nested
  containers, atom traversal and container-item limits.
- **APE:** footer and item boundaries, invalid counts, malformed keys/values,
  and item-count limits.
- **TagLib `PropertyMap`:** case-insensitive key behavior, append/replace/merge,
  unsupported-data preservation, erase and empty-value removal.
- **Checked descriptor I/O:** read/seek budgets, short reads, injected read
  failures, truncated sources, resource-limit classification, and preservation
  of read-only source bytes.
- **Session-scoped budgets:** per-level and cumulative container-item limits,
  container-depth limits, decompression-operation limits, and compression
  ratio limits.

`generate_corpus.py` creates the malformed and boundary fixtures deterministically
in the build directory. It also creates compact per-format fuzz seeds, adds
upstream TagLib fixtures up to 128 KiB to exercise valid structures, and keeps
large stress fixtures out of the mutation corpora.

## 4.19.2 functional format matrix

`native_format_matrix` reads 27 fixtures from the `tests/data` directory of the
same pinned TagLib source checkout used by production. The matrix covers:

- MPEG with ID3v1, ID3v2, and APEv2 combinations.
- FLAC and Ogg FLAC.
- Ogg Vorbis, Opus, and Speex.
- MP4, APE, and ASF.
- WAV and AIFF.
- DSF and DSDIFF.
- MPC, TrueAudio, WavPack, and Shorten.
- Matroska.
- MOD, IT, S3M, and XM.

For each fixture the test checks the selected parser, validity, generic tag
access, generic `PropertyMap` access, and audio-property access. It also
checks empty-title behavior on selected untagged fixtures.

Content-based `FileRef` detection is tested for formats with an upstream
`isSupported()` implementation. MOD, IT, S3M, and XM are intentionally tested
through extension-based resolution because TagLib 2.3.2 does not implement
content-based detection for those tracker formats.

The writable fixtures are copied to an isolated temporary directory, mutated
through the generic tag API, saved, reopened, and checked for the updated title.
Shorten is explicitly tested as read-only: `save()` must fail and leave the
fixture bytes unchanged. The Ogg FLAC round-trip uses the upstream fixture that
contains the Vorbis-comment packet required by TagLib's writer. A separate MPEG
regression writes independent ID3v1 and ID3v2 titles and verifies that both tags
coexist after reopening; fixture cases also verify ID3v1/ID3v2/APE tag presence
and absence.

The matrix validates basic format-level behavior. It does not replace the
format-specific preservation coverage scheduled for 4.19.7.

## 4.19.3 complex metadata structures

`native_complex_structures` exercises the format-specific structures exposed
by TagLib 2.3.2 using upstream fixtures and isolated writable copies. It covers:

- ID3v1 genre enumeration, renamed genre aliases, the no-genre sentinel, and
  ID3v1.1 fields; ID3v2 duplicate-frame order, private binary frames, attached
  pictures, and the tag-alter preservation flag.
- APE text multivalues, binary and locator payloads, the reserved item type,
  read-only state, and empty text semantics.
- ASF Unicode, byte-vector, Boolean, WORD, DWORD, QWORD, GUID, and picture
  attributes, including duplicate values and maximum-width numeric values.
- Xiph duplicate comment fields and embedded FLAC picture blocks; FLAC known
  picture metadata and unknown metadata-block payloads.
- MP4 empty/Void and typed item variants, cover-art data, atom-tree traversal,
  and independent Nero and QuickTime chapter round-trips.
- WAV RIFF chunk offsets, lengths, odd-byte padding, and BEXT/iXML raw-data
  round-trips; FLAC BEXT/iXML and picture write/reopen coverage.
- DSDIFF DIIN title/artist round-trips and explicit verification that the
  other generic tag fields remain unsupported by the DIIN implementation.
- Matroska text and binary SimpleTags, chapter editions, attachments, track
  snapshots, cue points, SeekHead entries, and EBML element snapshots.

Artwork tests verify declared MIME/dimensions and byte preservation. They do
not decode image formats or claim that arbitrary payloads are valid JPEG/PNG
bitstreams. Xiph comment values themselves are text; embedded binary artwork is
covered through the FLAC picture-block representation. TagLib exposes only the
ID3v2 tag-alter preservation flag setter; other parsed frame flags are not
claimed to be independently writable through its public frame API. DSDIFF
chunk parsing is exercised through TagLib's file parser and DIIN save/reopen;
the separate JNI chunk-snapshot transport remains part of the later JNI phase.

## 4.19.4 hostile-input and resource-boundary matrix

`native_adversarial_regression` exercises malformed inputs across the parser
families enabled by the production build: MPEG/ID3, FLAC, Ogg Vorbis/FLAC/
Opus/Speex, MP4, APE, ASF, RIFF/WAV, AIFF, DSF, DSDIFF, MPC, Shorten,
TrueAudio, WavPack, Matroska, MOD, IT, S3M, and XM.

The deterministic generator creates a compact set of 300 fixtures, including
structural truncations at representative header boundaries. Hostile cases include:

- Invalid and inconsistent 32-bit/64-bit sizes, offsets, atom lengths, RIFF
  chunk lengths, ASF object declarations, DSF/DSDIFF file sizes and metadata offsets, and EBML VINTs.
- ID3 frame flags and text-encoding selectors, compressed frames over the
  expanded-output ceiling, and malformed frame boundaries.
- FLAC metadata blocks with oversized declared picture payloads, malformed
  picture headers, excessive block counts, and valid short streams below the
  minimum size required for an ID3v1 tag.
- Ogg lacing-table and packet overruns, malformed identification packets, and
  page traversal beyond the configured per-level budget.
- MP4 extended-size overflow, excessive sibling atoms, and nested containers
  beyond the configured depth ceiling.
- APE item/key/value truncation, ASF header-object counts, and malformed
  RIFF/AIFF chunk boundaries and counts.
- Malformed DSF, DSDIFF, WavPack, Matroska/EBML, and tracker-format headers.
- Short reads, injected read failures, negative seeks, and seek arithmetic
  overflow in the checked descriptor stream.

The suite checks that byte, read-operation, seek-operation, container-item,
container-depth, per-level, and decompression limits stop traversal at their
configured boundaries. It also records parser exceptions caught by the harness
as controlled parse rejections; an exception is never counted as a valid parse.
The full deterministic corpus runs under ASan and UBSan in the existing native
CI job. The generator keeps the 64 MiB declared-expanded-size fixture and the
large declared FLAC picture fixture out of fuzz seeds while retaining them in
the deterministic regression run.

This is deterministic hostile-input coverage, not a claim that every possible
byte sequence or every allocation failure has been exhaustively tested. Phase
4.19.5 adds bounded, reproducible libFuzzer campaigns on top of this corpus.

## Current coverage limitations

This is an incremental validation suite, not complete release coverage. It does
**not** yet validate:

- All per-format metadata structures beyond the cases enumerated in the
  4.19.3 deterministic complex-structure suite, especially exhaustive unknown
  data preservation during every mutation sequence.
- Exhaustive malformed-input combinations beyond the deterministic parser
  families and boundary fixtures introduced in phase 4.19.4; bounded fuzzing in
  phase 4.19.5 supplements but does not exhaust the input space.
- The Android JNI shared library, Java/Kotlin DTO transport, R8, or Android
  runtime behavior.
- Android `ParcelFileDescriptor`, `ContentResolver`, MediaStore, SAF, or
  `content://` publication and its provider-specific fuzzing. The host harness
  cannot model provider permissions, revocation, partial writes, or read-back
  behavior reliably; publication sequences remain in the later I/O phase.
- Full transaction semantics, save failure recovery, Working Copy behavior,
  or destination publication.
- Runtime `formatCapabilities`, `sessionCapabilities`, and `writerCapabilities` snapshots, including their agreement with Kotlin operation gates; these require JNI session-level coverage in phase 4.19.6.
- Instrumented tests on an Android device or emulator.
- Exhaustive or multi-hour fuzzing. CI campaigns are intentionally bounded and
  supplement, rather than replace, longer maintainer-driven campaigns.

## 4.19.5 bounded fuzzing campaigns

The optional libFuzzer targets are now built and executed by a dedicated CI job
with Clang, AddressSanitizer, and UndefinedBehaviorSanitizer. Parser campaigns
use separate deterministic seed corpora for ID3, FLAC, Ogg Vorbis, Ogg FLAC,
Ogg Opus, Ogg Speex, MP4, APE, ASF, WAV, AIFF, DSDIFF, and Matroska. The stream
fault target selects among those same parser families and injects bounded read
chunking and failures.

`taglib_api_sequence_fuzzer` uses TagLib's generic `FileRef` API on an isolated
temporary copy. For recognized inputs it performs open, property and complex
property reads, a bounded metadata mutation, save, close, and reopen/read. This
exercises format-level mutation without modifying corpus files. It does not
claim to fuzz the Android JNI/session API, which is covered by later phases.

The campaign runner generates the compact corpus deterministically, records
the exact command, libFuzzer seed, corpus SHA-256 manifest, configured run/time,
input-size, timeout, and RSS limits, and stores logs plus crash artifacts as a
CI artifact. Each target receives 1,000 runs by default, with a 60-second
per-target ceiling, a 1 MiB maximum generated input, a five-second per-input
timeout, and a 2 GiB RSS limit. A non-zero fuzzer exit fails CI; a reproducible
crash must be classified and converted into a permanent regression.

Publication sequences are intentionally omitted from the host fuzzer: a local
file does not faithfully model provider permissions, revocation, partial
writes, or read-back semantics of Android `content://` destinations.

## Local and CI regression command

Requires CMake 3.22 or newer, Ninja, Python 3, Clang/Clang++, and host support
for AddressSanitizer and UndefinedBehaviorSanitizer.

Run the same command locally and in GitHub Actions:

```sh
bash ./scripts/run-native-tests.sh
```

The script configures an out-of-tree build under the system temporary directory
(or `$RUNNER_TEMP` on GitHub Actions), enables ASan and UBSan, disables fuzz
target builds for this deterministic regression job, builds the regression
executables, and invokes CTest with `--no-tests=error`. The build directory can
be overridden with `TAGLIB_ANDROID_NATIVE_BUILD_DIR`; parallelism can be
overridden with `TAGLIB_ANDROID_NATIVE_BUILD_JOBS`.

The native format matrix consumes fixtures directly from the pinned TagLib
source checkout, so no duplicate audio files or additional test dependencies
are required. Host sanitizer results do not establish equivalent behavior on
Android ABIs. Android instrumented tests will be introduced separately when the
library module has relevant instrumented test cases.

Run the bounded fuzz campaigns locally with:

```sh
bash ./scripts/run-native-fuzzers.sh
```

The fuzz runner uses the same pinned TagLib configuration, enables ASan/UBSan
and libFuzzer, and builds only the fuzz executables. Its build directory can be
overridden with `TAGLIB_ANDROID_FUZZ_BUILD_DIR`; `TAGLIB_ANDROID_FUZZ_RUNS`,
`TAGLIB_ANDROID_FUZZ_MAX_TOTAL_TIME`, `TAGLIB_ANDROID_FUZZ_MAX_LEN`,
`TAGLIB_ANDROID_FUZZ_TIMEOUT`, `TAGLIB_ANDROID_FUZZ_RSS_LIMIT_MB`,
`TAGLIB_ANDROID_FUZZ_SEED`, and `TAGLIB_ANDROID_FUZZ_BUILD_JOBS` control the
bounded campaign. Campaign logs and crash artifacts are written under the
build directory's `campaign-report` folder.
