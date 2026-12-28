# Phase 4.17.1 — Complete common AudioProperties

## 1. Scope

This phase completes the common `TagLib::AudioProperties` surface without
flattening format-specific technical structures into one model. `TagSession`
continues to expose a detached `AudioProperties` snapshot, while the existing
MPEG, FLAC, Ogg, APE, ASF, MP4, RIFF, DSF/DSDIFF, Matroska, WavPack, Shorten,
TrueAudio, MPC, and tracker-specific snapshots remain separate typed APIs.

## 2. Common getters

TagLib 2.3.2 declares `length()`, `lengthInSeconds()`,
`lengthInMilliseconds()`, `bitrate()`, `sampleRate()`, and `channels()`.
The deprecated `length()` alias is intentionally not exposed. The Kotlin
snapshot exposes:

- `durationMillis` and `lengthInMilliseconds` for the millisecond getter;
- `durationSeconds` and `lengthInSeconds` for whole seconds rounded down;
- `bitrateKbps`, `sampleRateHz`, and `channels` for the remaining common values.

The seconds getter is equivalent to integer division of milliseconds for all
active TagLib 2.3.2 implementations, including the implementations that
explicitly override `lengthInSeconds()`.

## 3. Unknown values and zero

TagLib's base implementation returns zero for getters that a format may not
implement. The binding therefore distinguishes format-level getter support
from the value returned by an implemented getter. MOD has no common duration;
IT, S3M, and XM have only common channel count. The native DTO uses `-1` as the
unavailable sentinel for those unsupported measurements. Kotlin converts only
negative values to `null` and preserves a reported zero.

A preserved zero is still the parser's reported result; it does not establish
that the source contains an exact zero-length stream. Some concrete TagLib
getters also use zero when a measurement was not populated, so the upstream
API cannot always distinguish an unknown measurement from a genuine numeric
zero. The binding preserves zero rather than silently discarding information;
`null` is guaranteed for format-level unsupported getters and absent property
objects, not for every parser-internal unknown state. Likewise, a non-zero
value is not promised to be exact: TagLib may estimate duration or bitrate.
The binding does not invent precision or infer validity beyond the upstream
getter and the concrete parser implementation.

## 4. ReadStyle

`AudioPropertiesReadStyle` exposes TagLib's `Fast`, `Average`, and `Accurate`
values through `OpenOptions.audioPropertiesReadStyle`. The native bridge validates
the ordinal and passes the selected value to stream parser constructors that
accept `AudioProperties::ReadStyle`. The setting is captured when the session
opens and cannot be changed afterwards.

TagLib 2.3.2 documents the style parameter as ignored by several stream-based
parsers, including APE, ASF, FLAC, Ogg codec parsers, MP4, MPC, TrueAudio, DSF,
DSDIFF, Shorten, RIFF, and tracker modules. MPEG is the only admitted stream
parser whose implementation uses the selected style to control its scan and
property estimates. The WavPack stream constructor accepts the argument but
currently drops it before parsing, despite the broader wording in its header
documentation. The requested style is therefore a parser hint, not an accuracy
contract.

Matroska intentionally retains `OpenOptions.matroskaReadStyle`. Its values
control both TagLib's Matroska property scan and the bounded Segment scan used
by the session's write-safety checks. Passing the generic style instead would
silently weaken the existing Matroska completeness contract.

The selected generic style is also retained in `NativeSession` and reused when
a saved Working Copy is reopened for validation, so validation uses the same
parser configuration as the original session.

## 5. Format-specific details

The roadmap's format-specific measurements (bits per sample, sample/frame
counts, codec identifiers, MPEG version/layer and channel mode, Matroska track
details, tracker-module fields, and equivalent values) remain in the dedicated
typed snapshots and `TagSession` accessors already present for MPEG, FLAC, Ogg,
APE, ASF, DSF, DSDIFF, Matroska, tracker modules, MP4, MPC, WAV/AIFF, Shorten,
TrueAudio, and WavPack. This phase does not create synthetic common fields or a
union model for formats where TagLib does not provide them. The separate 4.17.2
phase audits completeness and nullability of each format-specific model.

## 6. Verification contract

The native style ordinal is checked before parser construction. The selected
style flows through JNI, parser creation, session state, and save-validation
reopening. Common measurement availability is format-gated before the native
DTO is created. No TagLib source, dependency version, toolchain version, or
CMake build gate is changed by this phase.
