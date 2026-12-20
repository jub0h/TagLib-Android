# Phase 4.4.6 — Adversarial Regression and Fuzzing

## Scope

This phase adds host-native regression coverage for the five parser families
whose resource budgets were introduced in phases 4.4.1–4.4.5: MPEG/ID3v2,
FLAC, Ogg Vorbis, MP4/M4A, and APE. It does not change the public Kotlin API,
JNI contract, Android toolchain, supported ABIs, production parser admission,
or the pinned TagLib version.

## Deterministic corpus

`tests/native/generate_corpus.py` produces reproducible malformed and boundary
fixtures in the native build directory, including 20,000-element stress cases
for cumulative parser budgets. It also creates a separate compact `fuzz-seeds/`
tree that excludes stress-sized inputs. The fixtures cover truncated
headers, contradictory lengths, oversized declarations, invalid atom sizes,
container nesting, malformed lacing, and missing/truncated metadata payloads.
The regression runner sends every fixture through the production
`CheckedFdIOStream` and the corresponding TagLib 2.3.2 parser.

The stream regression checks successful reads below and at a byte ceiling,
rejection immediately above it, the per-read allocation ceiling, cumulative
read-operation exhaustion, and seek-operation exhaustion. It also truncates a
source after stream construction to verify short-read/EOF behavior, and checks
that a rejected write leaves the original bytes unchanged. Parser execution
installs the same session-owned container and compression budget scopes used
by JNI. The corpus includes an MP4 atom-count exhaustion case and compressed
ID3v2 frames on both sides of the configured expansion-ratio policy. The tests
assert stable resource names and measured counters. A parser rejecting
malformed input is expected; a crash, sanitizer finding, unclassified stream
error, or unexpected/misclassified resource-limit result is not.

The generated corpus is intentionally small. It is not a substitute for a
representative collection of real audio files. Valid production files should
be added as fuzzing seeds only when their provenance and redistribution rights
are clear. Any confirmed crash, timeout, resource-exhaustion regression, or
incorrect rejection must be retained as a deterministic regression fixture.

## Fuzzing and sanitizers

The host test build compiles the same TagLib `v2.3.2` source and applies the
same fail-closed compression, container, and Ogg scan patches as the Android
build. Five Clang libFuzzer targets cover the complete
`CheckedFdIOStream → parser` path. A sixth target covers the same parser
families through the fault-injecting in-memory `IOStream`. The workflow enables AddressSanitizer and
UndefinedBehaviorSanitizer, limits each campaign to 15 seconds, limits an
individual input to 1 MiB, uses a five-second per-input timeout, and caps RSS
at 1 GiB. Fuzzer-generated crash artifacts are uploaded by CI and must be
promoted into the deterministic corpus after triage.

## Verification boundaries

Host ASan/UBSan and libFuzzer results do not prove the absence of defects and
do not replace Android NDK builds or instrumented testing on `arm64-v8a` and
`armeabi-v7a`. This phase does not add ThreadSanitizer, source-identity/fstat mutation tests,
Android `ParcelFileDescriptor` integration tests, or a real-media benchmark
suite. Those remain separate validation work rather than being represented as
completed by the host corpus.
