# Phase 4.12.2 — APE File

## Scope

This phase exposes the format-specific surface of TagLib 2.3.2 `APE::File` for Monkey's Audio files. It is separate from APEv2 item support: phase 4.12.1 exposes APE items for MPEG, APE, MPC and WavPack, while this phase exposes `APE::File` state and `APE::Properties` only for the native Monkey's Audio parser.

## Public API

`TagSession.apeFileInfo` returns an `ApeFileInfo` snapshot for APE sessions and `null` for other formats. Its `hasApeTag` and `hasID3v1Tag` values come from the session's source-presence snapshot, which is captured from `APE::File::hasAPETag()` and `hasID3v1Tag()` when the parser is opened. They remain source facts even after a Working Copy save and are not mutable Working Copy state. In particular, `APETag(true)` may create an in-memory tag object even when no APE tag was present in the source.

`TagSession.apeAudioProperties` returns a detached `ApeAudioProperties` snapshot for APE sessions and `null` for other formats or when TagLib has no properties object. It exposes `version()`, `bitsPerSample()`, `sampleFrames()`, `lengthInMilliseconds()`, `bitrate()`, `sampleRate()` and `channels()`. `sampleFrames()` is widened from TagLib's unsigned 32-bit value to Kotlin `Long`; it remains the value TagLib reports and cannot recover any overflow that may already have occurred inside TagLib while parsing older APE headers. Signed measurements that are negative in a malformed header are normalized to zero; zero also represents TagLib's default/unavailable value.

## Writing, stripping and saving

The phase does not introduce a second writer. `APE::File::properties()` projects APE properties when both APE and ID3v1 are present. Common `setProperties()` continues to call `APE::File::setProperties()`: TagLib updates the ID3v1 tag when one exists and applies the properties to `APETag(true)`, creating an APE tag object when needed. Existing `createTag()` and `stripTag()` use the format registry and `APE::File::APETag()`, `ID3v1Tag()` and `strip()`; `save()` continues through the common Working Copy save-and-verify pipeline.

`APE::File::strip()` can remove APE and ID3v1 independently. TagLib also ensures that an APE tag object exists when no ID3v1 object remains; this object may be empty and does not mean that an APE tag existed in the source. Changes remain staged in the Working Copy until save and publication are performed through their existing separate operations. The parser's source-presence methods are not used to report staged state.

## Format boundary

| Format | APEv2 item API | `APE::File` presence/properties API |
|---|---:|---:|
| MPEG | Yes | No |
| Monkey's Audio (APE) | Yes | Yes |
| Musepack (MPC) | Yes | No |
| WavPack | Yes | No |

APEv2 is a metadata tag family that can be embedded in multiple audio formats. Monkey's Audio is a distinct audio container/parser with its own technical-properties class. The APE-specific properties API must not be inferred from the presence of an APEv2 tag on another format.

## Capability identifiers

`APE_FILE_INFO_READ` and `APE_AUDIO_PROPERTIES_READ` are advertised at the format and session levels only for the APE parser. The existing common metadata, APE item, tag creation/removal and save capabilities continue to use their existing operation paths and writable-session checks.

## Source limitations

TagLib 2.3.2 reports numeric defaults when it cannot decode a measurement; the API preserves those defaults as zero rather than fabricating a value. The properties object is created only when the parser is asked to read properties; TagLib-Android currently constructs `APE::File` with `readProperties=true`. `hasAPETag()` and `hasID3v1Tag()` are sampled when the session opens; the public `ApeFileInfo` snapshot remains tied to that original state even if a later save updates the parser's internal locations. The flags do not report whether the corresponding in-memory tag object currently exists after `createTag()` or `stripTag()`.
