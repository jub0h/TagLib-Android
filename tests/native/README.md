# Native host test suite

This host-only suite exercises the production `CheckedFdIOStream`, the
session-scoped compression/container budget helpers, and selected TagLib
parser paths. It is built separately from the Android JNI shared library.

## Shared production configuration

Both `lib/src/main/cpp/CMakeLists.txt` and this test project include
`lib/src/main/cpp/taglib_android_upstream.cmake`. That file is the single source
of truth for:

- The exact TagLib source revision used by the Android production build.
- The enabled TagLib format options.
- All seven fail-closed source patches used by production.
- The session-scoped compression/container budget sources and include paths.
- The TagLib header include-directory list.

The source is pinned to commit
`deadc2990767dfbda0701e0ab35fdeea653db08f`. It is pinned by commit hash rather
than the moving `v2.3.2` tag, so a tag update cannot silently change the test
backend. Both build graphs apply the same patches in the same order:

1. ID3v2 decompression budget.
2. Container traversal budget.
3. Ogg page traversal budget.
4. Bounded Matroska attachment inspection.
5. Matroska track/cue/SeekHead/EBML inspection snapshots.
6. Matroska EBML safety and separately budgeted binary reads.
7. `PropertyMap::removeEmpty()` preservation of unsupported metadata entries.

Each patch validates its expected upstream source and stops configuration
rather than silently applying against an unexpected source layout.

## 4.19.1 coverage baseline

The deterministic regression suite currently covers:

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
in the build directory. It also creates compact per-format fuzz seeds while
excluding the large stress fixtures.

## Current coverage limitations

This is an initial native regression baseline, not complete format coverage.
At this phase it does **not** validate:

- Formats beyond MPEG/ID3v2, FLAC, Ogg Vorbis, MP4/M4A, and APE.
- The Android JNI shared library, Java/Kotlin DTO transport, R8, or Android
  runtime behavior.
- Android `ParcelFileDescriptor`, `ContentResolver`, MediaStore, SAF, or
  `content://` publication.
- Tag mutation, writer serialization, save/reopen transactions, or destination
  publication.
- Instrumented tests on an Android device or emulator.
- Long-running fuzzing campaigns or sanitizer-backed fuzz targets in CI.

The optional libFuzzer targets remain available in CMake, but their campaign
configuration and CI integration belong to the later fuzzing phase. Their
presence must not be interpreted as evidence that CI already executes fuzzing.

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
executable, and invokes CTest with `--no-tests=error`. The build directory can
be overridden with `TAGLIB_ANDROID_NATIVE_BUILD_DIR`; parallelism can be
overridden with `TAGLIB_ANDROID_NATIVE_BUILD_JOBS`.

Host sanitizer results do not establish equivalent behavior on Android ABIs.
Android instrumented tests will be introduced separately when the library
module has relevant instrumented test cases.
