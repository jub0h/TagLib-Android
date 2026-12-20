# Native adversarial test suite

This host-only suite exercises the same pinned TagLib 2.3.2 source and the same
fail-closed source patches used by the Android CMake build. It compiles the
production `CheckedFdIOStream` and the session-scoped compression/container
budget helpers; it does not change the Android ABI or production build graph.

## Deterministic regression corpus

`generate_corpus.py` creates a reproducible set of malformed and boundary
fixtures for MPEG/ID3v2, FLAC, Ogg Vorbis, MP4/M4A, and APE. Stress-sized
20,000-element fixtures exercise cumulative parser budgets. The generated
files live in the build directory and are not copied into application assets.
A separate `fuzz-seeds/` tree omits those large deterministic stress fixtures
so mutation campaigns remain bounded and can start with a 1 MiB input cap. Add a
new fixture when a regression is found, and keep every reproducer permanently
in the generator (or as a checked-in binary fixture when generation cannot
express it clearly).

The regression executable sends every fixture through the production
`CheckedFdIOStream` and its corresponding TagLib parser, with the session-owned
container and compression budget scopes installed. It also checks below-limit,
exact-limit, and over-limit stream reads, cumulative read/seek operation
exhaustion, container-item exhaustion, compression-ratio rejection, source
truncation during a read, and read-only preservation of the original bytes.
The runner reports measured stream counters. A parser rejecting malformed input
is expected; a crash, sanitizer finding, unclassified stream error, or
unexpected/misclassified resource-limit result fails CI.

## Fuzzing

Five libFuzzer targets exercise the production checked-descriptor stream to
parser path, and a sixth target exercises an in-memory fault-injecting stream
with short reads and injected read failures:

- `taglib_id3_fuzzer`
- `taglib_flac_fuzzer`
- `taglib_ogg_fuzzer`
- `taglib_mp4_fuzzer`
- `taglib_ape_fuzzer`
- `taglib_stream_fault_fuzzer`

The CI runner seeds each target from the corresponding compact `fuzz-seeds/`
folder, caps each run at 15 seconds, caps an individual input at 1 MiB, applies
a five-second per-input timeout, and limits RSS to 1 GiB. ASan and UBSan are
enabled for the host build. The fault-injection target receives seeds from all
five compact format seed folders and varies short-read sizes and early read failures. Crash
reproductions emitted by libFuzzer are uploaded as workflow artifacts; promote
every confirmed issue to a permanent regression fixture before fixing it.

## Local host invocation

Requires CMake, Ninja, Python 3, and a Clang toolchain with libFuzzer:

```sh
cmake -S tests/native -B build/native-tests -G Ninja \
  -DCMAKE_C_COMPILER=clang \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DTAGLIB_ANDROID_ENABLE_SANITIZERS=ON \
  -DTAGLIB_ANDROID_BUILD_FUZZERS=ON \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build/native-tests --parallel 2
ctest --test-dir build/native-tests --output-on-failure
```

The Android NDK build and instrumented device checks remain separate. Host
sanitizers do not establish equivalent behavior on either Android ABI.
