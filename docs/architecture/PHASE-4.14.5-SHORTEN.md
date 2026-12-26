# Phase 4.14.5 — Shorten

## Scope

Expose the technical properties and read operations that TagLib 2.3.2 actually provides for Shorten. Represent its non-null `Shorten::Tag` as an empty, read-only stub snapshot without treating it as persisted metadata. Preserve the existing no-write boundary.

## Upstream API findings

`Shorten::File` provides `audioProperties()`, `tag()`, `properties()`, `setProperties()`, and `save()`. The parser creates a `Shorten::Tag` object only after it has parsed the initial Shorten header and embedded WAVE or AIFF header successfully. `Shorten::Tag` is explicitly documented as a stub: standard fields are empty or zero, setters do nothing, `properties()` returns an empty map, and `setProperties()` returns the supplied values as unhandled. `Shorten::File::save()` always returns false and logs that saving is unsupported.

`Shorten::Properties` exposes `shortenVersion()`, `fileType()`, `bitsPerSample()`, and unsigned `sampleFrames()`, in addition to the common `AudioProperties` values already transported by `TagSession.audioProperties`.

## Public Kotlin contract

`TagSession.shortenAudioProperties` returns a detached `ShortenAudioProperties` snapshot for Shorten sessions and null for other formats or when the native properties object is unavailable.

The model exposes:

- `shortenVersion`: TagLib's parsed Shorten bitstream version, restricted to 1–3.
- `fileType`: the raw integer returned by TagLib. Known values are documented by TagLib as 0–10; unknown values are retained rather than rejected.
- `bitsPerSample`: the bit depth reported from the embedded WAVE `fmt ` or AIFF `COMM` header. Zero is retained when reported.
- `sampleFrames`: the unsigned sample-frame count widened to Kotlin `Long`; it is null only when the value cannot be represented by the signed JNI `jlong` transport. Zero is retained.

Common duration, bitrate, sample rate, and channel count remain available through `TagSession.audioProperties`.

## Tag-family and write semantics

`availableTagTypes()` includes `SHORTEN_TAG` because the parsed `Shorten::File::tag()` accessor returns a non-null stub object. The shared `tagSnapshots()` API can therefore return an empty snapshot with `presentInSource = false`.

This does not represent a persisted metadata family. `presentTagTypes`, `hasTag(SHORTEN_TAG)`, and `strippableTagTypes` remain empty/false because TagLib has no Shorten tag storage. The generic common `PropertyMap` is empty.

`SHORTEN_AUDIO_PROPERTIES_READ` is advertised in both format and session capability sets, including read-only sessions. `COMMON_TAG_WRITE` is not advertised at either layer. The native writable-session check explicitly excludes Shorten so the non-null stub pointer cannot be mistaken for a writable tag.

Common and family-scoped mutation, unsupported-property removal, tag creation, strip, and save remain rejected. No Shorten mutator or serializer is exposed, and no existing mutation guard is relaxed.

## Native/JNI implementation

The native operation reads `Shorten::Properties` from a `Shorten::File` belonging to an open Shorten session. It rejects unavailable properties and versions outside TagLib's supported 1–3 range. The unsigned sample-frame count is compared against `jlong` maximum before conversion; an unrepresentable value retains the `-1` DTO sentinel and maps to Kotlin null.

The JNI layer constructs a detached Java DTO using the descriptor `(IIIJ)V`. Kotlin validates the sample-frame sentinel and constructs the immutable public model. The DTO is retained by consumer R8 rules. Both native translation units are registered exactly once in CMake.

## Explicit limitations

- Shorten metadata writing is unsupported upstream; `Shorten::File::save()` returns false.
- `Shorten::Tag` is an empty stub, not a physical tag family.
- No custom Shorten parser, writer, strip implementation, metadata block, or persistence guarantee is added.
- TagLib source files, dependency pins, and toolchain versions are unchanged.

## Verification boundary

The phase patch is statically checked for native/JNI/Java/Kotlin consistency, JNI constructor descriptor consistency, CMake registration, and clean application against the exact repository baseline. Android/NDK compilation is performed by the project's GitHub Actions workflow and is not claimed by this document.
