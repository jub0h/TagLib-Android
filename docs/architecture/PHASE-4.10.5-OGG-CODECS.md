# Phase 4.10.5 — Ogg codec properties and write constraints

## Scope

This phase exposes the codec-specific technical properties that TagLib 2.3.2
makes publicly available for Ogg Vorbis, Ogg Opus, Ogg Speex and Ogg FLAC.
The API reuses the already-open native parser. It does not reconstruct Ogg
packets or parse codec headers independently.

## Public Kotlin API

`TagSession` exposes four nullable properties:

- `vorbisAudioProperties: VorbisAudioProperties?`
- `opusAudioProperties: OpusAudioProperties?`
- `speexAudioProperties: SpeexAudioProperties?`
- `oggFlacAudioProperties: FlacAudioProperties?`

A property is `null` when the opened file is not handled by its corresponding
parser or TagLib did not create that parser's audio-properties object. Common
values such as duration, average bitrate, sample rate and channel count remain
available through `TagSession.audioProperties` and are not duplicated here.

### Vorbis

`VorbisAudioProperties` contains the direct values of
`TagLib::Vorbis::Properties`:

- `vorbisVersion`
- `bitrateMaximum`
- `bitrateNominal`
- `bitrateMinimum`

The bitrate bounds are the identification-header values returned by TagLib;
the adapter does not normalize or recompute them.

### Opus

`OpusAudioProperties` contains:

- `opusVersion`
- `inputSampleRate`
- `outputGain`
- `outputGainDb`, derived as `outputGain / 256.0`

`outputGain` retains the signed Q7.8 integer from OpusHead. TagLib reports the
Opus decoder output sample rate through common `AudioProperties.sampleRateHz`
(always 48,000 Hz); `inputSampleRate` is the original input rate recorded in
the Opus identification header and is a separate value.

### Speex

`SpeexAudioProperties` contains the direct values of
`TagLib::Ogg::Speex::Properties`:

- `speexVersion`
- `bitrateNominal`

The nominal bitrate is preserved exactly as returned by TagLib.

### Ogg FLAC

Ogg FLAC uses `TagLib::FLAC::Properties`, the same property type used by native
FLAC. The public API therefore reuses `FlacAudioProperties` rather than
introducing a duplicate data model. The available fields are `bitsPerSample`,
`sampleFrames` and the detached 16-byte STREAMINFO MD5 signature (or an empty
array if TagLib provides no signature).

## Header and packet limitations

The implementation exposes only getters present in TagLib 2.3.2 public
properties classes. It does not expose complete identification or setup
packets, nor fields for which TagLib has no public getter. Examples include
Opus pre-skip and channel-mapping details, Speex mode/VBR/frame-size values,
and Vorbis setup packet bytes.

The native getters read the already-created `audioProperties()` objects and
copy their scalar values into JNI DTOs. They do not call `Ogg::File::packet()`
or perform additional packet reconstruction. TagLib's codec parser may itself
inspect packets while constructing the parser and its properties; that is
existing TagLib behavior and is not broadened by these accessors.

## XiphComment presence and Ogg FLAC

Ogg FLAC's `tag()` accessor always returns a valid `XiphComment` object, even
when no Vorbis-comment metadata block exists in the file. The presence check
must therefore use `Ogg::FLAC::File::hasXiphComment()` rather than pointer
presence or `tag()->isEmpty()`.

The native source-presence snapshot now uses `hasXiphComment()` for Ogg FLAC.
`hasTag(AudioTagType.XIPH_COMMENT)` consequently reflects the actual parsed
block. The read-only `xiphCommentInfo` path also returns `null` when the Ogg
FLAC file has no comment block, instead of exposing the parser's empty wrapper.

## Codec-specific saving

Vorbis, Opus and Speex delegate comment-packet updates to their respective
TagLib `File::save()` implementations. The existing shared XiphComment
mutation API remains in use; no codec-specific duplicate tag API is added.

Ogg FLAC has two TagLib 2.3.2 writer constraints:

1. `Ogg::FLAC::File::save()` rejects the file when no Vorbis-comment packet
   existed in the source. The native save preflight checks `hasXiphComment()`
   and rejects this case before calling TagLib.
2. If the rendered comment payload exceeds the 24-bit FLAC metadata-block
   length, TagLib attempts to remove all pictures before retrying. The native
   save preflight rejects an oversized rendered XiphComment before that code
   can discard artwork.

Before any Ogg codec save, the preflight validates the normalized tag
snapshot, the XiphComment snapshot (including vendor ID, field count and text
budgets), and the artwork snapshot (picture count, per-picture size, aggregate
artwork size and artwork metadata budgets). The current capability set does
not advertise separate artwork-mutation capabilities for Ogg FLAC, and this
phase does not change that capability policy. The Ogg FLAC 24-bit rendered
comment check remains the final guard against TagLib's writer limitation for
oversized comments.

## Resource and session safety

Each codec-property call:

- acquires the existing native session handle and mutex through JNI;
- validates the open session and existing container/compression budget state;
- reads only the parser-owned property object;
- verifies the checked stream and source identity before returning;
- transfers only fixed-size scalar values, except Ogg FLAC's bounded STREAMINFO
  signature, which is checked against `maxMetadataBytes` and the JNI array limit.

No Gradle, CMake, dependency or toolchain changes are required.
