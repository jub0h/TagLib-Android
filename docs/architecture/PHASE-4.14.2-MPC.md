# Phase 4.14.2 — Musepack (MPC)

## Scope

This phase exposes the format-specific technical-property surface of TagLib 2.3.2 `MPC::Properties` and verifies the use of the existing generic APEv2/ID3v1 tag APIs for Musepack. The parser, tag mutation, presence detection, selective strip, and default save routes already existed; this phase does not duplicate them.

## TagLib API evidence

`MPC::File` exposes `ID3v1Tag(bool create)`, `APETag(bool create)`, `hasID3v1Tag()`, `hasAPETag()`, `strip(int tags)`, `tag()`, `setProperties()`, and `save()`. `MPC::Properties` exposes `mpcVersion()`, `totalFrames()`, `sampleFrames()`, `trackGain()`, `trackPeak()`, `albumGain()`, and `albumPeak()`. Common duration, bitrate, sample rate and channel count remain on the base `AudioProperties` API.

The existing binding supports both MPC tag families in `availableTagTypes()`, `strippableTagTypes()`, `tagForType()`, and `detectPresentTagTypes()`. Source presence is captured when the session opens. `createTag()`, `tagSnapshots()`, `hasTag()`, `stripTag()`, common metadata writes, APE item operations and `save()` all reuse those existing routes.

## Public properties

`MpcAudioProperties` is a detached immutable Kotlin snapshot containing:

- `mpcVersion`: null when TagLib returns no positive version; otherwise the parsed SV4–SV8 version.
- `totalFrames`: TagLib's unsigned frame count widened to `Long`. The SV8 properties reader does not assign this legacy field, so its default zero is preserved.
- `sampleFrames`: TagLib's unsigned sample-frame count widened to `Long`, or null if it exceeds the signed `Long` range.
- `trackGainQ8_8`, `trackPeakQ8_8`, `albumGainQ8_8`, and `albumPeakQ8_8`: signed Q8.8 values in 1/256 dB units, exactly as returned by TagLib. Zero values are retained; TagLib does not expose a separate presence bit for each measurement.

The C++ bridge validates that `sampleFrames()` can be represented as a signed JNI `jlong` before transport. It does not invent codec, bit-depth, or ReplayGain values unavailable from `MPC::Properties`.

## Parallel tag behavior

Musepack supports both APEv2 and ID3v1. The two families are exposed independently and can coexist:

- `formatInfo.presentTagTypes`, `hasTag()`, and `tagSnapshots()` report source presence.
- `createTag(AudioTagType.APE_V2)` and `createTag(AudioTagType.ID3V1)` use `MPC::File::APETag(true)` and `ID3v1Tag(true)`.
- APE item reads and mutations reuse the existing typed APE item API.
- `stripTag()` maps only the selected family to `MPC::File::strip()` flags.
- Common property writes and persistence delegate to `MPC::File::setProperties()` and `MPC::File::save()`.

TagLib's `setProperties()` updates an existing ID3v1 tag and creates/updates APEv2. Its `save()` writes the ID3v1 trailer and inserts or updates APE metadata before it, adjusting the ID3v1 location when APE size changes. The binding therefore does not add a second serializer or independently rewrite the parallel tags. As with other TagLib writers, byte-for-byte file identity is not promised after metadata mutation.

TagLib documents ID3v2 as invalid in MPC and skips an ID3v2 header during parser setup. The public binding does not advertise ID3v2 for MPC.

## Capability reporting

`MPC_AUDIO_PROPERTIES_READ` is advertised in both format and session capabilities. It is available in read-only sessions because it is a detached read operation. Existing APE item read capabilities remain available for MPC; APE item mutation capabilities remain limited to writable sessions. Generic tag creation and strip continue to be reported through the available/present tag-family APIs rather than an invented MPC-only capability family.

## Files

The phase adds `MpcAudioProperties`, its JNI DTO, native properties operation, JNI constructor transport, and `MPC_AUDIO_PROPERTIES_READ` capability wiring. It updates the file registry, API inventory, and format capability matrix. It intentionally does not rewrite the existing generic MPC tag access, presence, strip, or save code.

No TagLib source, dependency pin, Gradle/AGP/Kotlin/JVM version, SDK, NDK, CMake toolchain setting, or module structure is changed.
