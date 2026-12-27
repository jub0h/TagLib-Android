# Phase 4.15.4 — MOD, IT, S3M, and XM Properties

## Scope

This phase exposes the format-specific scalar getters from the TagLib 2.3.2
`Mod::Properties`, `IT::Properties`, `S3M::Properties`, and `XM::Properties`
classes through detached native records, JNI DTOs, and public Kotlin
snapshots. It does not add pattern, instrument, sample, envelope, or effect
object models.

The four properties snapshots are independent public types:

- `TagSession.modAudioProperties`
- `TagSession.itAudioProperties`
- `TagSession.s3mAudioProperties`
- `TagSession.xmAudioProperties`

Each getter returns `null` for another format or when TagLib does not provide
the corresponding properties object. The common `audioProperties` snapshot
continues to provide the `channels()` value. The four specific `channels()`
methods are not duplicated in the format-specific snapshots.

## Exposed fields

### MOD — `Mod::Properties`

| Kotlin field | TagLib getter | Transport |
|---|---|---|
| `instrumentCount` | `instrumentCount()` (`unsigned int`) | `Long` |
| `lengthInPatterns` | `lengthInPatterns()` (`unsigned char`) | `Int`, 0–255 |

The current parser sets the instrument count from the detected MOD marker
family. It reads the pattern-order length from the MOD header. The generic
channel count remains available through `audioProperties.channels`.

### IT — `IT::Properties`

| Kotlin field | TagLib getter | Transport |
|---|---|---|
| `lengthInPatterns` | `lengthInPatterns()` | `Int`, unsigned 16-bit |
| `stereo` | `stereo()` | `Boolean` |
| `instrumentCount` | `instrumentCount()` | `Int`, unsigned 16-bit |
| `sampleCount` | `sampleCount()` | `Int`, unsigned 16-bit |
| `patternCount` | `patternCount()` | `Int`, unsigned 16-bit |
| `version` | `version()` | `Int`, raw unsigned 16-bit value |
| `compatibleVersion` | `compatibleVersion()` | `Int`, raw unsigned 16-bit value |
| `flags` | `flags()` | `Int`, raw unsigned 16-bit mask |
| `special` | `special()` | `Int`, raw unsigned 16-bit mask |
| `globalVolume` | `globalVolume()` | `Int`, unsigned 8-bit |
| `mixVolume` | `mixVolume()` | `Int`, unsigned 8-bit |
| `tempo` | `tempo()` | `Int`, unsigned 8-bit |
| `bpmSpeed` | `bpmSpeed()` | `Int`, unsigned 8-bit |
| `panningSeparation` | `panningSeparation()` | `Int`, unsigned 8-bit |
| `pitchWheelDepth` | `pitchWheelDepth()` | `Int`, unsigned 8-bit |

`lengthInPatterns` is TagLib's effective order count after excluding skip
orders and stopping at the end marker; it is not necessarily the raw order
list capacity. `stereo` is decoded from `IT::Properties::Stereo` in `flags`.
The Kotlin companion object publishes constants matching the upstream IT
flag and special-bit values. `flags` and `special` are retained unchanged so
unknown/future bits are not discarded.

### S3M — `S3M::Properties`

| Kotlin field | TagLib getter | Transport |
|---|---|---|
| `lengthInPatterns` | `lengthInPatterns()` | `Int`, unsigned 16-bit |
| `stereo` | `stereo()` | `Boolean` |
| `sampleCount` | `sampleCount()` | `Int`, unsigned 16-bit |
| `patternCount` | `patternCount()` | `Int`, unsigned 16-bit |
| `flags` | `flags()` | `Int`, raw unsigned 16-bit mask |
| `trackerVersion` | `trackerVersion()` | `Int`, raw unsigned 16-bit value |
| `fileFormatVersion` | `fileFormatVersion()` | `Int`, raw unsigned 16-bit value |
| `globalVolume` | `globalVolume()` | `Int`, unsigned 8-bit |
| `masterVolume` | `masterVolume()` | `Int`, unsigned 8-bit payload after TagLib masks the stereo bit |
| `tempo` | `tempo()` | `Int`, unsigned 8-bit |
| `bpmSpeed` | `bpmSpeed()` | `Int`, unsigned 8-bit |

`lengthInPatterns` is TagLib's effective order count after excluding skip
orders and stopping at the end marker. `stereo` is decoded from the high bit
of the S3M master-volume byte; the exposed `masterVolume` has that bit removed,
matching TagLib's getter. Public constants mirror the flags declared by
`S3M::Properties`.

### XM — `XM::Properties`

| Kotlin field | TagLib getter | Transport |
|---|---|---|
| `lengthInPatterns` | `lengthInPatterns()` | `Int`, unsigned 16-bit |
| `version` | `version()` | `Int`, raw unsigned 16-bit value |
| `restartPosition` | `restartPosition()` | `Int`, unsigned 16-bit |
| `patternCount` | `patternCount()` | `Int`, unsigned 16-bit |
| `instrumentCount` | `instrumentCount()` | `Int`, unsigned 16-bit |
| `sampleCount` | `sampleCount()` (`unsigned int`) | `Long` |
| `flags` | `flags()` | `Int`, raw unsigned 16-bit mask |
| `tempo` | `tempo()` | `Int`, unsigned 16-bit |
| `bpmSpeed` | `bpmSpeed()` | `Int`, unsigned 16-bit |

The `sampleCount` transport widens the complete unsigned 32-bit range to a
non-negative Kotlin `Long`. The public `FLAG_LINEAR_FREQUENCY_TABLE` constant
matches `XM::Properties::LinearFreqTable`; the raw `flags` value is preserved.

## Value semantics

TagLib initializes these property fields to zero and its scalar getters do not
provide a separate validity flag for each field. The binding therefore
preserves numeric zero rather than converting it to `null`. Zero means exactly
what the TagLib getter returned; the binding does not infer whether it means a
real zero, an absent field, or a parser default.

The integer fields are widened without sign extension: MOD instrument count
and XM sample count are transported as 64-bit values, while the unsigned
8-/16-bit fields fit safely in Kotlin `Int`. No codec, bitrate, sample rate,
or duration is inferred from module structure. The common `AudioProperties`
snapshot remains a separate TagLib view; tracker `channels()` values are
exposed there.

## Read-only technical properties

The upstream `Properties` classes declare setters, but those setters only
mutate the in-memory properties object. The concrete tracker `File::save()`
implementations do not serialize modifications to these technical-property
objects. Saving is used by phase 4.15.3 for the limited `Mod::Tag` fields, not
for rewriting pattern counts, versions, flags, volumes, tempo, panning, or
other technical fields. No technical-property setters are exposed, and no
tracker-specific property-write capability is advertised.

The four capabilities are:

- `MOD_AUDIO_PROPERTIES_READ`
- `IT_AUDIO_PROPERTIES_READ`
- `S3M_AUDIO_PROPERTIES_READ`
- `XM_AUDIO_PROPERTIES_READ`

Each identifier is advertised only for its matching parser in both
`formatCapabilities` and `sessionCapabilities`. Because these are read
operations, the session capabilities are available for read-only and writable
sessions alike. `AudioFormatInfo.capabilities` remains the intersection of the
format and session sets.

## JNI and resource handling

Each format has its own native record, JNI method, immutable package-private
Java DTO, and public Kotlin data class. The native operation checks the active
format, verifies the concrete TagLib file object and its properties pointer,
reads only scalar values already parsed by TagLib, and verifies the checked
stream/source state before returning. The operation does not traverse pattern,
instrument, sample, or effect structures and does not allocate payload-sized
buffers.

Unsigned 32-bit counts are widened to `jlong` before JNI. All other tracker
specific fields fit into signed `jint` without loss. Kotlin constructors check
the documented unsigned widths, and raw bit masks are preserved.

## Out of scope

- Pattern and order-table editing or enumeration.
- Instrument/sample records, sample payloads, envelopes, and effect data.
- Playback/rendering or codec/bitrate inference for tracker modules.
- Writing `Properties` values or adding format-specific mutation APIs.
- Artwork, separate tag creation, multivalue properties, or selective tag
  stripping for tracker formats.
