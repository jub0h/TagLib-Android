# Phase 4.8.2 — Generic Artwork Writing

## 1. Scope

This phase adds common artwork creation, replacement, and removal through
TagLib 2.3.2's normalized `PICTURE` complex-property interface. It reuses the
existing JNI complex-property transport; no duplicate DTO or JNI method family
is introduced.

## 2. Public operations

`TagSession` exposes `addArtwork`, `replaceArtwork`, `removeArtwork`, and
`removeAllArtwork`. Each returns `Boolean`: `true` means TagLib accepted the
complete replacement collection; `false` means the active format/session does
not advertise the operation or the TagLib handler rejected it. Indices refer to the current ordered artwork snapshot and are not
stable identifiers.

The same operations are available in `TagWriteTransaction`, where they execute
in declaration order and participate in the existing single-save transaction.
Direct operations modify only the private Working Copy; callers must invoke
`save()` before `publish()`. Publication remains separate.

## 3. Preservation strategy

TagLib's `setComplexProperties("PICTURE", ...)` replaces the complete picture
collection. Each public operation therefore reads the current bounded artwork
snapshot and its bytes, copies the complete normalized records, applies the
requested change, and submits the complete resulting collection. Existing
records are retained in order, including fields outside the common input model
when TagLib exposes them through the normalized property map.
The read-modify-write sequence is serialized by the TagSession lock.

The normalized record uses `data`, `mimeType`, `description`, `pictureType`,
`width`, `height`, `colorDepth`, and `numColors`. Missing optional dimensions
are represented as zero for TagLib's integer-valued complex-property contract.
Known `PictureType` values are mapped to TagLib's exact display strings;
unknown categories use `nativeType` when supplied and otherwise fall back to
`Other` for the new record.

## 4. Verified format capability boundary

The binding advertises artwork mutation only for FLAC, Ogg Opus, Ogg Vorbis,
Ogg Speex, MP4, and ASF. Ogg FLAC remains excluded because its specialized save
path has a separately documented preservation constraint. APE is excluded
because TagLib 2.3.2's APE `PICTURE` setter reduces the incoming collection to
at most one front-cover and one back-cover item, so it cannot honor arbitrary
collection preservation. MPEG is excluded because `TagUnion` reads the first
non-empty picture collection but its setter dispatches to every underlying tag
family; a file containing both ID3v2 and APE metadata cannot be safely handled
as one lossless common collection. WAV, AIFF, DSF, MPC, Shorten, TrueAudio, and
WavPack are not advertised by this phase because their active format/tag paths
have not been verified for the required generic picture mutation contract.

Format handlers may retain only the fields their container represents. MP4,
for example, stores cover-art bytes and supported MIME-derived image formats,
not the complete common description/type/dimension metadata. The API does not
claim that unsupported fields survive a format round trip.

## 5. Resource validation

`ArtworkInput` validates the MIME syntax for newly supplied images. The Kotlin
adapter validates picture count, per-image bytes, aggregate bytes, and the
existing complex-property structure/text budgets before JNI transport. Existing
records with absent or non-standard MIME metadata remain preservable.
The native session repeats the count and byte checks immediately before calling
TagLib, so callers cannot bypass the artwork limits through the generic
`setComplexProperties("PICTURE", ...)` entry point.
At the end of this phase, empty byte arrays were still accepted by the 4.8.1
input model. Phase 4.8.4 supersedes that behavior and rejects empty artwork
payloads for all write operations; image decoding and content sniffing remain
out of scope.

## 6. Explicitly deferred

This phase does not add format-specific picture/frame wrappers, image decoding,
content conversion, stable artwork IDs, duplicate detection, or a rollback
mechanism. A false TagLib return is reported without pretending that a native
rollback occurred. Later format-specific phases may expose additional fields
and formats after their preservation behavior is verified.
