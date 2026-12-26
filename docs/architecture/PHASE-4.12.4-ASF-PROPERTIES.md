# Phase 4.12.4 — ASF Audio Properties

## Scope

This phase exposes the ASF-specific technical fields provided by TagLib 2.3.2 `ASF::Properties`. It complements the common `AudioProperties` snapshot without duplicating common duration, bitrate, sample-rate, or channel measurements.

The phase also completes the ASF attribute resource-budget review by preflighting complete source snapshots before copying their values into detached native records and by enforcing cumulative metadata/artwork ceilings while converting multivalue Java mutation inputs.

## Public Kotlin contract

`TagSession.asfAudioProperties` returns a detached `AsfAudioProperties` snapshot for ASF sessions. It returns `null` for non-ASF sessions or when TagLib returns no ASF properties object.

The model exposes:

| Field | Contract |
|---|---|
| `bitsPerSample` | Positive bit depth, or `null` when TagLib reports a non-positive value. |
| `codec` | `AsfAudioCodec` mapped from TagLib's `ASF::Properties::Codec`; unrecognized values map to `UNKNOWN`. |
| `codecName` | Concrete codec name, or `null` when TagLib returns an empty string. |
| `codecDescription` | Codec description/settings, or `null` when TagLib returns an empty string. |
| `isEncrypted` | TagLib's encryption flag. |

The codec enum maps TagLib's declared values in order:

| TagLib value | Kotlin value |
|---|---|
| `Unknown` | `UNKNOWN` |
| `WMA1` | `WMA1` |
| `WMA2` | `WMA2` |
| `WMA9Pro` | `WMA9_PRO` |
| `WMA9Lossless` | `WMA9_LOSSLESS` |

The wrapper does not expose setters for these properties. They are parser-derived technical information. Common measurements remain available through `TagSession.audioProperties` and are not duplicated in `AsfAudioProperties`.

## Native and JNI behavior

The native session verifies the active format and concrete `ASF::File` type, obtains `ASF::Properties` through `audioProperties()`, normalizes non-positive bit depth to an unavailable sentinel, and maps out-of-range codec enum values to TagLib's `Unknown` value. Codec strings are bounded individually by `maxTextFieldBytes` and together by `maxMetadataBytes`; embedded NUL characters are rejected. The checked stream and source identity are verified before returning the snapshot.

The JNI DTO is immutable and detached. Empty codec strings become Kotlin `null`; unknown codec ordinals fail closed to `AsfAudioCodec.UNKNOWN`.

## Capability

`ASF_AUDIO_PROPERTIES_READ` is advertised only for ASF by both the format and session capability sets. It is available in read-only and writable sessions. No create, write, or remove capability is added for parser-derived properties.

## ASF attribute budget hardening

Before a full ASF attribute snapshot or exact-name snapshot allocates its detached record collection, native code preflights key count, value count, per-field text size, aggregate metadata bytes, binary sizes, and artwork count/byte budgets using TagLib's stored attribute sizes and bounded text conversions. It accounts for QWord values as eight bytes instead of relying on TagLib 2.3.2 `Attribute::dataSize()`, whose implementation reports five for QWord values.

For multivalue mutation inputs, JNI checks exact-name consistency and cumulative metadata/artwork budgets while reading the Java array, rather than waiting until the complete collection has been copied. Kotlin continues to perform the same caller-facing preflight, and the native operation repeats candidate validation before mutation.

These checks bound wrapper snapshot/transport allocations. They do not change TagLib's parser allocation behavior or promise a global parser-memory ceiling for every malformed ASF file.

## Upstream behavior and limits

TagLib 2.3.2 exposes only the codec families listed above. `codecName()` and `codecDescription()` may be empty when information is unavailable. `bitsPerSample()` may be zero. The codec enum is a classification of the stream format, not a complete codec identifier; the concrete name and description remain separate fields.

The existing ASF attribute parser limitation remains unchanged: attributes with unknown type codes are discarded by TagLib before the wrapper can inspect them. ASF save continues to use TagLib's native distribution and serialization rules.

## Out of scope

- Setters or mutation operations for `ASF::Properties`.
- Lower-level ASF objects, descriptors, stream configuration, and packet structures.
- New parser admission, TagLib source changes, or changes to the common audio-properties model.
- Toolchain, dependency, CMake version, NDK, Gradle, or Kotlin version changes.
