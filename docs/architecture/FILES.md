# Project File Registry

This document records the responsibilities of the files currently present in the repository.

It must be updated whenever the project structure or file responsibilities change.

## Kotlin Package Layout

Kotlin packages mirror the source-directory hierarchy under
`lib/src/main/kotlin/io/github/jub0h/taglib/android/`. The root package contains
only the library façade/session, open configuration, and exception hierarchy.
Shared models are grouped under `core`, `artwork`, and `publication`; format
models are grouped under their corresponding format directories. Internal
Kotlin implementations that call package-private Java JNI classes share the Java
`internal` package; standalone codecs use `internal/jni`, and publication
implementations use `internal/publication`. Java JNI bridge classes and DTOs remain
under the Java `internal` package with their original names and visibility.

## Architecture Documents

| File | Responsibility |
|---|---|
| `docs/architecture/PHASE-4.6.4-JNI-TRANSPORT-CONTRACT.md` | Defines the Kotlin/Java/JNI/C++ layer responsibilities, detached DTO evolution rules, lossless TagLib 2.3.2 value transport, opaque native-handle ownership, JNI operation and error protocols, multi-stage cleanup, and integration checklist for future metadata families. |
| `docs/architecture/PHASE-4.6.5-RESOURCE-SECURITY-POLICY.md` | Defines resource-security invariants, maps actual source/read/text/artwork/container/compression/scan limits to their enforcement points, audits the three TagLib 2.3.2 upstream patch scripts, and establishes unknown-metadata and admission rules for future metadata families. |
| `docs/architecture/PHASE-4.6.6-API-COMPATIBILITY-POLICY.md` | Defines public Kotlin package and naming conventions, detached snapshots and editing-input rules, null/empty/index semantics, partial-write and publication result contracts, unknown enum handling, experimental API lifecycle, deprecation and JVM binary compatibility policy, and the complete phase 4.6.5 public Kotlin API inventory. |
| `docs/architecture/PHASE-4.7.1-PROPERTY-MAP.md` | Defines the completed common PropertyMap snapshot, replacement, partial update, merge, selective removal, normalization, empty-list, unsupported-data, resource-limit, and write-failure contracts. |
| `docs/architecture/PHASE-4.7.4-WRITE-MANAGEMENT.md` | Defines grouped Working Copy write execution, preflight validation, per-operation outcomes, save-once behavior, native-session invalidation, and the separation between save and publication. |
| `docs/architecture/PHASE-4.8.1-ARTWORK-MODEL.md` | Defines the common artwork input model, picture-type normalization, defensive byte ownership, metadata validation, and the boundary between artwork models and later mutation phases. |
| `docs/architecture/PHASE-4.8.2-ARTWORK-WRITE.md` | Defines generic PICTURE mutation, snapshot-preserving add/replace/remove operations, TagLib format limitations, resource checks, and capability reporting. |
| `docs/architecture/PHASE-4.8.3-ARTWORK-ADAPTERS.md` | Defines the native artwork representations, the ID3v2-only MPEG APIC adapter, format-level artwork details, and metadata preservation limitations. |
| `docs/architecture/PHASE-4.9.1-ID3V1.md` | Defines ID3v1.0/1.1 detection, Latin-1 and field-width write validation, raw genre-byte access, the TagLib genre table, and supported parser families. |
| `docs/architecture/PHASE-4.9.2-ID3V2-TAG.md` | Defines ID3v2 header/frame-order snapshots, safe padding derivation, explicit ID3v2.3/2.4 serialization, TagLib 2.3.2 structural write limitations, and format-specific version support. |
| `docs/architecture/PHASE-4.9.3-ID3V2-FRAMES.md` | Defines generic ID3v2 frame snapshots and binary add/replace/remove operations, resource limits, ordering semantics, and TagLib frame-factory limitations. |
| `docs/architecture/PHASE-4.11.1-MP4-TAG-ITEMS.md` | Defines typed MP4 item snapshots and mutation, ItemFactory handler mapping, raw preservation for unrecognized ilst items, resource limits, and the boundary to later chapter, atom, and STEM phases. |
| `docs/architecture/PHASE-4.11.2-MP4-COVER-ART.md` | Defines the specialized MP4 `covr` cover-art model and ordered read/write operations, native format/MIME mapping, common artwork interoperability, opaque-item safeguards, and artwork resource limits. |
| `docs/architecture/PHASE-4.11.3-MP4-CHAPTERS.md` | Defines independent Nero and QuickTime chapter representations, detached read states, duration derivation, safe replacement/removal, time/title constraints, resource budgets, and capability reporting. |
| `docs/architecture/PHASE-4.11.4-MP4-ATOMS.md` | Defines bounded read-only MP4 atom hierarchy snapshots, payload-read restrictions, snapshot ownership/invalidation, recognized container prefixes, stream budgets, and the no-generic-write boundary. |
| `docs/architecture/PHASE-4.11.5-MP4-PROPERTIES-STEM.md` | Defines MP4-specific audio properties, the opaque-byte STEM contract, live `hasMP4Tag()` semantics, and structurally guarded `ilst`/STEM stripping across Working Copy saves. |
| `docs/architecture/PHASE-4.12.1-APE-TAG.md` | Defines the typed APE item contract, footer snapshots, item-level mutation and read-only rules, resource budgets, APEv1-to-APEv2 save normalization, and supported format families. |
| `docs/architecture/PHASE-4.12.2-APE-FILE.md` | Defines Monkey's Audio source tag-presence snapshots, APE-specific technical properties, the distinction between APEv2 metadata and the APE audio format, and the existing Working Copy write/strip/save behavior. |
| `docs/architecture/PHASE-4.13.4-AIFF.md` | Defines AIFF/AIFF-C technical-property snapshots, ID3v2 presence and selective stripping, versioned saves, RIFF chunk-retention behavior, and unsupported AIFF metadata surfaces. |
| `docs/architecture/PHASE-4.14.1-DSF.md` | Defines DSF-specific technical-property snapshots, ID3v2 creation and selective stripping, existing versioned-save behavior, source-presence limitations, and DSF file-layout preservation boundaries. |
| `docs/architecture/PHASE-4.14.2-MPC.md` | Defines Musepack-specific property snapshots, Q8.8 ReplayGain values, existing APEv2/ID3v1 presence and mutation operations, and parallel-tag save semantics. |
| `docs/architecture/PHASE-4.14.3-TRUEAUDIO.md` | Defines TrueAudio-specific property snapshots, existing ID3v1/ID3v2 presence and mutation operations, the default-save-only restriction, and TagLib's TTA version parsing boundary. |
| `docs/architecture/PHASE-4.14.4-WAVPACK.md` | Defines WavPack version, bit-depth, lossless/DSD mode and sample-frame snapshots, existing parallel APEv2/ID3v1 operations, and TagLib's save/preservation limitations. |
| `docs/architecture/PHASE-4.14.5-SHORTEN.md` | Defines Shorten-specific technical-property snapshots, the read-only `Shorten::Tag` stub exposure, empty tag-family semantics, and TagLib 2.3.2 write/save limitations. |
| `docs/architecture/PHASE-4.15.2-DSDIFF.md` | Defines DSDIFF DIIN/ID3v2 metadata operations, technical properties, bounded root/child chunk inspection and payload reads, save/strip behavior, and the no-generic-chunk-mutation boundary. |
| `docs/architecture/PHASE-4.15.3-TRACKER-COMMON.md` | Documents the shared tracker tag contract, writable common fields, multiline COMMENT mapping, per-format save behavior, and unsupported metadata/strip/artwork operations. |
| `docs/architecture/PHASE-4.16.3-MATROSKA-CHAPTERS.md` | Defines detached Matroska edition/chapter/display models, guarded whole-collection replacement, timestamp and UID representation, resource budgets, and TagLib's nested/unknown EBML preservation boundary. |
| `docs/architecture/PHASE-4.16.4-MATROSKA-ATTACHMENTS.md` | Defines metadata-only attachment enumeration, bounded single-payload extraction, image/artwork adaptation, guarded attachment mutations, and TagLib deferred-data preservation constraints. |
| `docs/architecture/PHASE-4.16.5-MATROSKA-TRACKS-CUES-SEEKHEAD.md` | Defines detached per-track properties, CuePoint/CueTrackPositions and SeekHead snapshots, bounded Segment EBML element inspection, raw unsigned-value transport, and read-only structural coverage boundaries. |
| `docs/architecture/PHASE-4.16.6-MATROSKA-EBML-SAFETY.md` | Defines typed detached EBML payload wrappers, validated VINT/header/range descriptors, hardened pinned-parser boundaries, bounded single-binary reads, and opaque read-only unknown/Void elements. |
| `docs/architecture/PHASE-4.17.1-AUDIO-PROPERTIES.md` | Defines the complete common AudioProperties snapshot, nullable unknown-value transport, zero-value preservation, controlled ReadStyle selection, parser-specific style limitations, and the boundary to per-format models. |
| `docs/architecture/PHASE-4.17.2-FORMAT-AUDIO-PROPERTIES.md` | Audits the detached format-specific audio-property models and documents the completed WAVE format-ID, bit-depth, and sample-frame snapshot. |
| `docs/architecture/PHASE-4.17.3-TOOLKIT-DATA-TYPES.md` | Defines the safe Kotlin mapping for TagLib toolkit strings, string/binary lists, recursive variants and maps, picture categories, version constants, and the detached runtime VersionNumber API. |
| `docs/architecture/PHASE-4.17.4-UTILITIES-DIAGNOSTICS.md` | Defines runtime TagLib and configured binding-version reporting, structured native failure diagnostics, the detached per-session I/O/resource metrics contract, and the safety-based exclusion of TagLib's process-global DebugListener. |
| `docs/architecture/PHASE-4.17.5-FILEREF-DETECTION.md` | Audits TagLib FileRef/FileTypeResolver parity, documents the controlled content-based parser dispatcher, and defines caller-owned ParcelFileDescriptor duplication and read-only session semantics. |

## Root Configuration

| File | Responsibility |
|---|---|
| `settings.gradle.kts` | Defines plugin and dependency repositories, the root project name, and included modules. |
| `gradle.properties` | Defines global Gradle, AndroidX, and Kotlin build properties, plus the configurable `taglibAndroidVersion` binding-version property reported by the public API. |
| `README.md` | Documents the library's purpose, intended architecture, usage examples, compatibility, and licensing. |
| `LICENSE` | Contains the project's Apache License 2.0 terms for TagLib-Android code. |
| `THIRD_PARTY.md` | Records third-party components, versions, licenses, and distribution notices. |

## Gradle Wrapper

| File | Responsibility |
|---|---|
| `gradlew` | Unix Gradle Wrapper launcher used by local environments and CI. |
| `gradlew.bat` | Windows Gradle Wrapper launcher. |
| `gradle/wrapper/gradle-wrapper.jar` | Gradle Wrapper bootstrap implementation. |
| `gradle/wrapper/gradle-wrapper.properties` | Defines the Gradle distribution used by the Wrapper. |

## GitHub Actions

| File | Responsibility |
|---|---|
| `.github/workflows/android-ci.yml` | Builds the Android library and runs Android Lint on pushes and pull requests targeting `main`, with manual execution support. |

## Library Module

| File | Responsibility |
|---|---|
| `lib/build.gradle.kts` | Configures the Android library module, SDK levels, Java/Kotlin targets, NDK version, supported ABIs, CMake integration, dependencies, consumer R8 rules, and the generated binding-version BuildConfig field. |
| `lib/consumer-rules.pro` | Preserves JNI bridge methods, native exception metadata, and transport DTO members accessed from C++, including APE/ASF/AIFF/WAVE/DSF/DSDIFF/MPC/TTA/WavPack/Shorten/MP4/Matroska attachment, track, cue, SeekHead, EBML inspection and bounded binary-read DTOs, WAV broadcast, and RIFF/DSDIFF chunk DTOs. |
| `lib/src/main/assets/third_party/taglib-notice.txt` | Packages the TagLib 2.3.2 MPL-1.1 attribution and source-availability notice with the Android library. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagLib.kt` | Provides the public entry point for opening local files, filesystem paths, supported Android URIs, and caller-owned ParcelFileDescriptor sources with immutable open options; descriptor inputs are duplicated and produce read-only sessions; exposes linked TagLib runtime and configured binding versions; Context-backed File/path and URI sessions expose their respective publication paths, and MediaStore batch write-permission requests are created without launching UI. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/toolkit/VersionNumber.kt` | Defines the immutable three-component TagLib version value, its packed 24-bit representation, validation, ordering, and string form. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/diagnostics/TagLibDiagnostic.kt` | Defines stable native error categories and detached operation, errno, resource-name, and measured-limit context attached to native-originated public exceptions. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/diagnostics/TagSessionMetrics.kt` | Defines the public immutable cumulative snapshot of checked-stream, container-budget, decompression-budget, and artwork-transfer counters for one open session. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Owns the Android source descriptor, opaque native handle, optional private working copy, and local or content URI publication target; serializes session operations, exposes a detached cumulative I/O/resource-budget metrics snapshot, executes grouped metadata, artwork, APE item, MP4 item, chapter, Matroska SimpleTag, Matroska chapter-edition and attachment mutations with one save and no publication, exposes ID3v1/ID3v2 details and frame operations, typed APE and MP4 items, APE footer and Monkey's Audio file/property details, AIFF/AIFF-C and WAVE technical properties, DSF, DSDIFF, Matroska, Musepack, TrueAudio, WavPack, and Shorten technical properties, common AudioProperties and Matroska read-style selection, chapter-edition access, metadata-only attachments, bounded attachment extraction/mutation, per-track snapshots, cue points, SeekHead entries, typed EBML snapshots and separately budgeted binary-element reads, DSDIFF DIIN/ID3v2 families and bounded read-only chunk snapshots/payloads, shared TRACKER_METADATA snapshots and common-property writes for MOD/IT/S3M/XM, MP4 cover-art, chapter, bounded atom-inspection, WAV RIFF chunk snapshots and bounded payload reads, live tag-presence, guarded strip operations, and FAST/VERIFIED content publication. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/OpenOptions.kt` | Defines immutable open options, resource profiles, source/read/text/artwork/attachment/EBML-binary/container/compression/scan policy groups, and the independent Matroska and common AudioProperties read-style requests. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaOptions.kt` | Defines the public Matroska FAST/AVERAGE/ACCURATE read styles and COMPACT/DO_NOT_SHRINK/AVOID_INSERT write styles. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaAudioProperties.kt` | Defines a detached snapshot of Matroska document type/version, first recognized audio CodecID, Segment title, and bit depth; complete per-track enumeration is provided separately by `MatroskaTrack`. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaChapterDisplay.kt` | Defines one localized Matroska chapter display string. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaChapter.kt` | Defines one direct-child Matroska chapter with nanosecond timestamps, raw UID bits, hidden state, and immutable displays. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaChapterEdition.kt` | Defines one Matroska chapter edition with raw UID bits, default/ordered flags, and an immutable ordered list of direct chapters. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaAttachment.kt` | Defines detached Matroska attachment metadata, including ordered index, name, MIME, description, UID, and declared byte size. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaAttachmentInput.kt` | Defines a defensive-copy input payload for bounded Matroska attachment creation and replacement. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaTrack.kt` | Defines detached audio/video TrackEntry properties, preserving raw unsigned numeric fields and optional codec/name/language details. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaCuePoint.kt` | Defines detached CuePoint and CueTrackPositions records, including Segment ticks, cluster/relative positions, optional timing and reference-time values. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaSeekHeadEntry.kt` | Defines a detached SeekHead target with its Segment-relative position and a nullable resolved absolute file offset. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaEbmlSnapshot.kt` | Defines immutable EBML element descriptors, typed payload wrappers for Master/UInt/Float/String/Binary/DeferredBinary/Void/Opaque elements, VINT and unknown-size metadata, and bounded binary payload access through TagSession. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/ResourceBudgets.kt` | Defines validated immutable container, compression, and scan budget groups with absolute ceilings. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagLibException.kt` | Defines the public exception hierarchy and an optional detached structured diagnostic for failures translated from the native boundary. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioProperties.kt` | Defines the public immutable common audio-properties snapshot, millisecond/second aliases, nullable measurements, and the controlled TagLib AudioProperties read-style enum. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/flac/FlacAudioProperties.kt` | Defines detached FLAC STREAMINFO measurements and a defensively copied MD5 signature. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/flac/FlacMetadataBlock.kt` | Defines detached FLAC PICTURE and caller-created opaque metadata-block payload models with bounded lengths. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/flac/FlacMetadataBlockCodec.kt` | Parses, creates, and renders FLAC PICTURE and unknown metadata-block payloads through TagLib. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/flac/FlacMetadataInfo.kt` | Defines the snapshot of FLAC ID3v1/ID3v2, XiphComment, iXML, and BEXT metadata-presence flags. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/mpeg/MpegAudioProperties.kt` | Defines nullable MPEG audio/frame measurements, MPEG version/layer and channel enums, and optional Xing/VBRI details. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/mpeg/MpegVbrHeader.kt` | Defines stream-declared Xing/VBRI frame count and byte-size measurements. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/ogg/OggContainerInfo.kt` | Defines an immutable structural snapshot of Ogg physical pages and logical streams. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/ogg/OggLogicalStreamInfo.kt` | Defines aggregate page, sequence, granule-position, and stream-boundary information for one Ogg logical stream. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/ogg/OggPageData.kt` | Defines a detached copy of one complete Ogg page, including the stored checksum. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/ogg/OggPageInfo.kt` | Defines one Ogg physical-page snapshot, including byte ranges, stream identity, packet lacing, and boundary flags. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/OpusAudioProperties.kt` | Defines detached Opus identification-header values and the derived output-gain decibel view. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/SpeexAudioProperties.kt` | Defines detached Speex identification-header version and nominal bitrate values. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/VorbisAudioProperties.kt` | Defines detached Vorbis identification-header version and raw maximum, nominal, and minimum bitrate values. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/XiphCommentInfo.kt` | Defines the active parser's detached XiphComment vendor identifier and field count. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/riff/AiffAudioProperties.kt` | Defines the detached AIFF/AIFF-C bit-depth, sample-frame, compression-identifier, and compression-name snapshot with defensive byte-array ownership. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/riff/WavAudioProperties.kt` | Defines the detached WAVE format ID, optional positive bit depth, and unsigned sample-frame count widened to Kotlin `Long`. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/DsfAudioProperties.kt` | Defines the detached DSF format-version, format-ID, channel-type, bit-depth, sample-count, and per-channel block-size snapshot. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/DsdiffAudioProperties.kt` | Defines detached DSDIFF bit-depth and per-channel sample-count measurements. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/DsdiffChunkInfo.kt` | Defines one detached root or immediate child DSDIFF chunk record, including its parent index, opaque payload offset/size, padding, known-ID, and container flags. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/DsdiffChunkSnapshot.kt` | Defines an immutable flattened DSDIFF root/child chunk snapshot with root-level convenience access and a validated total count. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/artwork/Artwork.kt` | Defines public embedded-picture metadata, standardized picture categories, detached picture-byte snapshots with owned JNI-byte adoption, and conversion between the common input model and TagLib PICTURE records. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/artwork/ArtworkFormatDetails.kt` | Describes the native artwork storage adapter selected for a format and the picture metadata fields that representation can preserve. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/artwork/ArtworkInput.kt` | Defines validated immutable input metadata and defensively owned non-empty image bytes for artwork mutation, including absolute MIME/description ceilings; it does not perform image decoding. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioFormatInfo.kt` | Defines public audio format, granular operation-capability, and tag-family identifiers, together with an immutable format snapshot that separates format support, session availability, and their effective intersection. Matroska advertises common PropertyMap, flat SimpleTag, chapter, attachment-metadata and image-artwork read operations; mutation capabilities are session-gated to complete writable sources without pre-existing Tags, Chapters, Attachments or other complex elements, including empty structural elements. Image attachments participate in generic artwork reads, while generic artwork mutation remains disabled. Existing capability identifiers retain their original ordinals; new Matroska identifiers are appended. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v1/Id3v1TagInfo.kt` | Defines the detected ID3v1 version, raw genre byte, track number, default text encoding, and source/write field-width details. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v1/Id3v1Genres.kt` | Exposes TagLib's canonical ID3v1 genre table and case-sensitive name/index lookups without duplicating the upstream table. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v2/Id3v2TagInfo.kt` | Defines the immutable ID3v2 header, size, padding, and ordered frame-identifier snapshot. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v2/Id3v2FrameInfo.kt` | Defines a detached immutable frame snapshot with flags, sizes, parsed ID, and defensive rendered bytes. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v2/Id3v2WriteVersion.kt` | Selects ID3v2.3 or ID3v2.4 for explicit versioned saves on supported formats. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeItem.kt` | Defines a detached APE item snapshot with its key, typed value, and read-only flag. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeItemValue.kt` | Defines immutable APE text, binary, locator, and reserved values with defensive byte ownership. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeTagInfo.kt` | Defines source-presence, footer, declared-item, parsed-item, and size measurements for APE tags. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeFileInfo.kt` | Defines original-source APE and ID3v1 presence flags reported by the Monkey's Audio parser. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeAudioProperties.kt` | Defines detached Monkey's Audio version, sample format, sample-frame, duration, bitrate, rate, and channel measurements. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/MpcAudioProperties.kt` | Defines detached Musepack stream-version, frame-count, sample-count, and Q8.8 ReplayGain measurements. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/WavPackAudioProperties.kt` | Defines detached WavPack version, bit-depth, lossless/DSD mode, and sample-frame measurements. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/ShortenAudioProperties.kt` | Defines detached Shorten version, file-type code, bit depth, and sample-frame measurements. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaAudioProperties.kt` | Defines detached Matroska document type/version, recognized audio CodecID, Segment title, and bit-depth measurements. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaOptions.kt` | Defines Matroska read and write style enums with bounded-read defaults and phase-specific no-op save semantics. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/TtaAudioProperties.kt` | Defines detached TrueAudio version, bit-depth, and sample-frame measurements, preserving TagLib's TTA version-1 parsing boundary. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4Item.kt` | Defines one detached MP4 item snapshot with its key, typed value, atom data type, and TagLib handler. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4ItemType.kt` | Defines MP4 item value types, TagLib ItemFactory handler names, and MP4 cover-art encoding identifiers. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4ItemValue.kt` | Defines detached typed MP4 item values, including scalar/list values, binary payloads, cover-art entries, raw STEM bytes, and opaque unknown item bytes with defensive ownership. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4Chapter.kt` | Defines the independent Nero/QuickTime chapter selector, detached chapter entry/list models, malformed/absent/present state, and derived duration field. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4Atom.kt` | Defines one immutable MP4 atom hierarchy entry with snapshot-relative path, byte offsets/sizes, container metadata, UUID user type, and private session/snapshot ownership tokens. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4AudioProperties.kt` | Defines the detached MP4 technical-properties snapshot and stable codec enum while retaining the raw codec FourCC. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioTag.kt` | Defines the common metadata read/write contract, including multi-value properties, explicit unsupported-data removal, nullable convenience fields, and the destructive tracker COMMENT-to-module-name semantics. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagWriteResult.kt` | Defines the immutable result of common metadata mutation, including values TagLib could not apply. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagWriteTransaction.kt` | Defines the ordered write-transaction DSL for grouping common, family-scoped, unsupported-data, complex-property, artwork, MP4 item/cover-art/chapter, tag-family, and raw ID3v1 genre mutations before one save. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagWriteTransactionResult.kt` | Defines immutable per-operation and transaction-level outcomes, including partial application, unattempted operations, save failure, and native-session invalidation. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagPublicationResult.kt` | Reports completed local atomic replacement or non-atomic content URI publication, including read-back verification and durability outcomes. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/PublishMode.kt` | Selects FAST content URI publication or VERIFIED publication with post-write SHA-256 read-back. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/publication/FileSourceResolver.kt` | Resolves `File`, filesystem paths represented as files, `file://`, and `content://` sources into parcel descriptors; duplicates caller-owned ParcelFileDescriptor instances for independent session ownership; validates local publication candidates and opens their parent directory without retaining a Context. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/publication/LocalPublicationTarget.kt` | Owns the retained parent-directory descriptor and destination entry name used by descriptor-relative atomic publication. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/publication/ContentUriPublicationTarget.kt` | Retains only the application ContentResolver and source Uri, opens fresh `rw` and read-back descriptors, verifies complete provider content using bounded-buffer SHA-256, and translates recoverable API 29+ write permission requests. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/publication/WorkingCopyManager.kt` | Creates exclusive private working-copy files, validates directory and source identity, checks available storage and source-size budgets, copies and verifies content with a fixed buffer, synchronizes the copy, acquires its exclusive advisory lock, and opportunistically removes only verified orphan copies while holding the directory coordination lock. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/publication/WorkingCopy.kt` | Owns a session working-copy descriptor and lock; safely removes only the original file identity it created and releases the descriptor on session close. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeExceptionMapper.kt` | Maps stable internal JNI error codes into the public Kotlin exception hierarchy, including read-only metadata and ID3v1 genre writes, save, storage, source-change, and publication failures. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Keeps package-private Java JNI classes behind a Kotlin adapter, maps Matroska read/write styles and detached properties, SimpleTags, chapter editions, attachments, tracks, cues, SeekHead entries, and EBML snapshots, validates Matroska and other container structures/resource budgets, converts detached APE/ASF/AIFF/WAVE/DSF/DSDIFF/MPC/TTA/WavPack/Shorten/Matroska/MP4/RIFF DTOs, validates atom, DSDIFF, RIFF and EBML snapshots and bounded payload reads, transports metadata mutation, save/publication, and file-lock operations, and converts native snapshots/results—including separate format and session capability sets—into public Kotlin models; it also converts the packed native TagLib runtime version into VersionNumber. |

## Internal Java JNI Contract

| File | Responsibility |
|---|---|
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares package-private native entry points, loads the JNI library on demand, and exposes backend and TagLib runtime versions, file-lock and session operations, common metadata and audio properties, controlled generic/Matroska read-style session opening, ID3v1/ID3v2, APE item/footer and Monkey's Audio file/property operations, Matroska SimpleTag/chapter/attachment/track/cue/SeekHead/EBML operations, format-specific audio properties, typed ASF attributes, AIFF/WAVE, DSF and DSDIFF properties/chunk transport, MP4 item/cover-art/chapter/atom/property operations, WAV broadcast and RIFF chunk transport, save, publication, I/O metrics, and write-state operations. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeDsdiffAudioProperties.java` | Carries detached DSDIFF-specific bit-depth and sample-count values across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeDsdiffChunkInfo.java` | Carries one indexed DSDIFF root/child chunk record across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeDsdiffChunkSnapshot.java` | Carries the bounded DSDIFF chunk array and total count across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeErrorCode.java` | Defines stable numeric error codes exchanged between JNI and the Kotlin adapter. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeTagLibException.java` | Carries structured native error information, including code, operation, message, optional POSIX errno, resource name, measured actual/maximum values, and whether a failed content publication may have modified its destination. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeResourceBudgets.java` | Transports the immutable container, compression, and scan limits to JNI as flat primitive fields. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeAudioProperties.java` | Transports common technical audio measurements from JNI, using negative values only for unavailable getters while preserving reported zero values. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeWavAudioProperties.java` | Carries the raw WAVE format ID, optional bit depth, and sample-frame count across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeId3v2Info.java` | Carries a detached ID3v2 structural snapshot across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeId3v2Frame.java` | Carries one detached ID3v2 frame snapshot and its rendered bytes across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeApeItem.java` | Carries one detached typed APE item snapshot or mutation input across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeApeTagInfo.java` | Carries source/footer and parsed-item measurements across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeApeFileInfo.java` | Carries original-source APE and ID3v1 presence flags across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeApeAudioProperties.java` | Carries detached Monkey's Audio technical properties across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeAsfAttribute.java` | Carries one detached typed ASF attribute value, selectors, and optional picture metadata across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMp4Item.java` | Carries one typed MP4 item snapshot or mutation input across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMp4CoverArt.java` | Carries one MP4 cover-art encoding and detached payload across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMp4ChapterList.java` | Carries chapter state, title array, start-time array, and derived-duration array across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMp4Atom.java` | Carries one atom snapshot entry, its hierarchy path, byte layout, and native snapshot token across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMp4AudioProperties.java` | Carries common and MP4-specific audio measurements, encryption state, codec enum value, and codec FourCC across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeWavPackAudioProperties.java` | Carries detached WavPack version, bit-depth, lossless/DSD mode, and sample-frame measurements across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeShortenAudioProperties.java` | Carries the detached Shorten version, file-type code, bit depth, and sample-frame count across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaAudioProperties.java` | Carries the detached Matroska document type/version, codec identifier, Segment title, and bit depth across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaSimpleTag.java` | Carries a detached text or binary direct-child SimpleTag and its target, language, and UID metadata across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaChapterDisplay.java` | Carries one detached Matroska chapter display string and language across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaChapter.java` | Carries one direct Matroska chapter's nanosecond timestamps, UID bit pattern, hidden flag, and display array across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaChapterEdition.java` | Carries one Matroska edition's UID, default/ordered flags, and ordered direct chapter array across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaAttachment.java` | Carries metadata-only Matroska attachment records across JNI without transferring attachment payload bytes. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaTrack.java` | Carries one detached TrackEntry's numeric, boolean, and text properties across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaCuePoint.java` | Carries one CuePoint and its detached CueTrackPositions array across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaCueTrackPosition.java` | Carries one detached cue track position and its reference-time array across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaSeekHeadEntry.java` | Carries one SeekHead target ID and relative/absolute positions across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaEbmlElement.java` | Carries one detached EBML descriptor, VINT header lengths, unknown-size state, and eligibility for a separately bounded binary payload read across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaEbmlSnapshot.java` | Carries the completeness flag and bounded EBML descriptor array across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeFormatInfo.java` | Transports detected format, MIME type, independently reported format and session capability names, and present tag types from JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeTagSnapshot.java` | Transports common textual property keys, multivalue rows, and unsupported metadata as a detached snapshot. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeIoMetrics.java` | Transports measured per-session stream, container, decompression, and artwork-transfer counters. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeArtworkInfo.java` | Transports detached embedded-picture metadata and byte counts from JNI without exposing native TagLib objects. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeArtwork.java` | Transports one embedded picture's detached byte array and normalized metadata from JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeWriteResult.java` | Transports the common properties that TagLib's active format implementation could not apply. |

## Native C++ Layer

| File | Responsibility |
|---|---|
| `lib/src/main/cpp/CMakeLists.txt` | Configures the Android native library, retrieves the exact TagLib `v2.3.2` source revision, applies the checked ID3v2 decompression patch, short-file ID3v1 seek guard, container structure budget patches, Ogg page traversal patch, deferred Matroska attachment accessors, bounded Matroska track/cue/SeekHead/EBML inspection, and EBML VINT/range/binary-read safety patches, adds native compression/container budget implementations plus APE, ASF, AIFF, WAVE, DSF, DSDIFF, Matroska, WavPack, Shorten, and MP4 format adapters, exposes upstream headers, and builds TagLib statically with C++ exceptions enabled. |
| `lib/src/main/cpp/common/checked_fd_io_stream.h` | Declares the checked POSIX descriptor-backed `IOStream`, configurable per-session scan budgets, measured resource-limit failures, and per-session I/O counters. |
| `lib/src/main/cpp/common/checked_fd_io_stream.cpp` | Implements positional reads/writes, checked seeking and truncation, sticky I/O errors, single-read and cumulative scan budgets with measured failures, source-length-bounded allocation, and I/O counters. |
| `lib/src/main/cpp/common/taglib_android_compression_budget.h` | Declares session-owned ID3v2 decompression budget state, a reference-based thread-local RAII scope, measured counters, and strict frame expansion. |
| `lib/src/main/cpp/common/taglib_android_compression_budget.cpp` | Implements bounded zlib expansion, session-cumulative per-frame and total input/output limits, integer expansion-ratio checks, measured failures, and strict stream validation. |
| `lib/src/main/cpp/common/taglib_android_container_budget.h` | Declares session-owned container structure state (depth, per-level and total elements), measured failures, and a reference-based RAII scope. |
| `lib/src/main/cpp/common/taglib_android_container_budget.cpp` | Implements cumulative session container counters, sticky measured limit failures, and admission hooks consulted by patched TagLib parsers. |
| `lib/src/main/cpp/apply_taglib_container_patch.cmake` | Applies the fail-closed container structure budget patches to the fetched TagLib 2.3.2 container parsers; aborts the build if upstream code differs. |
| `lib/src/main/cpp/apply_taglib_scan_patch.cmake` | Applies the fail-closed Ogg page traversal budget patch to the fetched TagLib 2.3.2 page indexer; aborts the build if upstream code differs. |
| `lib/src/main/cpp/apply_taglib_compression_patch.cmake` | Applies an idempotent, fail-closed source patch to the pinned TagLib 2.3.2 ID3v2 frame parser so decompression uses exact frame payload boundaries and the session budget. |
| `lib/src/main/cpp/apply_taglib_tagutils_patch.cmake` | Applies a fail-closed patch to TagLib 2.3.2 `Utils::findID3v1()` so files shorter than 128 bytes do not trigger an invalid negative seek before their format parser runs. |
| `lib/src/main/cpp/native_bridge.cpp` | Contains only the minimal JNI library load/registration entry point; operation-specific JNI functions live under `jni/`, session lifecycle lives under `session/`, TagLib conversions live under `transport/`, and format implementations live under `formats/`. |
| `lib/src/main/cpp/formats/ape/ape_items.h` | Declares conversion between TagLib APE items and detached native DTO records. |
| `lib/src/main/cpp/formats/asf/asf_attributes.h` | Declares conversion between TagLib ASF attributes/pictures and detached native DTO records. |
| `lib/src/main/cpp/formats/asf/asf_attributes.cpp` | Converts all seven recognized ASF attribute types, including valid WM/Picture values, without retaining TagLib object references. |
| `lib/src/main/cpp/formats/ape/ape_items.cpp` | Converts APE text, binary, locator, and reserved item values without retaining TagLib object references. |
| `lib/src/main/cpp/operations/ape_item_operations.cpp` | Implements APE item enumeration, lookup, mutation, removal, footer snapshots, read-only enforcement, and resource-budget checks on `NativeSession`. |
| `lib/src/main/cpp/operations/ape_file_operations.cpp` | Reads APE::File source tag-presence flags and detached APE::Properties values for Monkey's Audio sessions. |
| `lib/src/main/cpp/operations/wavpack_properties_operations.cpp` | Reads detached WavPack version, bit depth, lossless/DSD mode, and sample-frame properties from the public `WavPack::Properties` API. |
| `lib/src/main/cpp/operations/wav_properties_operations.cpp` | Reads the public WAVE format ID, bit depth, and sample-frame count into a detached session record. |
| `lib/src/main/cpp/session/parser_factory.cpp` | Admits the supported formats, passes the common AudioProperties read-style request to stream parser constructors, and keeps Matroska on its independent scan/read-style path. |
| `lib/src/main/cpp/operations/matroska_properties_operations.cpp` | Reads document type/version, codec identifier, Segment title, and bit depth into a detached record under existing text and metadata budgets. |
| `lib/src/main/cpp/jni/matroska_properties_jni.cpp` | Transports the detached Matroska properties record through a bounded JNI constructor. |
| `lib/src/main/cpp/operations/matroska_chapter_operations.cpp` | Reads direct Matroska chapter editions and performs guarded in-session chapter collection replacement using TagLib's public Chapter APIs and configured resource budgets. |
| `lib/src/main/cpp/jni/matroska_chapters_jni.cpp` | Transports nested edition/chapter/display DTO arrays through JNI with bounded counts, strings, and raw 64-bit UID preservation. |
| `lib/src/main/cpp/operations/matroska_attachment_operations.cpp` | Enumerates metadata-only attachment snapshots, validates independent count/byte/text budgets, reads one selected deferred payload, and performs guarded add/replace/remove operations. |
| `lib/src/main/cpp/operations/matroska_inspection_operations.cpp` | Converts validated TagLib track, cue, SeekHead, and Segment EBML snapshots into detached records and enforces per-element/cumulative binary payload read budgets. |
| `lib/src/main/cpp/jni/matroska_inspection_jni.cpp` | Transports per-track, CuePoint, SeekHead, and EBML element snapshots through bounded detached JNI DTOs. |
| `lib/src/main/cpp/apply_taglib_matroska_inspection_patch.cmake` | Applies a fail-closed, idempotent configure-time patch to the pinned TagLib 2.3.2 Matroska parser to decode all TrackEntry fields and capture bounded structural/scalar EBML, cue, and SeekHead snapshots; binary payloads are never copied and the supplied source archive remains untouched. |
| `lib/src/main/cpp/apply_taglib_matroska_ebml_safety_patch.cmake` | Hardens TagLib 2.3.2 EBML VINT decoding, element size/range checks, typed payload allocation limits, malformed-child handling, SeekHead offsets, and selected binary payload reads. |
| `lib/src/main/cpp/jni/matroska_attachments_jni.cpp` | Transports metadata-only attachment DTOs and one bounded binary payload per extraction request. |
| `lib/src/main/cpp/apply_taglib_matroska_attachment_patch.cmake` | Applies a fail-closed configure-time patch to TagLib 2.3.2 for metadata-only deferred attachment enumeration, bounded selected-payload reads, and empty Attachments/Chapters element detection; the supplied source archive remains untouched. |
| `lib/src/main/cpp/operations/shorten_properties_operations.cpp` | Reads validated Shorten version, file-type code, bit depth, and unsigned sample-frame properties from the public `Shorten::Properties` API. |
| `lib/src/main/cpp/operations/asf_attribute_operations.cpp` | Implements bounded ASF attribute enumeration, exact-name lookup, multivalue replacement/append/removal, verification, and resource-budget enforcement. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines detached native APE item, footer, APE-file presence, Monkey's Audio, Musepack, TrueAudio, WavPack, Shorten, Matroska property, chapter, attachment and inspection records, ASF attribute, AIFF/WAVE, DSF and DSDIFF audio-properties, DSDIFF and RIFF chunk records, and WAV broadcast presence transported through JNI. |
| `lib/src/main/cpp/session/native_session.h` | Declares APE item, footer, source-presence, Monkey's Audio, Musepack, TrueAudio, WavPack, Shorten, Matroska properties, attachment and track/cue/SeekHead/EBML snapshot access, attachment budgets, independent Matroska and common AudioProperties read-style state, safe no-op save semantics, ASF attribute, AIFF/WAVE, DSF and DSDIFF audio-properties, DSDIFF and RIFF chunk operations, WAV broadcast, and tracker metadata mutation guards for derived tracker-name values. |
| `lib/src/main/cpp/jni/ape_items_jni.cpp` | Implements bounded JNI snapshots and mutations for APE items and footer information. |
| `lib/src/main/cpp/jni/ape_file_jni.cpp` | Transports Monkey's Audio source tag-presence and technical-property snapshots through JNI. |
| `lib/src/main/cpp/jni/wav_properties_jni.cpp` | Transports the detached WAVE technical-properties record through its package-private Java DTO. |
| `lib/src/main/cpp/jni/wavpack_properties_jni.cpp` | Transports WavPack-specific technical properties through the detached JNI DTO. |
| `lib/src/main/cpp/jni/shorten_properties_jni.cpp` | Transports Shorten-specific technical properties through the detached JNI DTO. |
| `lib/src/main/cpp/jni/asf_attributes_jni.cpp` | Transports bounded ASF attribute snapshots and mutations through detached JNI DTOs and byte-array copies. |
| `lib/src/main/cpp/formats/mp4/mp4_item_factory.h` | Declares the custom MP4 ItemFactory used by the MP4 parser to preserve uninterpretable `ilst` item payloads and expose stable handler names. |
| `lib/src/main/cpp/formats/mp4/mp4_item_factory.cpp` | Adapts TagLib MP4 item parsing/rendering, preserves raw bytes for unrecognized four-character items and malformed free-form items, and retains TagLib's canonical property-key normalization. |
| `lib/src/main/cpp/formats/mp4/mp4_items.h` | Declares conversion between TagLib MP4 items and detached native DTO records. |
| `lib/src/main/cpp/formats/mp4/mp4_items.cpp` | Converts every supported `MP4::Item` value type, including binary, cover-art, STEM, and opaque payloads, without retaining TagLib object references. |
| `lib/src/main/cpp/operations/mp4_item_operations.cpp` | Implements MP4 item enumeration, lookup, handler inspection, mutation, removal, and metadata/artwork/container budget enforcement on `NativeSession`. |
| `lib/src/main/cpp/jni/mp4_items_jni.cpp` | Implements JNI snapshots and mutations for MP4 items with bounded array transport and detached Java DTOs. |
| `lib/src/main/cpp/formats/mp4/mp4_chapters.h` | Declares bounded Nero/QuickTime chapter parsing, mutation, safe removal, and derived-duration conversion. |
| `lib/src/main/cpp/formats/mp4/mp4_chapters.cpp` | Validates Nero atoms and QuickTime chapter tracks/sample tables, derives durations, enforces limits, and delegates mutations to TagLib MP4 chapter holders. |
| `lib/src/main/cpp/operations/mp4_chapter_operations.cpp` | Implements MP4 chapter snapshots, per-system Working Copy overlays, staged mutations, and failure handling. |
| `lib/src/main/cpp/jni/mp4_chapters_jni.cpp` | Implements bounded JNI chapter snapshot, replacement, and removal transport. |
| `lib/src/main/cpp/formats/mp4/mp4_atoms.h` | Declares the bounded MP4 box scanner, scan limits, payload reader, and structural failure type. |
| `lib/src/main/cpp/operations/mp4_properties_operations.cpp` | Exposes detached `MP4::Properties` snapshots and `hasMP4Tag()`, and validates MP4 atom structure before stripping the `meta`/`ilst` and standalone `stem` structures. |
| `lib/src/main/cpp/jni/mp4_properties_jni.cpp` | Transports MP4-specific audio properties and live MP4 tag presence through detached JNI values. |
| `lib/src/main/cpp/formats/mp4/mp4_atoms.cpp` | Scans ISO BMFF atom headers and recognized container hierarchy through `CheckedFdIOStream`, validates offsets/sizes/prefixes, and performs separately bounded leaf-payload reads. |
| `lib/src/main/cpp/operations/mp4_atom_operations.cpp` | Implements read-only atom snapshots, session-generation tokens, Working Copy invalidation, and payload-read validation on `NativeSession`. |
| `lib/src/main/cpp/jni/mp4_atoms_jni.cpp` | Transports atom hierarchy records and bounded leaf payloads through JNI. |

## Architecture Documentation

| File | Responsibility |
|---|---|
| `docs/architecture/FILES.md` | Maintains this source-of-truth inventory of project files and their responsibilities. |
| `docs/architecture/PHASE-4.8.4-ARTWORK-RESOURCE-LIMITS.md` | Records artwork byte/count/text budgets, write validation semantics, JNI copy reductions, TagLib parser allocation boundaries, and preserved duplicate/unknown artwork behavior. |
| `docs/architecture/PHASE-4.11.1-MP4-TAG-ITEMS.md` | Records the public typed MP4 item contract, custom ItemFactory behavior, unknown-item preservation semantics, validation budgets, and phase boundaries. |
| `docs/architecture/TAGLIB-2.3.2-PUBLIC-API-INVENTORY.md` | Records the installed public headers, public class/struct and enum declarations, member signatures, CMake feature gates, upstream implementation evidence, current Kotlin/JNI/native coverage, Android exposure decisions, safety constraints, and roadmap traceability for TagLib 2.3.2. |
| `docs/architecture/TAGLIB-2.3.2-FORMAT-CAPABILITY-MATRIX.md` | Audits the 22 roadmap format families and 14 metadata/audio operations across TagLib 2.3.2, the native C++/JNI binding, and the public Kotlin API; records parser admission, format-specific limitations, unsupported structures, and implementation gaps for later roadmap phases. |
| `docs/architecture/PHASE-4.4.5-MIGRATION.md` | Records constructor compatibility, the new grouped resource policies, nullable measured error values, and internal metrics changes introduced in phase 4.4.5. |
| `docs/architecture/PHASE-4.5.7-RECOVERY-CONCURRENCY.md` | Documents session failure states, in-process destination coordination, source-version checks, orphan recovery, lock ordering, and the limits of descriptor-based identity. |
| `docs/architecture/PHASE-4.5.7-C-CONTENT-URI-HARDENING.md` | Documents FAST/VERIFIED content URI publication, pre-publication Working Copy hashing, read-back verification outcomes, provider limitations, and failure semantics. |
| `docs/architecture/PHASE-4.4.6-TESTING.md` | Documents the deterministic adversarial corpus, session-budget regression checks, fault-injecting stream, host sanitizers, bounded fuzzing, and validation boundaries for phase 4.4.6. |

## Implemented Native Parser Path

Context-backed sessions construct the concrete TagLib parser over the private Working Copy using a writable `CheckedFdIOStream`. The original descriptor is retained separately, opened read-only, and used for source identity checks. Sessions opened without Context continue to construct a read-only parser over the original source. Phase 4.5.4 exposes common metadata mutation over the in-memory TagLib tag. Phase 4.5.5 calls the concrete format parser's `TagLib::File::save()` on the Working Copy, preflights known FLAC/Ogg FLAC block-loss conditions, synchronizes it, constructs a fresh parser over the saved bytes, and verifies parser validity and audio properties before allowing publication. Local `File`/path sessions retain a parent-directory descriptor; publication copies the saved Working Copy to an exclusive same-directory temporary file, applies the original permission bits, fsyncs the temporary file, rechecks the destination identity, and commits with `renameat()`. The native source descriptor/baseline is rebound to the published inode. A directory-fsync failure after rename is reported as visible publication with unconfirmed durability.

The native parser path currently supports parser admission for these concrete TagLib 2.3.2 formats:

- MPEG audio.
- Native FLAC.
- Ogg Opus.
- Ogg Vorbis.
- Ogg FLAC.
- Ogg Speex.
- MP4/M4A.
- APE.
- Musepack (MPC).
- ASF.
- RIFF/WAV.
- AIFF.
- DSF.
- Shorten.
- TrueAudio (TTA).
- WavPack.

Detection uses the concrete parsers' `isSupported(IOStream*)` checks and constructs the matching parser directly. The admission sequence resets the stream before each detector, checks sticky stream errors after detection, validates `isOpen()` and `isValid()`, and requires a non-null audio-properties object before publishing a session. It does not use `FileRef` as the sole format or validity check.

Matroska is admitted through `Matroska::File::isSupported()` and uses a session-selected `AudioProperties::ReadStyle`; the default FAST style bounds the initial scan. Phase 4.16.1 exposes public Matroska document and audio-property fields; phase 4.16.2 adds common PropertyMap access and bounded flat direct-child SimpleTag snapshots/mutations; phase 4.16.3 adds direct chapter edition/chapter/display snapshots and guarded replacement; phase 4.16.4 adds metadata-only attachment snapshots, bounded selected-payload reads, guarded attachment create/replace/remove for eligible sources, and read-only artwork extraction for image MIME attachments. Existing source Attachments remain read-only for mutation. Segment/Info internals, nested SimpleTag/ChapterAtom hierarchies, chapter references/processes, track/Cues/SeekHead enumeration, and arbitrary EBML elements remain unavailable through TagLib 2.3.2's public API. DSDIFF and MOD/IT/S3M/XM remain admitted only after bounded signature/structure probes; DSDIFF metadata and read-only chunk inspection are implemented in phase 4.15.2, tracker common metadata in phase 4.15.3, and format-specific MOD/IT/S3M/XM property snapshots in phase 4.15.4; pattern, instrument, sample, and effect structures remain outside the current binding.

A native session owns a duplicated descriptor through `CheckedFdIOStream`; TagLib's `File` object borrows that stream and is destroyed first. Opaque handles are resolved through a mutex-protected registry into `shared_ptr` session state. A per-session mutex serializes parser access and close. The registry removes handles before physical destruction, while outstanding operations retain safe shared ownership.

The public Kotlin session exposes technical properties, detected format/capabilities, common textual property snapshots and mutation, explicit unsupported-data removal, ordered embedded-picture metadata, and indexed detached picture-byte snapshots. Returned collections are detached immutable snapshots. Native I/O counters are available internally for regression tests and diagnostics.

## Metadata Mutation (Phase 4.5.4)

`TagSession` implements the public `AudioTag` contract. `setProperties()`
converts the complete caller-supplied map to TagLib's UTF-8 `PropertyMap`,
preserving value lists and returning TagLib's unhandled map through
`TagWriteResult`. Kotlin and JNI independently reject malformed UTF-16,
embedded NUL characters, empty keys, case-insensitive duplicate keys, and
inputs that exceed the session's text-field, aggregate metadata, or field-count
budgets. JNI converts Java strings through UTF-16 code units rather than
modified UTF-8.

Mutations require a writable Context-backed Working Copy. Sessions opened
without Context are rejected as read-only. Shorten is explicitly excluded
because TagLib 2.3.2 implements its tag as a non-writable stub.
`COMMON_TAG_WRITE` is advertised only when the current session has a writable
stream, exposes a common tag, and the detected format is not Shorten.

`removeUnsupportedProperties()` accepts only identifiers present in the
current `PropertyMap.unsupportedData()` snapshot, then verifies that TagLib
actually removed the requested identifiers. `setProperties()` does not
implicitly remove unsupported metadata. Both operations mutate the in-memory
TagLib tag associated with the Working Copy. Phase 4.5.5 adds explicit
`save()` to persist and reparse the Working Copy, followed by a separate
`publish()` operation for local File/path destinations.

## Resource Policy Status

`OpenOptions` captures one immutable policy per native session. `ResourceLimits` retains the original source, read, text, and artwork fields and appends three validated value objects: `ContainerLimits`, `CompressionLimits`, and `ScanLimits`; phase 4.8.4 adds MIME and description byte ceilings after those groups. Kotlin validates every field and cross-field relationship; JNI independently validates the artwork primitive limits and reads the grouped DTO before signed-to-unsigned conversion.

`SAFE_DEFAULTS` preserves the native defaults introduced by phases 4.4.2–4.4.4. `RELAXED` raises the limits without disabling any budget. Container and compression counters are owned by `NativeSession`; their thread-local RAII scopes only install a pointer to the owning state for each parser operation. Counters are cumulative for the entire session, the first failure is sticky, and nested scopes restore the previous pointer.

The existing source-size, single-read, metadata/text, and artwork checks remain active. Scan limits are passed to `CheckedFdIOStream` and apply over the session lifetime. Container and compression scopes cover parser construction and the later audio-property, format-info, common-tag, and artwork paths that can trigger lazy parsing. Resource-limit errors preserve the exhausted resource name and carry measured actual/maximum values where available; the internal `-1` sentinel maps to Kotlin `null` when a value was not measured.

Internal metrics report stream bytes/read/seek calls, container elements and maximum depth, decompression operations and compressed/expanded byte totals, and artwork extractions/bytes transferred. These counters describe observed work only; they do not represent or bound TagLib's total heap usage. Metadata/text and artwork snapshot checks still occur after TagLib has parsed or materialized those structures, so they do not retroactively prevent all internal TagLib allocations. Numeric defaults remain provisional until phase 4.4.6 validates them against representative real and adversarial corpora.

The bridge continues to accept seekable regular-file descriptors. Non-regular and non-seekable sources are rejected rather than passed to a parser that requires random access.

## Compressed Metadata Budgets (Phase 4.4.2)

The current implementation hardens the only zlib decompression path found in the pinned TagLib 2.3.2 C++ sources: compressed ID3v2 frames in `taglib/mpeg/id3v2/id3v2frame.cpp`.

The CMake configuration applies an idempotent, fail-closed patch to the fetched `v2.3.2` source. The patch:
- Captures the compressed frame's declared payload size separately from its data-length indicator.
- Restricts the compressed input slice to the current frame payload instead of passing the remaining ID3v2 tag bytes to zlib.
- Routes decompression through the TagLib-Android budget helper.
- Rejects a frame whose declared compressed payload is not fully available.

The helper performs strict zlib expansion and enforces configurable provisional limits of 64 MiB per compressed input, 64 MiB per expanded frame, a 64:1 expansion ratio, 64 MiB cumulative compressed input, 64 MiB cumulative expanded output, and 50,000 decompression operations per session. The thread-local pointer is installed by a reference-based RAII scope, while cumulative counters are owned by the native session and survive later metadata and artwork operations. Concurrent sessions do not share counters. Resource-limit failures become `RESOURCE_LIMIT`; malformed or incomplete compressed streams become `PARSER_INCOMPLETE`.

These limits currently apply to ID3v2 compressed frames wherever TagLib uses its ID3v2 frame parser, including supported containers that expose ID3v2 tags. They do not claim to bound the initial allocation of the complete ID3v2 tag read by TagLib. The grouped compression limits are configurable through `OpenOptions`; internal metrics report decompression operations, compressed payload bytes handed to zlib, and actual expanded output bytes. Adversarial corpus tests remain assigned to phase 4.4.6.

## Scan and Traversal Budgets (Phase 4.4.4)

`CheckedFdIOStream` enforces cumulative traversal budgets for the whole session
lifetime, not only while a parser is being constructed:

- `maxScanBytes`: total bytes returned by `readBlock()`.
- `maxScanReadOperations`: accepted `readBlock()` calls.
- `maxScanSeekOperations`: accepted `seek()` calls.

The `SAFE_DEFAULTS` values are 1 GiB, 1,000,000 read operations, and 1,000,000 seek
operations; `RELAXED` raises these to 4 GiB and 4,000,000 operations. TagLib's `File::find()` and `File::rfind()` traverse a source in 1 KiB
blocks, so the operation ceilings are deliberately far above the byte ceiling
divided by 1 KiB. A read that would exhaust the byte budget is rejected before its
`ByteVector` is allocated, so an exhausted policy is never reported as a truncated
source or as EOF.

Budget rejection is sticky, survives `clear()`, and records the exhausted budget
name. `throwStreamFailure()` maps it to `RESOURCE_LIMIT` with that name
(`maxScanBytes`, `maxScanReadOperations`, `maxScanSeekOperations`, or the existing
`maxSingleReadBytes`). Internal working-copy transfer reads performed by
`insert()`/`removeBlock()` are not traversal and are not counted; the write path
belongs to phase 4.5.

The CMake configuration applies one additional fail-closed patch to
`taglib/ogg/oggfile.cpp`. Ogg page indexing was the only admitted traversal that
retained one heap object per traversed element without an upstream element
ceiling. Each indexed page is counted against the session container budget
(`containerBudgetCountTotal()` and `containerBudgetCheckLevel()`), so a multiplexed
or hostile stream cannot grow an unbounded page list during parser construction.
The same session-owned container state is installed around parser construction,
audio properties, format information, common metadata snapshots, and artwork
parsing. Counters are never reset between operations.

These values are configurable through `OpenOptions` and revalidated in JNI before conversion to native unsigned types. The stream retains cumulative counters and reports the actual attempted byte/operation value and configured maximum on exhaustion. Adversarial corpus and regression tests remain assigned to phase 4.4.6.

## Resource Budget Integration (Phase 4.4.5)

`ResourceLimits` appends three immutable groups: `ContainerLimits`, `CompressionLimits`, and `ScanLimits`. The existing source/text/artwork parameters retain their order and types; phase 4.8.4 appends `maxArtworkMimeBytes` and `maxArtworkDescriptionBytes` after those groups. `SAFE_DEFAULTS` preserve the native defaults from phases 4.4.2–4.4.4; `RELAXED` raises ceilings without disabling any control. Kotlin validates all groups and cross-field relationships, and JNI independently validates every primitive before narrowing it into native unsigned fields.

`NativeResourceBudgets` is the final `nativeOpen` argument. Its flat field order is container (depth, items per level, total items), compression (per-frame input, per-frame output, ratio, cumulative input, cumulative output, operations), then scan (bytes, read operations, seek operations). The container and compression state structs are moved into `NativeSession`; RAII scopes only install pointers to those states in thread-local hooks and restore the previous pointer on exit. Their counters and first failure remain sticky for the session. The scan counters remain in `CheckedFdIOStream` and use the same session lifetime.

Instrumented parser work includes open-time parser construction, audio properties, format information, common metadata snapshots, artwork enumeration, and indexed artwork extraction. A later operation cannot reset an exhausted budget. Artwork-transfer metrics count successful indexed byte-array extractions, not metadata-only artwork enumeration.

Resource-limit names are stable identifiers: `maxFileSizeBytes`, `maxSingleReadBytes`, `maxMetadataBytes`, `maxTextFieldBytes`, `maxTextFields`, `maxArtworkBytes`, `maxArtworkCount`, `maxTotalArtworkBytes`, `maxArtworkMimeBytes`, `maxArtworkDescriptionBytes`, `maxContainerDepth`, `maxContainerItemsPerLevel`, `maxTotalContainerItems`, `maxCompressedInputBytesPerFrame`, `maxExpandedBytesPerFrame`, `maxCompressionRatio`, `maxTotalCompressedInputBytes`, `maxTotalExpandedBytes`, `maxDecompressionOperations`, `maxScanBytes`, `maxScanReadOperations`, `maxScanSeekOperations`, and `nativeAllocation` / `nativeCompressionAllocation` where allocation failure has no reliable numeric measurement. `actualValue` and `maximumValue` are nullable in Kotlin; JNI uses `-1` only when a real measurement is unavailable.

Internal metrics include stream bytes/read/seek counters; container elements and maximum observed depth; decompression operations, compressed payload bytes handed to zlib, and actual expanded output bytes; and artwork count/bytes transferred. These are operation counters, not a measurement of TagLib's total heap usage: allocations internal to TagLib outside the instrumented stream and decompressor are not fully observable or bounded by these metrics.

`ResourceLimits` remains a Kotlin data class. Appending the three value objects and the phase 4.8.4 artwork text ceilings changes its generated `copy()` and `componentN()` signatures; this is accepted before the 1.0 API compatibility contract is frozen.



## Planned Structure and Remaining Work

Phases 4.5.6 and 4.5.7, including provider-specific `content://` publication, Working Copy orphan recovery, cross-session coordination, and advanced concurrency handling, are implemented. Phase 4.5.7-C Content URI Publication Hardening is also implemented; FAST/VERIFIED publication and read-back integrity outcomes are documented in `PHASE-4.5.7-C-CONTENT-URI-HARDENING.md`. The former phase 4.5.8 write regression and adversarial campaign is deferred to the comprehensive phase 4.19 validation campaign in the coverage roadmap.

The following areas remain planned or incomplete:

- Adversarial regression coverage for all resource-budget domains (phase 4.4.6); the policy plumbing and internal metrics integration are implemented in phase 4.4.5.
- Matroska chapters, attachments, tracks/cues/SeekHead, and EBML element adapters (phases 4.16.3–4.16.6); parser admission, detached audio properties, and flat SimpleTag/common-tag support are implemented in 4.16.1–4.16.2.
- Pattern, instrument, sample, and effect structure adapters for MOD, IT, S3M, and XM remain future work; format-specific property snapshots are implemented in phase 4.15.4 and common tracker metadata in phase 4.15.3.
- A stable diagnostic API for exposing resource-policy snapshots, if required by the public contract.
- Automated native regression fixtures for malformed files, source mutation, and every supported format.
- Fuzzing and sanitizer CI for the complete `CheckedFdIOStream → parser` path.
- Native stress tests for concurrent close/read, resource conflicts across sessions, and source changes.
- Integration tests against real Android `ParcelFileDescriptor` sources and all four target ABIs.

TagLib 2.3.2 is retrieved from the exact upstream commit `deadc2990767dfbda0701e0ab35fdeea653db08f` during the native build. This commit corresponds to the TagLib 2.3.2 source used for this project; its source is not vendored or modified by TagLib-Android. The project selects the MPL-1.1 option from TagLib's dual license.

The native build targets `arm64-v8a`, `armeabi-v7a`, `x86_64`, and `x86`. ELF segment alignment is forced to 16 KiB for the 64-bit ABIs and 4 KiB for the 32-bit ABIs. Host C++/JNI compilation and smoke checks do not replace Android NDK builds or physical-device validation.

## Embedded Artwork API (Phase 4.4.1)

The public `TagSession.artwork()` method returns an ordered, detached list of
`ArtworkInfo` records. `TagSession.getArtwork(index)` returns one
`EmbeddedPicture` containing original image bytes and metadata. The byte array
is defensively copied when exposed to application code. No image decoding is
performed by TagLib-Android.

The native bridge uses TagLib 2.3.2's normalized `PICTURE` complex-property
interface. It enforces `maxArtworkCount`, `maxArtworkBytes`,
`maxTotalArtworkBytes`, `maxArtworkMimeBytes`, and
`maxArtworkDescriptionBytes` before accepting snapshots or writes. MIME type,
description, picture category, and dimensions are treated as untrusted metadata;
unknown picture categories preserve their original TagLib string in
`ArtworkInfo.nativeType`. Empty data is rejected for writes but existing empty
picture payloads remain inspectable. Duplicate records are not deduplicated.

These budgets constrain the artwork snapshot and JNI transfer. They do not
retroactively prevent all allocations performed inside TagLib while its parser
constructs the normalized complex-property list. The existing source-size and
single-read limits remain separate parser-side defenses. A hard pre-allocation
artwork ceiling would require upstream parser instrumentation or a maintained
TagLib patch and is not claimed by this phase.

## ID3v1 API (Phase 4.9.1)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v1/Id3v1TagInfo.kt` | Defines the detected ID3v1 version, raw genre byte, track number, default text encoding, and source/write field-width details. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v1/Id3v1Genres.kt` | Exposes TagLib's canonical ID3v1 genre table and case-sensitive name/index lookups without duplicating the upstream table. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes nullable ID3v1 details, raw genre-number reads/writes, and existing family-scoped create/strip/property operations. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagWriteTransaction.kt` | Performs ID3v1-specific validation during transaction preflight for family-scoped text mutations and includes raw genre-byte mutation in ordered transactions. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Validates Latin-1 representability, byte widths, numeric fields and canonical genre names before JNI; converts native ID3v1 details and genre table snapshots. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares detached ID3v1 info, raw genre-byte mutation, and canonical genre-table JNI operations. |
| `lib/src/main/cpp/native_bridge.cpp` | Uses TagLib's ID3v1 tag and genre APIs, repeats write validation natively, and preserves unknown raw genre bytes. |
| `docs/architecture/PHASE-4.9.1-ID3V1.md` | Documents ID3v1 version detection, write constraints, genre semantics, format coverage, and TagLib normalization behavior. |

## ID3v2 Tag API (Phase 4.9.2)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v2/Id3v2TagInfo.kt` | Defines the immutable ID3v2 header, size, padding, and ordered frame-identifier snapshot. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v2/Id3v2WriteVersion.kt` | Selects ID3v2.3 or ID3v2.4 for explicit versioned saves on supported formats. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes nullable ID3v2 structural snapshots and explicit versioned save while keeping publication separate. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Converts the detached ID3v2 snapshot and maps public write versions to native version values. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeId3v2Info.java` | Carries a detached ID3v2 structural snapshot across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares ID3v2 structural snapshot and versioned-save JNI operations. |
| `lib/src/main/cpp/native_bridge.cpp` | Reads TagLib ID3v2 header/frame details, derives safe padding, rejects known lossy structural states, and dispatches versioned saves only to formats with upstream overloads. |
| `lib/consumer-rules.pro` | Preserves the JNI ID3v2 structural snapshot DTO constructor and fields. |
| `docs/architecture/PHASE-4.9.2-ID3V2-TAG.md` | Documents ID3v2 structural inspection, version selection, parser limits, and save-preservation boundaries. |

## ID3v2 Frame API (Phase 4.9.3)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v2/Id3v2FrameInfo.kt` | Exposes immutable frame identity, index, payload/header sizes, header flags, and a defensive copy of TagLib-rendered frame bytes. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes ordered frame snapshots and binary add, indexed replace/remove, and remove-by-ID operations. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Enforces frame input limits and maps JNI frame DTOs into detached public snapshots. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeId3v2Frame.java` | Carries frame details and a defensive rendered-byte copy across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares ID3v2 frame snapshot and mutation JNI operations. |
| `lib/src/main/cpp/native_bridge.cpp` | Uses TagLib `FrameFactory`, `Frame::render`, and `Tag::frameList/addFrame/removeFrame/removeFrames` with per-session metadata budgets. |
| `lib/consumer-rules.pro` | Preserves the JNI ID3v2 frame DTO constructor and fields. |
| `docs/architecture/PHASE-4.9.3-ID3V2-FRAMES.md` | Documents generic frame operations, ordering, binary snapshot semantics, supported format scope, and limitations. |

## APE Tag and Item API (Phase 4.12.1)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeItem.kt` | Defines a detached APE item snapshot with its key, typed value, and read-only flag. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeItemValue.kt` | Defines immutable text, binary, locator, and reserved values with defensive byte ownership. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeTagInfo.kt` | Defines source-presence and footer-derived item-count/size details. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes APE item enumeration, case-insensitive lookup, footer information, item creation/replacement, and individual removal. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagWriteTransaction.kt` | Adds APE item creation/replacement/removal to ordered write transactions with Kotlin preflight validation. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Validates APE keys, UTF-8 text and binary budgets, and converts detached APE DTOs to public Kotlin models. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeApeItem.java` | Carries one typed APE item snapshot or mutation input across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeApeTagInfo.java` | Carries APE source/footer measurements across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares APE item snapshot, lookup, footer, mutation/removal, Monkey's Audio file-presence, and technical-property JNI operations. |
| `lib/src/main/cpp/formats/ape/ape_items.h` | Declares conversion between TagLib APE items and detached native DTO records. |
| `lib/src/main/cpp/formats/asf/asf_attributes.h` | Declares conversion between TagLib ASF attributes/pictures and detached native DTO records. |
| `lib/src/main/cpp/formats/asf/asf_attributes.cpp` | Converts all seven recognized ASF attribute types, including valid WM/Picture values, without retaining TagLib object references. |
| `lib/src/main/cpp/formats/ape/ape_items.cpp` | Converts APE text and opaque non-text values without retaining TagLib object references. |
| `lib/src/main/cpp/operations/ape_item_operations.cpp` | Implements APE enumeration, lookup, footer inspection, bounded mutation/removal, and read-only enforcement. |
| `lib/src/main/cpp/jni/ape_items_jni.cpp` | Implements JNI snapshots and mutations for typed APE items and footer information. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises APE item capabilities for MPEG, APE, MPC, and WavPack, Monkey's Audio file/property reads only for the APE parser, and format-specific technical-property reads for APE, ASF, AIFF, DSF, MPC, TTA, WavPack, and Shorten; Shorten exposes only its read-only tag stub and never advertises common-tag writes. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds the APE item conversion, operation, and JNI translation units to the native target. |
| `lib/consumer-rules.pro` | Preserves the APE item and footer DTO constructors and fields accessed by JNI. |
| `docs/architecture/PHASE-4.12.1-APE-TAG.md` | Documents the APE item API, footer/source semantics, write limitations, resource policy, and supported format scope. |

## APE File API (Phase 4.12.2)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeFileInfo.kt` | Defines original-source APE and ID3v1 presence for Monkey's Audio files. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeAudioProperties.kt` | Defines detached format-specific technical properties, preserving TagLib's zero defaults. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes APE file presence and technical properties only for Monkey's Audio sessions. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Converts detached APE file and audio-properties JNI records into public Kotlin models. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeApeFileInfo.java` | Carries original-source APE and ID3v1 presence across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeApeAudioProperties.java` | Carries Monkey's Audio technical measurements across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares APE file-presence and APE-specific audio-properties JNI operations. |
| `lib/src/main/cpp/operations/ape_file_operations.cpp` | Reads `APE::File` presence flags and `APE::Properties` measurements. |
| `lib/src/main/cpp/jni/ape_file_jni.cpp` | Constructs detached APE file and audio-properties JNI DTOs. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises APE file-info and APE audio-properties reads only for the Monkey's Audio parser. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds the APE file operation and JNI translation units. |
| `lib/consumer-rules.pro` | Preserves the APE file and audio-properties DTO constructors and fields accessed by JNI. |
| `docs/architecture/PHASE-4.12.2-APE-FILE.md` | Documents the APE file API, source-presence semantics, property defaults, and common save/strip integration. |

## ASF Tag and Attribute API (Phase 4.12.3)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/asf/AsfAttribute.kt` | Defines one detached ASF attribute value with exact name, language selector, stream selector, and typed value. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/asf/AsfAttributeValue.kt` | Defines text, defensive binary/GUID bytes, boolean, unsigned Word/DWord, raw-bit QWord, and parsed WM/Picture values. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes ASF attribute enumeration, exact-name lookup/presence, single and multivalue replacement, append, and whole-key removal. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagWriteTransaction.kt` | Adds ASF attribute replacement, append, and removal to ordered write transactions with Kotlin preflight validation. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Validates ASF UTF-8, selector ranges, typed values, picture metadata, and aggregate metadata/artwork budgets; converts detached ASF DTOs. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeAsfAttribute.java` | Carries one typed ASF attribute snapshot or mutation input across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares ASF attribute enumeration, exact-name lookup/presence, replacement, append, and removal JNI operations. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines the detached native ASF attribute record and typed-value discriminator. |
| `lib/src/main/cpp/formats/asf/asf_attributes.h` | Declares conversion between TagLib ASF attributes/pictures and native detached records. |
| `lib/src/main/cpp/formats/asf/asf_attributes.cpp` | Converts the seven recognized TagLib ASF types and valid `WM/Picture` payloads. |
| `lib/src/main/cpp/operations/asf_attribute_operations.cpp` | Implements exact-key reads and verified mutations with session, text, metadata, container, and artwork budgets. |
| `lib/src/main/cpp/jni/asf_attributes_jni.cpp` | Implements bounded JNI snapshots and multivalue mutation transport. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises ASF attribute reads for ASF sessions and attribute mutations only for writable ASF sessions. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds the ASF conversion, operation, and JNI translation units. |
| `lib/consumer-rules.pro` | Preserves the ASF attribute DTO constructor and fields accessed through JNI. |
| `docs/architecture/PHASE-4.12.3-ASF-TAG-AND-ATTRIBUTES.md` | Records the typed ASF attribute contract, multivalue semantics, picture integration, limits, and upstream preservation caveats. |

## ASF Audio Properties API (Phase 4.12.4)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/asf/AsfAudioProperties.kt` | Defines the detached ASF-specific audio-properties snapshot and the codec enum corresponding to TagLib 2.3.2. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes `asfAudioProperties` for ASF sessions while returning null for other formats or when TagLib has no properties object. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Converts the JNI snapshot, normalizes unavailable measurements and empty codec strings, and maps unknown codec ordinals to `UNKNOWN`. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeAsfAudioProperties.java` | Carries the immutable ASF technical-properties snapshot across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeAiffAudioProperties.java` | Carries the detached AIFF/AIFF-C technical-properties snapshot and raw compression identifier across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares ASF and AIFF-specific audio-properties read operations. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines the detached native ASF audio-properties record. |
| `lib/src/main/cpp/session/native_session.h` | Declares the session-scoped ASF audio-properties snapshot operation. |
| `lib/src/main/cpp/operations/asf_properties_operations.cpp` | Reads `ASF::Properties`, normalizes unsupported bit depth/codec values, bounds codec text, and verifies the checked stream. |
| `lib/src/main/cpp/operations/aiff_properties_operations.cpp` | Reads `RIFF::AIFF::Properties`, validates the fixed-width compression identifier and bounded compression name, detaches AIFF-specific values, and verifies the checked stream. |
| `lib/src/main/cpp/jni/asf_properties_jni.cpp` | Constructs the detached ASF audio-properties Java DTO. |
| `lib/src/main/cpp/jni/aiff_properties_jni.cpp` | Constructs the detached AIFF audio-properties Java DTO and copies the raw compression identifier into a JNI byte array. |
| `lib/src/main/cpp/operations/asf_attribute_operations.cpp` | Preflights complete ASF attribute snapshots and exact-name reads against aggregate metadata, text-field, container, and artwork budgets before copying values into native DTO collections. |
| `lib/src/main/cpp/jni/asf_attributes_jni.cpp` | Enforces cumulative metadata/artwork budgets and exact-name consistency while converting multivalue mutation inputs from Java. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises `ASF_AUDIO_PROPERTIES_READ` only for ASF at both format and session layers, including read-only sessions. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds the ASF technical-properties operation and JNI translation units. |
| `lib/consumer-rules.pro` | Preserves the ASF technical-properties DTO constructor and fields accessed by JNI. |
| `docs/architecture/PHASE-4.12.4-ASF-PROPERTIES.md` | Documents the ASF technical-properties model, codec mapping, capability, and resource-budget hardening. |
| `docs/architecture/PHASE-4.13.3-RIFF-CHUNKS.md` | Documents bounded WAV RIFF chunk enumeration and payload reads, the TagLib subclass adapter, offset/size semantics, and the read-only boundary. |

## WAV INFO API (Phase 4.13.1)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/riff/WavInfoField.kt` | Defines a detached RIFF INFO field with its exact four-byte ASCII identifier and TagLib-decoded UTF-8 text. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes WAV INFO field enumeration, exact-ID lookup, create/replace, and removal without routing through the generic property map. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagWriteTransaction.kt` | Adds ordered RIFF INFO field creation/replacement and removal with transaction preflight validation. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Validates four-byte INFO identifiers, Unicode text, field count, and aggregate metadata budgets; converts detached JNI fields. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeWavInfoField.java` | Carries one immutable RIFF INFO field across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares RIFF INFO enumeration, lookup, create/replace, and removal JNI operations. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines the detached native RIFF INFO field record. |
| `lib/src/main/cpp/session/native_session.h` | Declares session-scoped RIFF INFO snapshot and mutation operations. |
| `lib/src/main/cpp/formats/wav/wav_info_fields.h` / `.cpp` | Validates identifiers against TagLib's four-byte RIFF chunk-name rule and converts TagLib INFO text to UTF-8. |
| `lib/src/main/cpp/operations/wav_info_operations.cpp` | Implements bounded INFO enumeration/lookup and validated create/replace/removal with mutation postconditions. |
| `lib/src/main/cpp/jni/wav_info_jni.cpp` | Creates bounded detached JNI field snapshots and transports exact-ID reads and mutations. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises RIFF INFO reads for WAV and mutation capabilities only for writable sessions. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds the RIFF INFO conversion, operation, and JNI translation units. |
| `lib/consumer-rules.pro` | Preserves the RIFF INFO DTO constructor and fields accessed by JNI. |
| `docs/architecture/PHASE-4.13.1-WAV-INFO.md` | Documents the typed field API, INFO/ID3v2 separation, TagLib normalization behavior, resource budgets, and preservation limits. |

## WAV Broadcast and iXML API (Phase 4.13.2)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/riff/WavBroadcastInfo.kt` | Defines a detached snapshot of WAV BEXT and iXML chunk presence. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes BEXT as defensive raw bytes, iXML as TagLib-decoded UTF-8 text, and effective chunk presence including pending Working Copy mutations. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagWriteTransaction.kt` | Adds ordered complete-payload BEXT/iXML replacements and removals with preflight resource validation. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Validates metadata/text/chunk ceilings and transports absent versus present-empty values without collapsing them. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeWavBroadcastInfo.java` | Carries immutable BEXT/iXML presence flags across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares WAV broadcast-metadata presence, payload reads, and complete-payload mutations. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines the detached WAV broadcast-metadata presence record. |
| `lib/src/main/cpp/session/native_session.h` | Declares session operations and pending-presence overrides used before a successful save. |
| `lib/src/main/cpp/operations/wav_broadcast_operations.cpp` | Implements WAV-only BEXT/iXML payload access, validated mutation, and effective presence reporting. |
| `lib/src/main/cpp/jni/wav_broadcast_jni.cpp` | Transports broadcast presence, BEXT bytes, and iXML UTF-8 text between native code and Java. |
| `lib/src/main/cpp/operations/save_operations.cpp` | Validates existing BEXT/iXML payload sizes, rejects present-empty chunks that TagLib 2.3.2 would silently discard, and clears pending presence overrides only after successful save validation. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises WAV broadcast metadata reads for all WAV sessions and mutations only for writable sessions. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds the WAV broadcast operation and JNI translation units. |
| `lib/consumer-rules.pro` | Preserves the WAV broadcast presence DTO constructor and fields accessed by JNI. |
| `docs/architecture/PHASE-4.13.2-WAV-BROADCAST-METADATA.md` | Documents BEXT/iXML semantics, TagLib limitations, resource budgets, and save-time preservation guard. |


## WAV RIFF Chunk Inspection API (Phase 4.13.3)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/riff/RiffChunkInfo.kt` | Defines one detached RIFF chunk entry with its four-byte identifier, payload size, payload offset, padding, and conservative known-identifier flag. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/riff/RiffChunkSnapshot.kt` | Defines an immutable ordered snapshot of top-level WAV RIFF chunks. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes WAV-only chunk snapshots and individually bounded payload reads. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Validates detached chunk records and enforces container, metadata, and per-read budgets. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeRiffChunkInfo.java` / `NativeRiffChunkSnapshot.java` | Carry one chunk record and the complete detached chunk list across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares RIFF chunk snapshot and indexed payload-read JNI operations. |
| `lib/src/main/cpp/formats/wav/inspectable_wav_file.h` | Derives from `RIFF::WAV::File` and publishes only TagLib's protected read-only chunk accessors; no generic chunk mutator is exposed. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines the detached native RIFF chunk record. |
| `lib/src/main/cpp/session/parser_factory.cpp` | Constructs the WAV parser through the compatible inspection subclass while preserving the `RIFF::WAV::File` base type. |
| `lib/src/main/cpp/session/native_session.h` | Declares session-scoped RIFF chunk enumeration and bounded payload-read operations. |
| `lib/src/main/cpp/operations/riff_chunk_operations.cpp` | Validates chunk IDs, order, offsets, effective sizes, padding and payload limits; restores the TagLib stream position after each payload read. |
| `lib/src/main/cpp/jni/riff_chunk_jni.cpp` | Constructs bounded detached chunk DTOs and transports individual payloads as byte arrays. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises `RIFF_CHUNKS_READ` and `WAV_AUDIO_PROPERTIES_READ` only for WAV sessions. |
| `lib/src/main/cpp/session/native_session.cpp` | Exposes the configured single-read ceiling to format-specific operations, excludes non-persistent formats from writable-session detection, enables DSDIFF and tracker common metadata operations, and protects derived MOD/IT/S3M tracker-name values from mutation. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds the RIFF chunk operation and JNI translation units. |
| `lib/consumer-rules.pro` | Preserves the RIFF chunk DTO constructors and fields accessed by JNI. |
| `docs/architecture/PHASE-4.13.3-RIFF-CHUNKS.md` | Documents TagLib's protected API, actual offset and size semantics, resource behavior, RF64/BW64 limitations, and the lack of safe generic mutation. |

## AIFF API (Phase 4.13.4)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/riff/AiffAudioProperties.kt` | Exposes detached AIFF/AIFF-C bit depth, sample-frame count, AIFF-C flag, raw compression identifier, and TagLib-decoded compression name. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes AIFF-specific audio properties while reusing existing ID3v2 tag, frame, presence, versioned-save, and strip APIs. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Validates the detached AIFF DTO and converts its measurements and copied compression identifier into the public snapshot. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeAiffAudioProperties.java` | Carries the detached AIFF/AIFF-C technical-properties snapshot and raw compression identifier across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares the AIFF-specific audio-properties JNI operation. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines the detached native AIFF audio-properties record. |
| `lib/src/main/cpp/session/native_session.h` | Declares the AIFF audio-properties session operation. |
| `lib/src/main/cpp/operations/aiff_properties_operations.cpp` | Reads and validates TagLib AIFF properties, bounds compression-name transport, and verifies the checked stream. |
| `lib/src/main/cpp/jni/aiff_properties_jni.cpp` | Constructs the detached AIFF DTO and transports the compression identifier as a byte array. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises AIFF audio-properties reads and adds guarded AIFF ID3v2 stripping through TagLib frame removal. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds the AIFF properties operation and JNI translation units. |
| `lib/consumer-rules.pro` | Preserves the AIFF technical-properties DTO constructor and fields accessed by JNI. |
| `docs/architecture/PHASE-4.13.4-AIFF.md` | Documents the upstream API evidence, public contract, chunk-preservation limits, unsupported AIFF metadata surfaces, and verification boundary. |

TagLib 2.3.2 does not expose AIFF INFO, BEXT, or iXML accessors. Those WAV-specific APIs remain unavailable for AIFF. The phase does not add generic AIFF chunk traversal or mutation.

## WAVE technical properties (Phase 4.17.2)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/riff/WavAudioProperties.kt` | Exposes the raw WAVE format ID, optional positive bit depth, and unsigned sample-frame count widened to Kotlin `Long`. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes the WAVE-specific detached technical-properties snapshot for WAV sessions. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Validates the WAVE DTO and maps non-positive bit depth to null while preserving format ID and sample-frame zero. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeWavAudioProperties.java` | Carries WAVE format ID, bit depth, and sample-frame count across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares the package-private WAVE technical-properties JNI operation. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines the detached native WAVE technical-properties record. |
| `lib/src/main/cpp/session/native_session.h` | Declares the session-scoped WAVE properties operation. |
| `lib/src/main/cpp/operations/wav_properties_operations.cpp` | Reads public `RIFF::WAV::Properties` getters, validates parser type, and verifies the checked stream. |
| `lib/src/main/cpp/jni/wav_properties_jni.cpp` | Constructs and returns the detached WAVE JNI DTO. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises `WAV_AUDIO_PROPERTIES_READ` for WAV format and session capability sets. |
| `lib/src/main/cpp/CMakeLists.txt` | Registers the WAVE properties operation and JNI translation units. |
| `lib/consumer-rules.pro` | Preserves the WAVE technical-properties DTO constructor and fields accessed by JNI. |
| `docs/architecture/PHASE-4.17.2-FORMAT-AUDIO-PROPERTIES.md` | Records the per-format model/accessor audit and the WAVE property semantics. |

The WAVE format ID remains a raw integer because the registration namespace is extensible. Common duration, bitrate, sample rate, and channel count remain on `TagSession.audioProperties`.

## MPC API (Phase 4.14.2)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/MpcAudioProperties.kt` | Exposes Musepack stream version, frame/sample counts, and signed Q8.8 ReplayGain measurements. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes MPC-specific technical properties and reuses the generic APEv2/ID3v1 presence, create, snapshot, mutation, and strip operations. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Converts the detached MPC JNI record and maps an unavailable version/sample count to null. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMpcAudioProperties.java` | Carries the Musepack technical-properties snapshot across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares the MPC-specific audio-properties JNI operation. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines the detached native MPC properties record. |
| `lib/src/main/cpp/session/native_session.h` | Declares MPC-specific audio-properties extraction. |
| `lib/src/main/cpp/operations/mpc_properties_operations.cpp` | Reads `MPC::Properties` measurements and validates unsigned-to-signed sample-count conversion. |
| `lib/src/main/cpp/jni/mpc_properties_jni.cpp` | Constructs the detached MPC DTO using primitive JNI fields. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises `MPC_AUDIO_PROPERTIES_READ` at format and session levels; existing APEv2/ID3v1 family operations remain connected. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds the MPC technical-properties operation and JNI translation units. |
| `lib/consumer-rules.pro` | Preserves the MPC technical-properties DTO constructor and fields accessed by JNI. |
| `docs/architecture/PHASE-4.14.2-MPC.md` | Documents property semantics, APEv2/ID3v1 presence and mutation, parallel-tag preservation, and TagLib limitations. |

## TrueAudio API (Phase 4.14.3)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/TtaAudioProperties.kt` | Exposes the TTA header version and version-1 bit-depth/sample-frame measurements; returns null for fields TagLib does not parse. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes `ttaAudioProperties` and reuses the existing ID3v1/ID3v2 family, frame, presence, creation, mutation, and selective-strip APIs. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Converts the primitive TrueAudio JNI snapshot and maps unsupported values to null. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeTtaAudioProperties.java` | Carries the detached TrueAudio property values across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares the TrueAudio-specific audio-properties JNI operation. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines the detached native TrueAudio properties record. |
| `lib/src/main/cpp/session/native_session.h` | Declares the session-scoped TrueAudio properties operation. |
| `lib/src/main/cpp/operations/tta_properties_operations.cpp` | Reads `TrueAudio::Properties` and exposes only fields parsed by TagLib 2.3.2. |
| `lib/src/main/cpp/jni/tta_properties_jni.cpp` | Constructs the detached TrueAudio JNI DTO. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises `TTA_AUDIO_PROPERTIES_READ`; existing TrueAudio ID3v1/ID3v2 family operations remain connected. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds the TrueAudio properties operation and JNI translation units. |
| `lib/consumer-rules.pro` | Preserves the TrueAudio properties DTO constructor and fields accessed by JNI. |
| `docs/architecture/PHASE-4.14.3-TRUEAUDIO.md` | Documents the TrueAudio properties contract, reused tag operations, versioned-save restriction, and parser boundary. |

## Shorten API (Phase 4.14.5)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/ShortenAudioProperties.kt` | Exposes the parsed Shorten version, raw file-type code, bit depth, and unsigned sample-frame count as detached Kotlin values. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes Shorten-specific technical properties and the upstream read-only `SHORTEN_TAG` stub through generic tag snapshots; no Shorten mutation or strip operation is added. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Validates the Shorten sample-frame sentinel and converts the detached JNI DTO into the public model. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeShortenAudioProperties.java` | Carries the detached Shorten technical-properties snapshot across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares the Shorten-specific audio-properties JNI operation. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines the detached native Shorten audio-properties record. |
| `lib/src/main/cpp/session/native_session.h` | Declares the session-scoped Shorten audio-properties operation. |
| `lib/src/main/cpp/operations/shorten_properties_operations.cpp` | Reads Shorten properties only from a successfully parsed Shorten file and bounds the unsigned sample-frame conversion to JNI `jlong`. |
| `lib/src/main/cpp/jni/shorten_properties_jni.cpp` | Constructs and returns the detached Shorten DTO through primitive JNI fields. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises Shorten technical-property reads, exposes the empty `Shorten::Tag` only as an addressable stub snapshot, and excludes Shorten from writable-tag sessions. |
| `lib/src/main/cpp/session/native_session.cpp` | Prevents the non-persistent Shorten tag stub from causing writable-session capability reporting. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds the Shorten technical-properties operation and JNI translation units. |
| `lib/consumer-rules.pro` | Preserves the Shorten technical-properties DTO constructor and fields accessed by JNI. |
| `docs/architecture/PHASE-4.14.5-SHORTEN.md` | Documents the upstream read-only stub, property semantics, capability reporting, and unsupported save/mutation behavior. |

Shorten exposes no persisted tag family. `SHORTEN_TAG` is an addressable empty stub snapshot with `presentInSource = false`; source `presentTagTypes` and `strippableTagTypes` remain empty. Common and family-scoped mutations, tag creation, stripping, and saving remain rejected.

## DSDIFF and Tracker Parser Admission (Phase 4.15.1)

| File | Responsibility |
|---|---|
| `lib/src/main/cpp/session/parser_factory.cpp` | Orders native parser admission and performs bounded signature/structure probes for DSDIFF, IT, S3M, XM, and explicit-marker MOD files before constructing their TagLib parsers. |
| `lib/src/main/cpp/session/session_types.h` | Appends stable native format identifiers for DSDIFF, MOD, IT, S3M, and XM. |
| `lib/src/main/cpp/session/native_session.h` | Declares session state and access boundaries used by DSDIFF metadata/chunk operations and tracker common metadata. |
| `lib/src/main/cpp/session/native_session.cpp` | Implements writable tracker-session detection, common-tag access, and protection of derived MOD/IT/S3M tracker-name values; also owns DSDIFF session operations. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Registers DSDIFF DIIN/ID3v2 families and tracker `TRACKER_METADATA`, with the corresponding format/session capabilities and source-presence rules. |
| `lib/src/main/cpp/formats/id3/id3v2_tag.cpp` | Routes DSDIFF ID3v2 frame operations to the embedded DSDIFF tag; tracker modules do not advertise ID3v2. |
| `lib/src/main/cpp/operations/read_operations.cpp` | Exposes tracker `Mod::Tag` common properties through the generic metadata snapshot; tracker complex properties remain unsupported. |
| `lib/src/main/cpp/operations/complex_property_operations.cpp` | Scopes DSDIFF PICTURE reads/writes to embedded ID3v2 APIC frames; tracker artwork and complex metadata remain unsupported. |
| `lib/src/main/cpp/operations/save_operations.cpp` | Enables DSDIFF ID3v2.3/2.4 serialization and skips unsupported tracker artwork preflight while retaining the normal concrete tracker `File::save()` route. |
| `lib/src/main/cpp/jni/session_jni.cpp` | Propagates scan-budget exhaustion from probes and parser construction as a resource-limit failure. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioFormatInfo.kt` | Adds DSDIFF to the public format identity enum while retaining existing format ordinals and conservative capability reporting. |
| `docs/architecture/PHASE-4.15.1-PARSER-ADMISSION.md` | Records bounded admission, parser ordering, detection limits, and the deliberate metadata-capability boundary. |

After phase 4.15.2, DSDIFF exposes common metadata, DIIN/ID3v2 family operations, embedded ID3v2 artwork, DSDIFF properties, and bounded read-only chunk inspection. Phase 4.15.3 adds the shared `TRACKER_METADATA` family and limited common-property read/write operations to MOD, IT, S3M, and XM. Phase 4.15.4 adds detached format-specific property snapshots; pattern, instrument, sample, and effect structures remain outside the current binding.

## DSDIFF Metadata and Chunk Inspection (Phase 4.15.2)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/DsdiffAudioProperties.kt` | Exposes detached DSDIFF bit-depth and sample-count measurements. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/DsdiffChunkInfo.kt` | Models a root or immediate child chunk with flattened index, parent, payload offset/size, padding, known-ID, and container state. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/DsdiffChunkSnapshot.kt` | Provides immutable root and child chunk collections with count validation. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes DSDIFF properties, a depth-first chunk snapshot, indexed payload reads, and existing DIIN/ID3v2 family operations. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Validates DSDIFF DTO indexes, IDs, parent references, offsets, sizes, nesting, counts, and payload byte limits. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeDsdiffAudioProperties.java` | Carries detached DSDIFF technical properties across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeDsdiffChunkInfo.java` / `NativeDsdiffChunkSnapshot.java` | Carry individual DSDIFF chunk records and the complete detached snapshot across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares DSDIFF properties, chunk-snapshot, and indexed payload-read JNI operations. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines detached DSDIFF property and chunk records. |
| `lib/src/main/cpp/session/native_session.h` / `native_session.cpp` | Owns DSDIFF properties/chunk operations, DIIN/ID3v2 creation markers, and the session-level access boundary. |
| `lib/src/main/cpp/operations/dsdiff_properties_operations.cpp` | Reads bit depth and sample count from `DSDIFF::Properties`. |
| `lib/src/main/cpp/operations/dsdiff_chunk_operations.cpp` | Scans bounded root and immediate PROP/DIIN/DST child chunks, preserves the stream position, and reads opaque payloads under metadata/single-read/scan budgets. |
| `lib/src/main/cpp/jni/dsdiff_properties_jni.cpp` / `dsdiff_chunk_jni.cpp` | Transport DSDIFF properties, bounded chunk records, and payload bytes through JNI. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises DSDIFF capabilities and DIIN/ID3v2 family presence, availability, creation, and selective stripping. |
| `lib/src/main/cpp/formats/id3/id3v2_tag.cpp` | Routes generic ID3v2 structural/frame operations to the DSDIFF embedded tag. |
| `lib/src/main/cpp/operations/complex_property_operations.cpp` | Restricts DSDIFF artwork reads/writes to ID3v2 APIC frames, not DIIN. |
| `lib/src/main/cpp/operations/save_operations.cpp` | Routes explicit ID3v2.3/2.4 saves through `DSDIFF::File::save(tags, strip, version)`. |
| `lib/src/main/cpp/CMakeLists.txt` / `lib/consumer-rules.pro` | Register native translation units and preserve JNI DTO constructors/fields. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioFormatInfo.kt` | Adds the `DIIN` family and DSDIFF audio-property capability while retaining existing enum ordinals. |
| `docs/architecture/PHASE-4.15.2-DSDIFF.md` | Records the public API contract, DIIN limitations, chunk hierarchy and budgets, save/strip behavior, and mutation restrictions. |

TagLib 2.3.2 keeps its generic root/child chunk mutation helpers private. The public binding therefore exposes validated read-only snapshots and bounded payload reads, not arbitrary chunk replacement/removal. Family-level ID3v2/DIIN strip remains available through TagLib's public `DSDIFF::File::strip()` API.

## DSF API (Phase 4.14.1)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/DsfAudioProperties.kt` | Exposes detached DSF format version/ID, channel type, bit depth, sample count, and block size per channel. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes DSF-specific technical properties and reuses the existing ID3v2 creation, frame, versioned-save, and strip APIs. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Converts the primitive DSF JNI record and maps negative signed measurements to null while preserving zero. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeDsfAudioProperties.java` | Carries the detached DSF technical-properties snapshot across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMpcAudioProperties.java` | Carries detached Musepack-specific technical properties across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares the DSF-specific audio-properties JNI operation. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines the detached native DSF audio-properties record. |
| `lib/src/main/cpp/session/native_session.h` | Declares the DSF audio-properties operation and tracks explicit in-memory DSF ID3v2 creation plus persisted-frame state for safe empty-tag saves. |
| `lib/src/main/cpp/session/native_session.cpp` | Initializes the persisted DSF ID3v2-frame state from the parsed source tag. |
| `lib/src/main/cpp/operations/dsf_properties_operations.cpp` | Reads the six public `DSF::Properties` measurements and verifies the checked stream. |
| `lib/src/main/cpp/operations/mpc_properties_operations.cpp` | Reads the public `MPC::Properties` stream version, frame/sample counts, and ReplayGain measurements. |
| `lib/src/main/cpp/jni/dsf_properties_jni.cpp` | Constructs the detached DSF DTO using primitive JNI fields. |
| `lib/src/main/cpp/jni/mpc_properties_jni.cpp` | Constructs the detached Musepack DTO using primitive JNI fields. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises DSF properties and ID3v2 stripping, enables explicit empty-tag creation, and removes ID3v2 frames through TagLib ownership APIs. |
| `lib/src/main/cpp/formats/id3/id3v2_tag.cpp` | Makes an explicitly created empty DSF ID3v2 tag available to shared frame mutation operations. |
| `lib/src/main/cpp/operations/save_operations.cpp` | Allows safe empty-tag DSF removal through the existing versioned/default TagLib save paths, skips unsafe no-op empty-tag rewrites, and refreshes persisted-frame state after save. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds the DSF technical-properties operation and JNI translation units. |
| `lib/consumer-rules.pro` | Preserves the DSF technical-properties DTO constructor and fields accessed by JNI. |
| `docs/architecture/PHASE-4.14.1-DSF.md` | Documents TagLib API evidence, DSF properties, ID3v2 operations, source-presence ambiguity, file-size/metadata-offset updates, and preservation limitations. |

TagLib 2.3.2 has no DSF `hasID3v2Tag()` or dedicated strip method. A non-empty parsed frame list is the only reliable presence signal available through the public binding API. DSF's save implementation removes the metadata block when the tag is empty; the binding skips an empty-tag save when no source ID3v2 frames were detected to avoid truncating undeclared trailing bytes. Byte-exact preservation after a real metadata rewrite is not guaranteed.

## MP4 Tag and Item API (Phase 4.11.1)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4Item.kt` | Defines one detached MP4 item snapshot with its key, typed value, atom data type, and TagLib handler. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4ItemType.kt` | Defines MP4 item value types, stable TagLib ItemFactory handler identifiers, and MP4 cover-art encoding identifiers. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4ItemValue.kt` | Defines detached typed MP4 item values, including scalar/list values, binary payloads, cover-art entries, raw STEM bytes, and opaque unknown item bytes with defensive ownership. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes item-map snapshots, key lookup and handler inspection, and Working Copy create/replace/remove operations. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagWriteTransaction.kt` | Adds MP4 item creation/replacement/removal to ordered write transactions with preflight resource validation. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Validates item keys, native value ranges, text/binary sizes and artwork budgets, and converts detached MP4 DTOs to public Kotlin models. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMp4Item.java` | Carries one typed MP4 item snapshot or mutation input across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMp4CoverArt.java` | Carries one MP4 cover-art encoding and detached payload across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares MP4 item snapshot, lookup, handler, mutation and removal JNI operations. |
| `lib/src/main/cpp/formats/mp4/mp4_item_factory.h` | Declares the custom MP4 ItemFactory used by the MP4 parser to preserve uninterpretable item payloads and expose stable handler names. |
| `lib/src/main/cpp/formats/mp4/mp4_item_factory.cpp` | Adapts TagLib MP4 item parsing/rendering and preserves raw bytes for unrecognized four-character items and malformed free-form items. |
| `lib/src/main/cpp/formats/mp4/mp4_items.h` | Declares conversion between TagLib MP4 items and detached native DTO records. |
| `lib/src/main/cpp/formats/mp4/mp4_items.cpp` | Converts supported `MP4::Item` value types, including binary, cover-art, STEM, and opaque payloads, without retaining TagLib object references. |
| `lib/src/main/cpp/operations/mp4_item_operations.cpp` | Implements MP4 item enumeration, lookup, handler inspection, mutation, removal, and metadata/artwork/container budget enforcement on `NativeSession`. |
| `lib/src/main/cpp/jni/mp4_items_jni.cpp` | Implements JNI snapshots and mutations for MP4 items with bounded array transport and detached Java DTOs. |
| `lib/src/main/cpp/session/parser_factory.cpp` | Installs the project ItemFactory when constructing the TagLib MP4 parser. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises MP4 item, ASF attribute, and APE item capabilities only at the format and session layers where the operations are available; APE item capabilities are limited to MPEG, APE, MPC, and WavPack. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds APE item conversion/operation/JNI units and the MP4 factory, item conversion, operation and JNI translation units to the native target. |
| `lib/consumer-rules.pro` | Preserves the APE and MP4 item, footer, and cover-art DTO constructors and fields accessed from JNI. |
| `docs/architecture/PHASE-4.11.1-MP4-TAG-ITEMS.md` | Documents the typed item contract, factory behavior, preservation limits, budgets and boundaries to later MP4 phases. |

## MP4 Cover Art API (Phase 4.11.2)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4CoverArt.kt` | Defines a detached MP4 cover-art value with the native format enum, derived conventional MIME type, defensive image bytes, and byte count; empty existing payloads remain readable while write validation rejects them. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes ordered MP4 `covr` reads, complete collection replacement, append, indexed replacement/removal, and explicit removal of typed or opaque `covr` data. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagWriteTransaction.kt` | Adds MP4 cover-art collection and indexed mutations to ordered transactions with preflight artwork-budget validation and explicit not-applied outcomes for opaque records. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Reuses typed MP4 item transport and validates MP4 cover-art count, payload sizes, and aggregate metadata limits before JNI. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/artwork/ArtworkFormatDetails.kt` | Reports the MP4 `covr` native format enum, derived MIME limitation, and fields that the MP4 representation cannot store. |
| `lib/src/main/cpp/operations/complex_property_operations.cpp` | Prevents common `PICTURE` writes from overwriting an opaque/uninterpretable MP4 `covr`; explicit empty collection writes remain an intentional removal. |
| `docs/architecture/PHASE-4.11.2-MP4-COVER-ART.md` | Documents the MP4 `CoverArt` contract, ordered mutations, common artwork interoperability, opaque-data behavior, and resource limits. |

The specialized API reuses the phase 4.11.1 typed `CoverArtList` JNI transport. It does not add a second native ownership or JNI path for the same `MP4::CoverArt` values.

## MP4 Chapters API (Phase 4.11.3)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4Chapter.kt` | Defines the chapter-system selector, detached chapter entry and list-state models; chapter durations are derived read metadata and are ignored on writes. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes independent Nero/QuickTime chapter snapshots, selected-system replacement, and selected-system removal in the Working Copy. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagWriteTransaction.kt` | Adds selected-system chapter replacement/removal to ordered transactions with Kotlin preflight validation. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Validates UTF-8 title/time constraints, checks detached read snapshots against resource limits, and converts chapter DTOs to public models. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMp4ChapterList.java` | Carries chapter state, title array, start-time array, and duration array through JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares chapter-system snapshot, replacement, and removal JNI operations. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines detached native APE item/footer, chapter/list, and MP4 atom snapshot records without retaining TagLib objects. |
| `lib/src/main/cpp/session/native_session.h` | Declares MP4 property/strip operations, pending-strip state, chapter operations and per-system staged snapshots, and generation-bound atom hierarchy snapshots for Working Copy reads. |
| `lib/src/main/cpp/formats/mp4/mp4_chapters.h` | Declares bounded Nero/QuickTime parsing, staged mutation, safe removal, and duration derivation. |
| `lib/src/main/cpp/formats/mp4/mp4_chapters.cpp` | Validates `chpl`, `tref/chap`, QuickTime sample tables, chunk-offset updates, write ranges, and chapter resource budgets. |
| `lib/src/main/cpp/operations/mp4_chapter_operations.cpp` | Connects chapter parsing/staging to the native session and invalidates the write state after partial mutation failure. |
| `lib/src/main/cpp/jni/mp4_chapters_jni.cpp` | Implements bounded JNI chapter snapshots and title/start-time input transport. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises chapter read capability for MP4 and chapter mutation capabilities only for writable sessions. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds the MP4 chapter format, operation, and JNI translation units to the native target. |
| `lib/consumer-rules.pro` | Preserves the native chapter DTO constructor and fields accessed by JNI. |
| `docs/architecture/PHASE-4.11.3-MP4-CHAPTERS.md` | Records chapter model semantics, system-specific limits, safe removal rules, budgets, and phase boundaries. |
| `docs/architecture/PHASE-4.11.4-MP4-ATOMS.md` | Records the read-only atom snapshot contract, supported container parsing, payload restrictions, snapshot identity, and structural/resource failure behavior. |

## MP4 Properties and STEM (Phase 4.11.5)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4AudioProperties.kt` | Exposes MP4-specific technical properties, the codec classification, and the raw codec FourCC. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes `mp4AudioProperties`, live `hasMp4Tag()`, and the existing guarded `stripTag(MP4_ITEM_LIST)` operation. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Converts the MP4 audio-properties JNI DTO into nullable detached Kotlin measurements and exposes the live tag-presence query. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMp4AudioProperties.java` | Carries the MP4 audio-properties snapshot across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares MP4 properties and `hasMP4Tag()` JNI operations. |
| `lib/src/main/cpp/operations/mp4_properties_operations.cpp` | Reads `MP4::Properties` and performs bounded atom-tree preflight/postcondition checks for the TagLib MP4 strip operation. |
| `lib/src/main/cpp/jni/mp4_properties_jni.cpp` | Creates the detached MP4 properties DTO and returns live tag-presence state. |
| `lib/src/main/cpp/session/native_session.h` | Declares MP4 properties/presence operations and the persistent pending-strip state. |
| `lib/src/main/cpp/operations/save_operations.cpp` | Reapplies and verifies a pending MP4 strip after `MP4::File::save()` recreates the empty `ilst` atom. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises MP4 advanced-property reads and format-specific metadata removal only where the relevant session supports them. |
| `lib/consumer-rules.pro` | Preserves the JNI MP4 audio-properties DTO constructor and fields. |
| `docs/architecture/PHASE-4.11.5-MP4-PROPERTIES-STEM.md` | Documents the MP4 properties, opaque STEM transport, tag-presence semantics, guarded strip behavior, and full 4.11.x coverage. |

## Generic ComplexProperty API (Phase 4.7.2)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/ComplexProperty.kt` | Public typed `ComplexValue` hierarchy matching every TagLib 2.3.2 `Variant` type, with defensive binary copies, owned JNI transport bytes, and immutable nested collections. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes complex-property key enumeration, typed reads, and replacement writes while retaining session locking and Working Copy semantics. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Validates recursive values against existing text, metadata-byte, and container budgets and converts between public Kotlin values and JNI DTOs. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeComplexValue.java` | Immutable recursive JNI transport for scalar, string, binary, list, and map `Variant` values. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeComplexProperty.java` | Immutable JNI transport for one `VariantMap` record. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares native complex-property key, read, and write operations. |
| `lib/src/main/cpp/native_bridge.cpp` | Validates supported keys and recursively transports TagLib `Variant` values under existing resource limits; enforces artwork count and byte budgets before delegating writes to `File::setComplexProperties()`. |
| `docs/architecture/PHASE-4.7.2-COMPLEX-PROPERTY.md` | Documents the public API, exact Variant mapping, resource policy, write behavior, and scope boundary. |

## Native Adversarial Tests (Phase 4.4.6)

| File | Responsibility |
|---|---|
| `.github/workflows/native-fuzz.yml` | Runs the host native regression suite under ASan/UBSan and bounded libFuzzer campaigns for the five admitted parser families plus the fault-injecting stream; uploads generated crash reproducers as workflow artifacts. |
| `tests/native/CMakeLists.txt` | Builds the pinned TagLib 2.3.2 source with the production fail-closed patches, the production checked stream and budget helpers, deterministic regression runner, and optional Clang libFuzzer targets. |
| `tests/native/parser_test_support.h` | Declares format-specific parser test dispatch, measured parse results, and stream-budget regression entry points. |
| `tests/native/parser_test_support.cpp` | Feeds byte inputs through the production `CheckedFdIOStream` into MPEG/ID3v2, FLAC, Ogg Vorbis, MP4, and APE parsers; installs session budget scopes; and provides an in-memory short-read/error-injection stream plus boundary regressions. |
| `tests/native/regression_main.cpp` | Checks TagLib PropertyMap normalization and mutation semantics, runs the generated adversarial fixture corpus, validates stream error classification, and reports parser acceptance and measured I/O counters. |
| `tests/native/generate_corpus.py` | Generates deterministic malformed and 20,000-element stress fixtures for ID3v2, FLAC, Ogg, MP4, and APE, plus a separate compact fuzz-seed tree in the build directory. |
| `tests/native/fuzz/parser_fuzzer.cpp` | Provides five libFuzzer entry points that exercise the complete checked-stream-to-parser path with bounded input and scan budgets. |
| `tests/native/fuzz/stream_fault_fuzzer.cpp` | Fuzzes parser behavior with a test-only in-memory stream that injects short reads and early read failures. |
| `tests/native/README.md` | Documents corpus maintenance, sanitizer/fuzzing behavior, resource ceilings, local host invocation, and the limits of host validation. |


## Tag Families and TagUnion API (Phase 4.7.3)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioFormatInfo.kt` | Adds immutable available and selectively strippable tag-family sets while retaining the existing public constructor. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioTagSnapshot.kt` | Public detached immutable snapshot for one tag family, including properties, unsupported-data identifiers, complex keys, and source-presence state. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes family enumeration, presence, creation, selective stripping, and family-scoped common/complex property operations. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Converts family snapshots and validates family-scoped operations before JNI transport. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares JNI operations for family snapshots, presence, creation, stripping, and family-scoped property operations. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeFormatInfo.java` | Transports present, available, and selectively strippable tag-family identifiers. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeTagFamilySnapshot.java` | Immutable Java DTO for one concrete tag-family snapshot. |
| `lib/src/main/cpp/native_bridge.cpp` | Resolves concrete TagLib tag objects through format-specific accessors, performs family-scoped operations, and reports only verified selective-strip support. |
| `docs/architecture/PHASE-4.7.3-TAGS-AND-TAG-UNIONS.md` | Documents the public API, TagLib 2.3.2 family matrix, TagUnion behavior, mutation semantics, and limitations. |


## Typed ID3v2 frame API (Phase 4.9.4)

| File | Responsibility |
|---|---|
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v2/Id3v2TypedFrame.kt` | Public immutable semantic models for all TagLib 2.3.2 ID3v2 frame classes, including nested chapter/table-of-contents frames and opaque unknown frames. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/jni/Id3v2TypedFrameCodec.kt` | Decodes and encodes typed ID3v2.3/2.4 frame representations, including nested frames and version-aware text encodings, without another JNI transport layer. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes typed frame snapshots, typed append and indexed typed replacement while reusing the generic frame mutation safeguards from phase 4.9.3. |
| `docs/architecture/PHASE-4.9.4-TYPED-ID3V2-FRAMES.md` | Documents typed coverage, frame encoding rules, mutation behavior, resource budgets and preservation limitations. |

## Tracker Common Metadata (Phase 4.15.3)

| File | Responsibility |
|---|---|
| `lib/src/main/cpp/formats/tag_registry.cpp` | Registers the shared `TRACKER_METADATA` family for MOD, IT, S3M, and XM; reports source presence from persisted fields and advertises only common tag read/write capabilities. |
| `lib/src/main/cpp/session/native_session.cpp` / `native_session.h` | Enables writable tracker sessions, removes the admission-only read guard, and preserves/rejects mutation of the derived MOD/IT/S3M `TRACKERNAME` value. |
| `lib/src/main/cpp/operations/write_operations.cpp` | Routes generic common-property replacement, update, merge, and removal through the existing TagLib tracker property-map implementation while protecting derived tracker names. |
| `lib/src/main/cpp/operations/tag_operations.cpp` | Enables the intrinsic `TRACKER_METADATA` family snapshot and family-scoped property mutations; separate tag creation remains rejected. |
| `lib/src/main/cpp/operations/save_operations.cpp` | Uses the existing concrete MOD/IT/S3M/XM `File::save()` implementations and skips generic artwork preflight for formats without artwork support. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioTag.kt` | Documents that tracker `COMMENT` is a multiline mapping over instrument/sample names, not an independent free-form comment. |
| `docs/architecture/PHASE-4.15.3-TRACKER-COMMON.md` | Records the supported `Mod::Tag` fields, per-format persistence behavior, source-presence rules, destructive COMMENT semantics, and unsupported capabilities. |

MOD, IT, S3M, and XM expose one intrinsic `TRACKER_METADATA` family. `TITLE` and `COMMENT` are the only shared writable fields. `TRACKERNAME` is derived/read-only for MOD, IT, and S3M; XM persists it in its header. Artist, album, genre, year, and track are not implemented by `Mod::Tag`. `COMMENT` maps to newline-delimited instrument/sample names (and IT message text), so writing or clearing it can overwrite those module names. Tag creation, selective strip, artwork, multivalue properties, ID3v2 operations, and separate tag families remain unsupported.

## Tracker Module Properties (Phase 4.15.4)

| File | Responsibility |
|---|---|
| `lib/src/main/cpp/operations/tracker_properties_operations.cpp` | Reads every format-specific getter from `Mod::Properties`, `IT::Properties`, `S3M::Properties`, and `XM::Properties` into detached native records; keeps each operation bound to its concrete parser and verifies the checked stream. |
| `lib/src/main/cpp/jni/tracker_properties_jni.cpp` | Transports the four tracker property records through separate JNI constructors without retaining TagLib property objects. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines detached MOD, IT, S3M, and XM technical-property records, widening unsigned 32-bit counters to `jlong`. |
| `lib/src/main/cpp/session/native_session.h` | Declares format-specific tracker property snapshot operations. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises only the matching `MOD_AUDIO_PROPERTIES_READ`, `IT_AUDIO_PROPERTIES_READ`, `S3M_AUDIO_PROPERTIES_READ`, or `XM_AUDIO_PROPERTIES_READ` capability for each parser and session. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeModAudioProperties.java` | Immutable JNI transport for MOD instrument count and pattern-length values. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeItAudioProperties.java` | Immutable JNI transport for IT counts, version fields, flags, stereo state, and playback-control values. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeS3mAudioProperties.java` | Immutable JNI transport for S3M counts, versions, flags, stereo state, and playback-control values. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeXmAudioProperties.java` | Immutable JNI transport for XM counts, version, restart position, flags, and playback-control values. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/tracker/ModAudioProperties.kt` | Public immutable MOD-specific snapshot. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/tracker/ItAudioProperties.kt` | Public immutable IT-specific snapshot and TagLib-compatible flag/special constants. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/tracker/S3mAudioProperties.kt` | Public immutable S3M-specific snapshot and TagLib-compatible flag constants. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/tracker/XmAudioProperties.kt` | Public immutable XM-specific snapshot and frequency-table flag constant. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares the four native tracker-properties snapshot calls. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Converts the four detached tracker DTOs into public Kotlin snapshots and enforces their unsigned field-width ranges. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes `modAudioProperties`, `itAudioProperties`, `s3mAudioProperties`, and `xmAudioProperties`; common channel counts remain in `audioProperties`. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioFormatInfo.kt` | Adds the four tracker-specific audio-property read capability identifiers without changing existing enum ordinals. |
| `lib/consumer-rules.pro` | Preserves the four JNI tracker DTO classes and their constructors/fields. |
| `lib/src/main/cpp/CMakeLists.txt` | Compiles the shared tracker-specific property operation and JNI translation units. |
| `docs/architecture/PHASE-4.15.4-TRACKER-PROPERTIES.md` | Documents per-format property fields, raw flag semantics, unsigned value transport, read-only constraints, and capability mapping. |
| `docs/architecture/PHASE-4.16.1-MATROSKA-FILE-SEGMENT-INFO.md` | Documents Matroska parser admission, bounded read-style selection, detached public audio properties, guarded save behavior, and TagLib 2.3.2 Segment/Info/track API limitations. |
| `docs/architecture/PHASE-4.16.2-MATROSKA-TAGS.md` | Documents common Matroska tag access, direct-child SimpleTag read/mutation APIs, source eligibility rules, attachment/artwork separation, and nested/unknown-tag preservation limits. |

The snapshots expose every format-specific getter on the four TagLib `Properties` classes. Their `channels()` overrides remain available through the common audio-properties snapshot. Numeric fields preserve TagLib's zero values because the upstream getters do not expose per-field validity markers. The public `Properties` setters are intentionally not wrapped: the concrete tracker `File::save()` functions persist selected tag fields, not modifications to those technical-property objects. These are tracker/module structure descriptors, not measurements of a conventional compressed audio stream; pattern, instrument, sample, and effect structures are still not exposed.


## Matroska File and Audio Properties (Phase 4.16.1)

| File | Responsibility |
|---|---|
| `lib/src/main/cpp/session/parser_factory.cpp` | Admits Matroska through TagLib's `Matroska::File::isSupported()` signature check and constructs `Matroska::File` using the selected `AudioProperties::ReadStyle`. |
| `lib/src/main/cpp/session/session_types.h` | Adds the native `MATROSKA` format identity. |
| `lib/src/main/cpp/operations/matroska_properties_operations.cpp` | Reads the public document type/version, codec identifier, Segment title, and bit depth with bounded detached text transport. |
| `lib/src/main/cpp/jni/matroska_properties_jni.cpp` | Creates the immutable Java DTO from the native Matroska property record. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines `NativeMatroskaAudioPropertiesRecord` without retaining TagLib objects. |
| `lib/src/main/cpp/session/native_session.h` / `native_session.cpp` | Stores the selected read style, exposes detached properties and SimpleTag operations, and gates Matroska writes to source files without pre-existing Tags or complex elements. |
| `lib/src/main/cpp/operations/save_operations.cpp` | Preserves unchanged Matroska copies byte-for-byte and invokes `Matroska::File::save(WriteStyle)` only after an eligible guarded Tags mutation, where the initial source had no attachments or other complex elements. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaAudioProperties.java` | Immutable JNI transport for Matroska document and audio properties. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` | Declares the Matroska property read and style-aware open/save JNI signatures. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaAudioProperties.kt` | Public immutable snapshot of Matroska document type/version, recognized audio CodecID, Segment title, and bit depth. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaOptions.kt` | Exposes `MatroskaReadStyle` and `MatroskaWriteStyle` as Kotlin enums. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/OpenOptions.kt` | Captures the Matroska read style per session and defaults to bounded `FAST` scanning. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes `matroskaAudioProperties` and a Matroska write-style save overload while retaining the regular publication contract. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Maps Matroska options to JNI values and converts the detached DTO to its public nullable snapshot. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioFormatInfo.kt` | Adds the Matroska format identity and granular audio-property, SimpleTag, attachment, and artwork-read capability identifiers. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises Matroska common/SimpleTag/chapter/attachment/track/cue/SeekHead/EBML reads and read-only image-artwork access, with metadata mutation capabilities exposed only for eligible writable sessions; inspection operations remain read-only. |
| `lib/src/main/cpp/CMakeLists.txt` | Adds the Matroska properties, inspection operations and JNI translation units without changing the existing `WITH_MATROSKA` gate. |
| `lib/consumer-rules.pro` | Preserves the JNI Matroska properties, track, cue, SeekHead, and EBML inspection DTO constructors and fields. |
| `docs/architecture/PHASE-4.16.1-MATROSKA-FILE-SEGMENT-INFO.md` | Documents parser/read-style behavior, supported property mapping, safe save/publication semantics, and upstream API limitations. |

## Matroska Tracks, Cues, SeekHead, and EBML Inspection (Phase 4.16.5)

| File | Responsibility |
|---|---|
| `lib/src/main/cpp/operations/matroska_inspection_operations.cpp` | Reads detached per-track properties, CuePoints, SeekHead entries, and bounded EBML element descriptors using TagLib's patched snapshots. |
| `lib/src/main/cpp/jni/matroska_inspection_jni.cpp` | Transports the four read-only Matroska inspection families through bounded Java DTOs. |
| `lib/src/main/cpp/apply_taglib_matroska_inspection_patch.cmake` | Extends the pinned TagLib parser with fail-closed TrackEntry decoding and detached cue/SeekHead/Segment EBML snapshot accessors without exposing native object lifetimes or binary payload data. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaTrack.java` | Carries a detached TrackEntry's properties across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaCuePoint.java` / `NativeMatroskaCueTrackPosition.java` | Carry CuePoint positions and their optional timing/reference values across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaSeekHeadEntry.java` | Carries a SeekHead target ID and its byte positions across JNI. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaEbmlElement.java` / `NativeMatroskaEbmlSnapshot.java` | Carry bounded Segment element descriptors, optional decoded scalar values, and snapshot completeness across JNI. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaTrack.kt` | Exposes detached audio/video track properties. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaCuePoint.kt` | Exposes CuePoint and CueTrackPositions snapshots. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaSeekHeadEntry.kt` | Exposes resolved and relative SeekHead positions. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaEbmlSnapshot.kt` | Exposes the bounded Segment element tree and decoded scalar values without binary payloads. |
| `lib/src/main/cpp/CMakeLists.txt` | Applies the TagLib inspection patch and registers the Matroska inspection JNI/operation translation units. |
| `lib/src/main/cpp/formats/tag_registry.cpp` / `AudioFormatInfo.kt` | Advertise the Matroska track, cue, SeekHead, EBML-structure, and separately budgeted EBML-binary read capabilities without changing existing capability ordinals. |


## Matroska Tags and SimpleTags (Phase 4.16.2)

| File | Responsibility |
|---|---|
| `lib/src/main/cpp/operations/matroska_tag_operations.cpp` | Reads flat direct-child `Matroska::SimpleTag` records and implements bounded add, replace, indexed remove, and clear operations through the public Tag API. |
| `lib/src/main/cpp/jni/matroska_tags_jni.cpp` | Transports text/binary values, target/language metadata, and unsigned 64-bit UID bit patterns through detached Java DTOs. |
| `lib/src/main/cpp/transport/native_dtos.h` | Defines detached native Matroska SimpleTag records. |
| `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaSimpleTag.java` | Immutable JNI DTO for one flat SimpleTag value. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaSimpleTag.kt` | Exposes immutable text/binary SimpleTag values, target type, language/default flag, and raw 64-bit UID values. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes flat SimpleTag snapshots and guarded add/replace/remove operations. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Converts DTOs, applies resource-limit checks, and gates mutations by session capabilities. |
| `lib/src/main/cpp/session/native_session.h` / `native_session.cpp` | Tracks safe source eligibility and whether Matroska Tags have pending changes. |
| `lib/src/main/cpp/formats/tag_registry.cpp` | Advertises Matroska common/SimpleTag/chapter/attachment reads and image-artwork reads, plus write capabilities only for eligible writable sessions. |
| `lib/src/main/cpp/operations/save_operations.cpp` | Performs guarded Matroska serialization with the selected upstream WriteStyle after validating the flat SimpleTag snapshot. |
| `lib/src/main/cpp/CMakeLists.txt` | Compiles the Matroska tag operations and JNI translation units. |

`matroskaSimpleTags()` exposes only the direct-child list available through TagLib 2.3.2 `Matroska::Tag::simpleTagsList()`. The upstream EBML parser does not recursively expose nested `SimpleTag` children. Because `Matroska::Tag::renderInternal()` reconstructs its Tags block from the flat list, it cannot guarantee preservation of nested or unknown children in an existing Tags block. Therefore mutations are enabled only when the original source had no Tags block and no reported complex elements (attachments or chapters), and the read style scanned the complete Segment. Large `FAST` sessions are read-only because TagLib scans at most the first 512 KiB and could miss structures later in the Segment; open those files with `AVERAGE` or `ACCURATE` to enable the full eligibility check. Sources with existing/complex structures or an incomplete scan remain readable but return `false` from the public Boolean mutation methods. The eligibility probe uses TagLib's complex-key list and does not request attachment payloads.

Matroska pictures are attachments, not SimpleTags. Phase 4.16.4 exposes image MIME attachments through read-only generic artwork extraction without calling `File::complexProperties("PICTURE")` or the eager `File::attachments()` accessor for selected reads. Dedicated attachment metadata/payload operations use independent count and byte budgets; generic artwork mutation remains disabled. Existing source Attachments blocks are not rewritten.


## Matroska EBML Safety (Phase 4.16.6)

| File | Responsibility |
|---|---|
| `lib/src/main/cpp/apply_taglib_matroska_ebml_safety_patch.cmake` | Applies fail-closed hardening to the pinned TagLib EBML reader: VINT truncation, unknown-size restrictions, checked element ranges, integer/float widths, eager/deferred binary and text limits, malformed-child rejection, and a stream-position-preserving single-binary read helper. |
| `lib/src/main/cpp/operations/matroska_inspection_operations.cpp` | Validates detached EBML descriptors, checks parent/offset/size relationships, and enforces per-element and cumulative binary-transfer budgets. |
| `lib/src/main/cpp/jni/matroska_inspection_jni.cpp` | Transports a selected bounded EBML binary payload as a fresh byte array without adding payload bytes to structural snapshots. |
| `lib/src/main/cpp/transport/native_dtos.h` / `NativeMatroskaEbmlElement.java` | Carries VINT widths, unknown-size state, payload type, and explicit binary-read eligibility without retaining EBML objects or payload bytes. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaEbmlSnapshot.kt` | Exposes detached typed payload wrappers for Master, unsigned integer, float, text, binary/deferred binary, Void, and opaque elements. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/OpenOptions.kt` | Adds validated per-element and cumulative EBML binary-read limits to `ResourceLimits`. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` | Exposes the explicitly budgeted `readMatroskaEbmlBinaryElement(index)` operation. |
| `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` | Validates native EBML descriptor structure and returns defensive copies of selected binary payloads. |
| `docs/architecture/PHASE-4.16.6-MATROSKA-EBML-SAFETY.md` | Records parser hardening, typed snapshot contract, resource budgets, and the deliberate no-generic-write boundary. |
