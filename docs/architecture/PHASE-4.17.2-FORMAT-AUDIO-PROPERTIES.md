# Phase 4.17.2 — Format-specific audio properties

## 1. Scope

This phase audits the detached technical-property models for the format
families listed in the roadmap and completes the missing WAVE model. Common
duration, bitrate, sample rate, and channel count remain available through
`TagSession.audioProperties`; a format-specific snapshot contains only the
additional fields represented by the corresponding TagLib properties class
where the existing API already follows that separation.

## 2. Format model coverage

| Format | Kotlin model | Session accessor | Upstream representation |
|---|---|---|---|
| MPEG | `MpegAudioProperties` | `mpegProperties` | MPEG frame/header details and optional Xing/VBRI data |
| FLAC | `FlacAudioProperties` | `flacAudioProperties` | STREAMINFO bit depth, sample-frame count, and MD5 signature |
| Ogg FLAC | `FlacAudioProperties` | `oggFlacAudioProperties` | Shared FLAC STREAMINFO model; no artificial second type |
| Ogg Vorbis | `VorbisAudioProperties` | `vorbisAudioProperties` | Identification version and raw bitrate bounds |
| Opus | `OpusAudioProperties` | `opusAudioProperties` | OpusHead version, input sample rate, and output gain |
| Speex | `SpeexAudioProperties` | `speexAudioProperties` | Identification version and nominal bitrate |
| APE | `ApeAudioProperties` | `apeAudioProperties` | APE version, sample format/count, and parser-reported measurements |
| ASF | `AsfAudioProperties` | `asfAudioProperties` | Bit depth, codec classification/text, and encryption state |
| DSF | `DsfAudioProperties` | `dsfAudioProperties` | Format version/ID, channel type, bit depth, sample count, and block size |
| DSDIFF | `DsdiffAudioProperties` | `dsdiffAudioProperties` | Bit depth and per-channel sample count |
| Matroska | `MatroskaAudioProperties` | `matroskaAudioProperties` | Document type/version, recognized audio codec, Segment title, and bit depth |
| MOD | `ModAudioProperties` | `modAudioProperties` | Instrument count and pattern length |
| IT | `ItAudioProperties` | `itAudioProperties` | IT header flags, counts, version, and playback fields |
| S3M | `S3mAudioProperties` | `s3mAudioProperties` | S3M header flags, counts, version, and playback fields |
| XM | `XmAudioProperties` | `xmAudioProperties` | XM header version, counts, flags, and playback fields |
| MP4 | `Mp4AudioProperties` | `mp4AudioProperties` | Sample description, codec FourCC, encryption and exposed measurements |
| MPC | `MpcAudioProperties` | `mpcAudioProperties` | Stream version/frame counts and Q8.8 ReplayGain fields |
| WAV | `WavAudioProperties` | `wavAudioProperties` | Format ID, bit depth, and sample-frame count |
| AIFF | `AiffAudioProperties` | `aiffAudioProperties` | Bit depth, sample-frame count, AIFF-C identifier/name |
| Shorten | `ShortenAudioProperties` | `shortenAudioProperties` | Bitstream version, file type, bit depth, sample-frame count |
| TrueAudio | `TtaAudioProperties` | `ttaAudioProperties` | TTA version and version-1 bit-depth/sample-frame fields |
| WavPack | `WavPackAudioProperties` | `wavPackAudioProperties` | Stream version, bit depth, lossless/DSD flags, sample-frame count |

Each accessor returns a detached snapshot for its matching parser and `null`
when the parser family does not match or TagLib did not create the relevant
properties object. Ogg FLAC intentionally reuses the FLAC model because both
expose the same STREAMINFO measurements. TrueAudio uses the established TTA
name in the Kotlin API.

## 3. WAVE properties

`WavAudioProperties` exposes the three WAVE-specific getters from
`RIFF::WAV::Properties`:

- `formatId` preserves the raw signed integer returned by `format()`. Zero is
  TagLib's unknown identifier; common codes include 1 (PCM), 2 (ADPCM), and
  3 (IEEE 754 floating point). It is not converted to a closed enum because
  registered WAVE format identifiers are extensible.
- `bitsPerSample` is `null` when TagLib reports a non-positive value. Positive
  values are preserved.
- `sampleFrames` widens TagLib's unsigned 32-bit `sampleFrames()` result to a
  non-negative Kotlin `Long`. Zero is preserved; TagLib does not expose a
  separate validity flag when it cannot calculate a frame count.

The property object is read under the session mutex and the checked stream
state is verified before the detached JNI record is returned. No mutable
TagLib object or stream pointer crosses JNI. `WAV_AUDIO_PROPERTIES_READ` is
advertised in both format and session capability sets, including read-only
WAV sessions.

## 4. Preservation and type decisions

The phase adds no common-property duplication to the WAVE model. Existing
models retain their established public shapes to avoid an unrelated breaking
API migration. Their format-specific nullability, signed/unsigned widening,
opaque identifiers, raw enum values, and parser limitations remain documented
in their own KDoc and implementation records. No synthetic common model or
closed codec/format enum is introduced where TagLib returns extensible codes.

## 5. Native transport

`NativeWavAudioProperties` is a package-private Java DTO colocated with the
package-private bridge. Native code obtains only the public
`RIFF::WAV::Properties` getters, validates the active parser type, and maps
non-positive bit depth to the unavailable sentinel. The sample-frame getter
is unsigned 32-bit and therefore always fits in JNI `long`. R8 consumer rules
preserve the DTO class, constructor, and fields.

No TagLib source, dependency version, build toolchain, parser admission rule,
or metadata mutation behavior is changed by this phase.

## 6. Verification contract

The patch is checked statically for source/JNI signature agreement, constructor
signature agreement, capability registration, documentation coverage, clean
git whitespace, and clean application to the exact repository base. Android
compilation remains the GitHub Actions validation step.
