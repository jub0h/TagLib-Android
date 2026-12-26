# Phase 4.14.3 — TrueAudio (TTA)

## Scope

Expose the TrueAudio technical properties available in TagLib 2.3.2 and complete the format-specific capability/documentation surface while reusing the existing generic ID3v1 and ID3v2 operations.

## Public Kotlin API

`TtaAudioProperties` is a detached immutable snapshot exposed as `TagSession.ttaAudioProperties` for TrueAudio sessions. It contains:

- `ttaVersion`: the positive TTA version digit reported by `TrueAudio::Properties::ttaVersion()`, or null when TagLib reports no positive value.
- `bitsPerSample`: a positive bit-depth value from a completely parsed TTA version-1 header, otherwise null.
- `sampleFrames`: the unsigned sample-frame count widened to `Long` from a completely parsed TTA version-1 header, otherwise null. A zero count is preserved when the header is complete.

The parser's common duration, bitrate, sample rate, and channel count remain available through `TagSession.audioProperties` and are not duplicated in this format-specific model.

## Native transport and capabilities

The JNI path returns a detached primitive DTO. The native operation validates the session format and properties pointer, reads only the public TagLib accessors, widens the unsigned sample-frame count safely, and verifies the checked stream before returning. Since TagLib leaves version-1 fields at zero when the fixed-size header is truncated, the binding requires positive parsed channel and sample-rate values before publishing those measurements; this preserves a legitimate zero sample-frame count without reporting an unparsed short header as valid data.

`TTA_AUDIO_PROPERTIES_READ` is advertised at both format and session capability levels, including read-only sessions. This capability reports API availability, not the validity or presence of every individual measurement.

## ID3v1 and ID3v2 operations

TagLib 2.3.2 already provides the required TrueAudio operations through `TrueAudio::File`:

- `ID3v1Tag(create)` and `ID3v2Tag(create)` for family access and creation.
- `hasID3v1Tag()` and `hasID3v2Tag()` for physical source-presence detection.
- `strip(TagTypes)` for selective ID3v1 or ID3v2 removal.
- `save()` for default-format serialization.

The binding's generic family registry, presence snapshot, creation, common/family-scoped property mutation, ID3v1 raw genre access, ID3v2 frame enumeration/mutation, and selective strip paths already dispatch through these APIs. This phase does not create parallel TTA-specific tag wrappers or serializers.

TagLib's `TrueAudio::File::save()` updates ID3v2 and ID3v1 independently and adjusts the ID3v1 offset when an ID3v2 block changes size. Removing one family does not request removal of the other.

## Versioned-save restriction

TagLib 2.3.2 exposes only `TrueAudio::File::save()` for TrueAudio; there is no `save(ID3v2::Version)` overload. Therefore `TagSession.save(Id3v2WriteVersion)` is rejected for TTA by the existing native save dispatcher. Default save remains available and uses TagLib's own tag-rendering behavior. The binding does not claim caller-selectable ID3v2.3/2.4 serialization for TTA.

## Upstream parsing boundary

`TrueAudio::Properties::read()` reads the version digit, but only parses bit depth and sample frames for a complete version-1 header. A short header can retain its version digit while all technical fields remain at their default zero values; the wrapper therefore treats positive channel count and sample rate as evidence that the version-1 technical fields were parsed. Other version values can be reported as `ttaVersion`, while the remaining TTA-specific measurements stay null. This wrapper does not implement the unfinished TTA2 header format or infer properties TagLib does not expose.

## Out of scope

- TTA stream-header parsing, rewriting, or repair.
- TTA2-specific technical properties not parsed by TagLib 2.3.2.
- Custom ID3v1/ID3v2 serialization.
- Caller-selectable ID3v2 versioned save for TTA.
- Typed ID3v2 frame-subclass semantic editing.
- Changes to TagLib source, dependencies, or toolchain.
