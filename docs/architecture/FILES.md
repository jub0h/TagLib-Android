# Project File Registry

This file is a practical map of the repository. Each entry gives a concise description of the file's responsibility.

Keep the registry aligned with the source tree when files are added, removed, or moved. Detailed API behavior belongs in API documentation and KDoc, not in this inventory.

## Repository and GitHub

### Repository metadata and GitHub configuration

- `.github/ISSUE_TEMPLATE/bug_report.yml` — Defines the structured public form for reproducible library bug reports.
- `.github/ISSUE_TEMPLATE/config.yml` — Disables blank issues and links users to the private security reporting channel.
- `.github/ISSUE_TEMPLATE/project_submission.yml` — Defines the form for submitting a project that already uses TagLib-Android for manual review.
- `.github/workflows/android-ci.yml` — Builds and verifies Android artifacts and runs the repository quality and native validation jobs.
- `.github/workflows/android-instrumented-tests.yml` — Runs the library instrumentation suites on the configured Android emulator matrix.
- `CONTRIBUTING.md` — Explains the accepted ways to contribute through bug reports, private security reports, and project submissions.
- `LICENSE` — Contains the Apache License 2.0 terms for TagLib-Android-owned code.
- `README.md` — Introduces the library, its design principles, basic usage, supported workflows, compatibility requirements, and known boundaries.
- `SECURITY.md` — Explains how to report security vulnerabilities privately and what information to include.
- `THIRD_PARTY.md` — Documents third-party dependencies, upstream source modifications, attribution, and license obligations.

## Build and maintenance tools

### Build configuration

- `gradle.properties` — Defines project-wide Gradle and Android build properties.
- `gradle/wrapper/gradle-wrapper.jar` — Contains the Gradle Wrapper bootstrap implementation.
- `gradle/wrapper/gradle-wrapper.properties` — Pins the Gradle distribution URL and its checksum for reproducible builds.
- `gradlew` — Unix launcher for the pinned Gradle Wrapper distribution.
- `gradlew.bat` — Windows launcher for the pinned Gradle Wrapper distribution.
- `settings.gradle.kts` — Configures plugin and dependency repositories, the root project, and included Gradle modules.

### Validation scripts

- `scripts/run-native-fuzzers.sh` — Builds and runs bounded libFuzzer campaigns and records reproducible campaign metadata and artifacts.
- `scripts/run-native-tests.sh` — Configures, builds, and runs the deterministic host-native suite with AddressSanitizer and UndefinedBehaviorSanitizer.
- `scripts/verify-android-aar.py` — Inspects Android AAR contents, native libraries, JNI symbols, consumer rules, and bundled third-party license files.
- `scripts/verify-android-instrumented-results.py` — Checks that the expected Android instrumentation test reports were produced.
- `scripts/verify-jni-contract.py` — Compares Java native declarations with native JNI entry points and verifies JNI keep-rule coverage.
- `scripts/verify-native-abi-alignment.sh` — Checks ELF load-segment alignment for the packaged native ABI libraries.

## Android library module

### Module configuration and bundled assets

- `lib/api/lib.api` — Records the public Kotlin binary API surface used by the explicit API compatibility check.
- `lib/build.gradle.kts` — Configures the Android library module, Kotlin API checks, native build, tests, and AAR packaging.
- `lib/consumer-rules.pro` — Keeps Java DTO constructors and members that native JNI code accesses after consumer shrinking.
- `lib/src/main/assets/third_party/COPYING.MPL` — Bundles the complete Mozilla Public License 1.1 text required by the selected TagLib license option.
- `lib/src/main/assets/third_party/taglib-notice.txt` — Bundles the TagLib attribution and third-party notice in the Android library artifact.

## Public and internal Kotlin source

### Kotlin package: `(root package)`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/OpenOptions.kt` — Defines immutable open options, named resource profiles, and per-session parsing, read, and transfer budgets.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagLib.kt` — Provides the public opening API for filesystem, Android URI, and caller-owned descriptor sources, with per-session options and runtime version reporting.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagLibException.kt` — Defines the public exception hierarchy and an optional detached structured diagnostic for failures translated from the native boundary.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/TagSession.kt` — Owns an opened source and native session, exposes common and format-specific metadata operations, and manages mutation, save, publication, synchronization, and cleanup.

### Kotlin package: `ape`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeAudioProperties.kt` — Defines detached Monkey's Audio version, sample format, sample-frame, duration, bitrate, rate, and channel measurements.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeFileInfo.kt` — Defines original-source APE and ID3v1 presence flags reported by the Monkey's Audio parser.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeItem.kt` — Defines a detached APE item snapshot with its key, typed value, and read-only flag.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeItemValue.kt` — Defines immutable APE text, binary, locator, and reserved values with defensive byte ownership.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/ape/ApeTagInfo.kt` — Defines source-presence, footer, declared-item, parsed-item, and size measurements for APE tags.

### Kotlin package: `artwork`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/artwork/Artwork.kt` — Defines the common embedded-artwork metadata model and detached picture-byte snapshots used by the public API.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/artwork/ArtworkFormatDetails.kt` — Describes the native artwork storage adapter selected for a format and the picture metadata fields that representation can preserve.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/artwork/ArtworkInput.kt` — Defines validated artwork mutation inputs with defensive byte ownership and payload limits.

### Kotlin package: `asf`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/asf/AsfAttribute.kt` — Defines one detached ASF attribute value with exact name, language selector, stream selector, and typed value.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/asf/AsfAttributeValue.kt` — Defines text, defensive binary/GUID bytes, boolean, unsigned Word/DWord, raw-bit QWord, and parsed WM/Picture values.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/asf/AsfAudioProperties.kt` — Defines the detached ASF-specific audio-properties snapshot and the codec enum corresponding to TagLib 2.3.2.

### Kotlin package: `capability`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/capability/AudioFileReader.kt` — Defines the consumer-facing capability contract for opening and reading audio files.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/capability/MetadataEditor.kt` — Defines the consumer-facing capability contract for editing audio metadata.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/capability/PublicationSession.kt` — Defines the consumer-facing capability contract for saving and publishing edited audio files.

### Kotlin package: `core`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioFormatInfo.kt` — Models detected audio formats, available tag families, and the capabilities supported by the opened session.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioProperties.kt` — Defines the public immutable common audio-properties snapshot, millisecond/second aliases, nullable measurements, and the controlled TagLib AudioProperties read-style enum.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioTag.kt` — Defines the common metadata read/write contract and the handling of unsupported properties.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioTagSnapshot.kt` — Public detached immutable snapshot for one tag family, including properties, unsupported-data identifiers, complex keys, and source-presence state.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/BatchReadResult.kt` — Models the outcomes and values returned by a batched metadata read.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/ComplexProperty.kt` — Public typed `ComplexValue` hierarchy matching every TagLib 2.3.2 `Variant` type, with defensive binary copies, owned JNI transport bytes, and immutable nested collections.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/ResourceBudgets.kt` — Defines validated immutable container, compression, and scan budget groups with absolute ceilings.

### Kotlin package: `diagnostics`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/diagnostics/TagLibDiagnostic.kt` — Defines stable native error categories and detached operation, errno, resource-name, and measured-limit context attached to native-originated public exceptions.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/diagnostics/TagSessionMetrics.kt` — Defines the public immutable cumulative snapshot of checked-stream, container-budget, decompression-budget, and artwork-transfer counters for one open session.

### Kotlin package: `flac`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/flac/FlacAudioProperties.kt` — Defines detached FLAC STREAMINFO measurements and a defensively copied MD5 signature.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/flac/FlacMetadataBlock.kt` — Defines detached FLAC PICTURE and caller-created opaque metadata-block payload models with bounded lengths.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/flac/FlacMetadataBlockCodec.kt` — Parses, creates, and renders FLAC PICTURE and unknown metadata-block payloads through TagLib.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/flac/FlacMetadataInfo.kt` — Defines the snapshot of FLAC ID3v1/ID3v2, XiphComment, iXML, and BEXT metadata-presence flags.

### Kotlin package: `id3`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v1/Id3v1Genres.kt` — Exposes TagLib's canonical ID3v1 genre table and case-sensitive name/index lookups without duplicating the upstream table.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v1/Id3v1TagInfo.kt` — Defines the detected ID3v1 version, raw genre byte, track number, default text encoding, and source/write field-width details.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v2/Id3v2FrameInfo.kt` — Exposes immutable frame identity, index, payload/header sizes, header flags, and a defensive copy of TagLib-rendered frame bytes.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v2/Id3v2TagInfo.kt` — Defines the immutable ID3v2 header, size, padding, and ordered frame-identifier snapshot.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v2/Id3v2TypedFrame.kt` — Public immutable semantic models for all TagLib 2.3.2 ID3v2 frame classes, including nested chapter/table-of-contents frames and opaque unknown frames.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/id3/v2/Id3v2WriteVersion.kt` — Selects ID3v2.3 or ID3v2.4 for explicit versioned saves on supported formats.

### Kotlin package: `internal`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeExceptionMapper.kt` — Maps native error codes and failures to the public Kotlin exception hierarchy.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/NativeSessionAdapter.kt` — Adapts the package-private Java JNI bridge to Kotlin models, validates native inputs and snapshots, and forwards session operations.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/jni/Id3v2TypedFrameCodec.kt` — Decodes and encodes typed ID3v2.3/2.4 frame representations, including nested frames and version-aware text encodings, without another JNI transport layer.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/publication/ContentUriPublicationTarget.kt` — Handles provider-backed publication, read-back verification, and recoverable write permissions for Android content URIs.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/publication/FileSourceResolver.kt` — Resolves file and Android URI inputs into owned descriptors and prepares local or provider-backed publication sources.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/publication/LocalPublicationTarget.kt` — Owns the retained parent-directory descriptor and destination entry name used by descriptor-relative atomic publication.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/publication/TagWriteTransactionOperations.kt` — Connects public write-transaction operations to the internal session mutation implementation.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/publication/WorkingCopy.kt` — Owns a session working-copy descriptor and lock; safely removes only the original file identity it created and releases the descriptor on session close.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/internal/publication/WorkingCopyManager.kt` — Creates and manages private Working Copies, verifies source identity and copied content, and controls temporary-file cleanup.

### Kotlin package: `matroska`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaAttachment.kt` — Defines detached Matroska attachment metadata, including ordered index, name, MIME, description, UID, and declared byte size.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaAttachmentInput.kt` — Defines a defensive-copy input payload for bounded Matroska attachment creation and replacement.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaAudioProperties.kt` — Defines the Matroska document and audio summary; detailed per-track data is modeled separately.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaChapter.kt` — Defines one direct-child Matroska chapter with nanosecond timestamps, raw UID bits, hidden state, and immutable displays.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaChapterDisplay.kt` — Defines one localized Matroska chapter display string.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaChapterEdition.kt` — Defines one Matroska chapter edition with raw UID bits, default/ordered flags, and an immutable ordered list of direct chapters.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaCuePoint.kt` — Defines detached CuePoint and CueTrackPositions records, including Segment ticks, cluster/relative positions, optional timing and reference-time values.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaEbmlSnapshot.kt` — Models bounded Matroska EBML structure snapshots and selected binary-payload access.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaOptions.kt` — Defines the public Matroska FAST/AVERAGE/ACCURATE read styles and COMPACT/DO_NOT_SHRINK/AVOID_INSERT write styles.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaSeekHeadEntry.kt` — Defines a detached SeekHead target with its Segment-relative position and a nullable resolved absolute file offset.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaSimpleTag.kt` — Exposes immutable text/binary SimpleTag values, target type, language/default flag, and raw 64-bit UID values.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/matroska/MatroskaTrack.kt` — Defines detached audio/video TrackEntry properties, preserving raw unsigned numeric fields and optional codec/name/language details.

### Kotlin package: `mp4`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4Atom.kt` — Defines one immutable MP4 atom hierarchy entry with snapshot-relative path, byte offsets/sizes, container metadata, UUID user type, and private session/snapshot ownership tokens.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4AudioProperties.kt` — Defines the detached MP4 technical-properties snapshot and stable codec enum while retaining the raw codec FourCC.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4Chapter.kt` — Defines the chapter-system selector, detached chapter entry and list-state models; chapter durations are derived read metadata and are ignored on writes.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4CoverArt.kt` — Models detached MP4 cover art with metadata and defensively owned image bytes.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4Item.kt` — Defines one detached MP4 item snapshot with its key, typed value, atom data type, and TagLib handler.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4ItemType.kt` — Defines MP4 item value types, stable TagLib ItemFactory handler identifiers, and MP4 cover-art encoding identifiers.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/mp4/Mp4ItemValue.kt` — Defines detached typed MP4 item values, including scalar/list values, binary payloads, cover-art entries, raw STEM bytes, and opaque unknown item bytes with defensive ownership.

### Kotlin package: `mpeg`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/mpeg/MpegAudioProperties.kt` — Defines nullable MPEG audio/frame measurements, MPEG version/layer and channel enums, and optional Xing/VBRI details.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/mpeg/MpegVbrHeader.kt` — Defines stream-declared Xing/VBRI frame count and byte-size measurements.

### Kotlin package: `ogg`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/ogg/OggContainerInfo.kt` — Defines an immutable structural snapshot of Ogg physical pages and logical streams.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/ogg/OggLogicalStreamInfo.kt` — Defines aggregate page, sequence, granule-position, and stream-boundary information for one Ogg logical stream.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/ogg/OggPageData.kt` — Defines a detached copy of one complete Ogg page, including the stored checksum.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/ogg/OggPageInfo.kt` — Defines one Ogg physical-page snapshot, including byte ranges, stream identity, packet lacing, and boundary flags.

### Kotlin package: `preservation`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/preservation/MetadataPreservationReport.kt` — Models the metadata preservation outcome reported for a write operation.

### Kotlin package: `publication`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/PublishMode.kt` — Selects FAST content URI publication or VERIFIED publication with post-write SHA-256 read-back.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/SavePlan.kt` — Describes the ordered save work prepared for a write transaction.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagPublicationResult.kt` — Reports completed local atomic replacement or non-atomic content URI publication, including read-back verification and durability outcomes.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagSessionState.kt` — Models the internal lifecycle and write state of a tag session.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagWriteResult.kt` — Defines the immutable result of common metadata mutation, including values TagLib could not apply.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagWriteTransaction.kt` — Defines the ordered transaction API for grouping metadata mutations before one save.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/publication/TagWriteTransactionResult.kt` — Models per-operation and transaction-level write outcomes, including save failures and session invalidation.

### Kotlin package: `riff`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/riff/AiffAudioProperties.kt` — Defines the detached AIFF/AIFF-C bit-depth, sample-frame, compression-identifier, and compression-name snapshot with defensive byte-array ownership.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/riff/RiffChunkInfo.kt` — Defines one detached RIFF chunk entry with its four-byte identifier, payload size, payload offset, padding, and conservative known-identifier flag.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/riff/RiffChunkSnapshot.kt` — Defines an immutable ordered snapshot of top-level WAV RIFF chunks.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/riff/WavAudioProperties.kt` — Defines the detached WAVE format ID, optional positive bit depth, and unsigned sample-frame count widened to Kotlin `Long`.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/riff/WavBroadcastInfo.kt` — Defines a detached snapshot of WAV BEXT and iXML chunk presence.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/riff/WavInfoField.kt` — Defines a detached RIFF INFO field with its exact four-byte ASCII identifier and TagLib-decoded UTF-8 text.

### Kotlin package: `simpleformats`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/DsdiffAudioProperties.kt` — Defines detached DSDIFF bit-depth and per-channel sample-count measurements.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/DsdiffChunkInfo.kt` — Defines one detached root or immediate child DSDIFF chunk record, including its parent index, opaque payload offset/size, padding, known-ID, and container flags.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/DsdiffChunkSnapshot.kt` — Defines an immutable flattened DSDIFF root/child chunk snapshot with root-level convenience access and a validated total count.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/DsfAudioProperties.kt` — Defines the detached DSF format-version, format-ID, channel-type, bit-depth, sample-count, and per-channel block-size snapshot.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/MpcAudioProperties.kt` — Defines detached Musepack stream-version, frame-count, sample-count, and Q8.8 ReplayGain measurements.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/OpusAudioProperties.kt` — Defines detached Opus identification-header values and the derived output-gain decibel view.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/ShortenAudioProperties.kt` — Exposes the parsed Shorten version, raw file-type code, bit depth, and unsigned sample-frame count as detached Kotlin values.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/SpeexAudioProperties.kt` — Defines detached Speex identification-header version and nominal bitrate values.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/TtaAudioProperties.kt` — Defines detached TrueAudio version, bit-depth, and sample-frame measurements, preserving TagLib's TTA version-1 parsing boundary.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/VorbisAudioProperties.kt` — Defines detached Vorbis identification-header version and raw maximum, nominal, and minimum bitrate values.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/WavPackAudioProperties.kt` — Defines detached WavPack version, bit-depth, lossless/DSD mode, and sample-frame measurements.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/simpleformats/XiphCommentInfo.kt` — Defines the active parser's detached XiphComment vendor identifier and field count.

### Kotlin package: `toolkit`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/toolkit/VersionNumber.kt` — Defines the immutable three-component TagLib version value, its packed 24-bit representation, validation, ordering, and string form.

### Kotlin package: `tracker`

- `lib/src/main/kotlin/io/github/jub0h/taglib/android/tracker/ItAudioProperties.kt` — Public immutable IT-specific snapshot and TagLib-compatible flag/special constants.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/tracker/ModAudioProperties.kt` — Public immutable MOD-specific snapshot.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/tracker/S3mAudioProperties.kt` — Public immutable S3M-specific snapshot and TagLib-compatible flag constants.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/tracker/XmAudioProperties.kt` — Public immutable XM-specific snapshot and frequency-table flag constant.

## Java JNI bridge and transport models

### Java internal JNI bridge

- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeAiffAudioProperties.java` — Carries the detached AIFF/AIFF-C technical-properties snapshot and raw compression identifier across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeApeAudioProperties.java` — Carries detached Monkey's Audio technical properties across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeApeFileInfo.java` — Carries original-source APE and ID3v1 presence flags across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeApeItem.java` — Carries one detached typed APE item snapshot or mutation input across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeApeTagInfo.java` — Carries source/footer and parsed-item measurements across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeArtwork.java` — Transports one embedded picture's detached byte array and normalized metadata from JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeArtworkInfo.java` — Transports detached embedded-picture metadata and byte counts from JNI without exposing native TagLib objects.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeAsfAttribute.java` — Carries one detached typed ASF attribute value, selectors, and optional picture metadata across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeAsfAudioProperties.java` — Carries the immutable ASF technical-properties snapshot across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeAudioProperties.java` — Transports common technical audio measurements from JNI, using negative values only for unavailable getters while preserving reported zero values.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBatchReadResult.java` — Carries the detached result of a batched metadata read across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` — Declares the package-private JNI entry points, loads the native library, and exposes bridge operations to Kotlin.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeComplexProperty.java` — Immutable JNI transport for one `VariantMap` record.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeComplexValue.java` — Immutable recursive JNI transport for scalar, string, binary, list, and map `Variant` values.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeDsdiffAudioProperties.java` — Carries detached DSDIFF-specific bit-depth and sample-count values across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeDsdiffChunkInfo.java` — Carries one indexed DSDIFF root/child chunk record across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeDsdiffChunkSnapshot.java` — Carries the bounded DSDIFF chunk array and total count across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeDsfAudioProperties.java` — Carries the detached DSF technical-properties snapshot across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeErrorCode.java` — Defines stable numeric error codes exchanged between JNI and the Kotlin adapter.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeFlacAudioProperties.java` — Carries FLAC-specific audio-property measurements from native code across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeFlacMetadataBlock.java` — Carries a detached FLAC metadata-block snapshot across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeFlacMetadataInfo.java` — Carries FLAC metadata-block summary information across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeFormatInfo.java` — Transports detected format, MIME type, independently reported format and session capability names, and present tag types from JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeId3v2Frame.java` — Carries one detached ID3v2 frame snapshot and its rendered bytes across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeId3v2Info.java` — Carries a detached ID3v2 structural snapshot across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeIoMetrics.java` — Transports measured per-session stream, container, decompression, and artwork-transfer counters.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeItAudioProperties.java` — Immutable JNI transport for IT counts, version fields, flags, stereo state, and playback-control values.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaAttachment.java` — Carries metadata-only Matroska attachment records across JNI without transferring attachment payload bytes.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaAudioProperties.java` — Carries the detached Matroska document type/version, codec identifier, Segment title, and bit depth across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaChapter.java` — Carries one direct Matroska chapter's nanosecond timestamps, UID bit pattern, hidden flag, and display array across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaChapterDisplay.java` — Carries one detached Matroska chapter display string and language across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaChapterEdition.java` — Carries one Matroska edition's UID, default/ordered flags, and ordered direct chapter array across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaCuePoint.java` — Carries one CuePoint and its detached CueTrackPositions array across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaCueTrackPosition.java` — Carries one detached cue track position and its reference-time array across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaEbmlElement.java` — Carries one detached EBML descriptor, VINT header lengths, unknown-size state, and eligibility for a separately bounded binary payload read across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaEbmlSnapshot.java` — Carries the completeness flag and bounded EBML descriptor array across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaSeekHeadEntry.java` — Carries one SeekHead target ID and relative/absolute positions across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaSimpleTag.java` — Carries a detached text or binary direct-child SimpleTag and its target, language, and UID metadata across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMatroskaTrack.java` — Carries one detached TrackEntry's numeric, boolean, and text properties across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeModAudioProperties.java` — Immutable JNI transport for MOD instrument count and pattern-length values.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMp4Atom.java` — Carries one atom snapshot entry, its hierarchy path, byte layout, and native snapshot token across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMp4AudioProperties.java` — Carries common and MP4-specific audio measurements, encryption state, codec enum value, and codec FourCC across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMp4ChapterList.java` — Carries chapter state, title array, start-time array, and derived-duration array across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMp4CoverArt.java` — Carries one MP4 cover-art encoding and detached payload across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMp4Item.java` — Carries one typed MP4 item snapshot or mutation input across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMpcAudioProperties.java` — Carries detached Musepack-specific technical properties across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeMpegAudioProperties.java` — Carries MPEG-specific audio-property measurements from native code across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeOggContainerInfo.java` — Carries detached Ogg container-level information across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeOggLogicalStreamInfo.java` — Carries detached Ogg logical-stream information across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeOggPageData.java` — Carries one bounded Ogg page payload snapshot across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeOggPageInfo.java` — Carries detached Ogg page metadata across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeOpusAudioProperties.java` — Carries Opus-specific audio-property measurements from native code across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeResourceBudgets.java` — Transports the immutable container, compression, and scan limits to JNI as flat primitive fields.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeRiffChunkInfo.java` — Carries detached RIFF chunk metadata across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeRiffChunkSnapshot.java` — Carries a detached RIFF chunk collection snapshot across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeS3mAudioProperties.java` — Immutable JNI transport for S3M counts, versions, flags, stereo state, and playback-control values.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeShortenAudioProperties.java` — Carries the detached Shorten version, file-type code, bit depth, and sample-frame count across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeSpeexAudioProperties.java` — Carries Speex-specific audio-property measurements from native code across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeTagFamilySnapshot.java` — Immutable Java DTO for one concrete tag-family snapshot.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeTagLibException.java` — Carries structured native failure details, including resource limits and possible destination changes.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeTagSnapshot.java` — Transports common textual property keys, multivalue rows, and unsupported metadata as a detached snapshot.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeTtaAudioProperties.java` — Carries the detached TrueAudio property values across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeVorbisAudioProperties.java` — Carries Vorbis-specific audio-property measurements from native code across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeWavAudioProperties.java` — Carries the raw WAVE format ID, optional bit depth, and sample-frame count across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeWavBroadcastInfo.java` — Carries immutable BEXT/iXML presence flags across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeWavInfoField.java` — Carries one immutable RIFF INFO field across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeWavPackAudioProperties.java` — Carries detached WavPack version, bit-depth, lossless/DSD mode, and sample-frame measurements across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeWriteResult.java` — Transports the common properties that TagLib's active format implementation could not apply.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeXiphCommentInfo.java` — Carries detached Xiph comment metadata across JNI.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeXmAudioProperties.java` — Immutable JNI transport for XM counts, version, restart position, flags, and playback-control values.

## Native C++ backend

### C++ (build and bridge files)

- `lib/src/main/cpp/CMakeLists.txt` — Builds the native backend against the pinned TagLib source, applies guarded upstream patches, and compiles JNI and format integration units.
- `lib/src/main/cpp/apply_taglib_compression_patch.cmake` — Applies an idempotent, fail-closed source patch to the pinned TagLib 2.3.2 ID3v2 frame parser so decompression uses exact frame payload boundaries and the session budget.
- `lib/src/main/cpp/apply_taglib_container_patch.cmake` — Applies the fail-closed container structure budget patches to the fetched TagLib 2.3.2 container parsers; aborts the build if upstream code differs.
- `lib/src/main/cpp/apply_taglib_matroska_attachment_patch.cmake` — Applies guarded TagLib changes for bounded Matroska attachment inspection and selected-payload reads.
- `lib/src/main/cpp/apply_taglib_matroska_ebml_safety_patch.cmake` — Hardens TagLib EBML parsing with checked ranges, bounded values, and malformed-element rejection.
- `lib/src/main/cpp/apply_taglib_matroska_inspection_patch.cmake` — Adds bounded Matroska track, cue, SeekHead, and EBML inspection snapshots to the TagLib parser.
- `lib/src/main/cpp/apply_taglib_propertymap_preservation_patch.cmake` — Applies the guarded upstream change that preserves unsupported PropertyMap entries when empty values are removed.
- `lib/src/main/cpp/apply_taglib_scan_patch.cmake` — Applies the fail-closed Ogg page traversal budget patch to the fetched TagLib 2.3.2 page indexer; aborts the build if upstream code differs.
- `lib/src/main/cpp/apply_taglib_tagutils_patch.cmake` — Applies a fail-closed patch to TagLib 2.3.2 `Utils::findID3v1()` so files shorter than 128 bytes do not trigger an invalid negative seek before their format parser runs.
- `lib/src/main/cpp/native_bridge.cpp` — Provides the minimal JNI library load and registration entry point; operation-specific bindings live in dedicated units.
- `lib/src/main/cpp/native_bridge_internal.h` — Declares internal native bridge types and functions shared across C++ translation units.
- `lib/src/main/cpp/taglib_android_upstream.cmake` — Pins the TagLib source revision, build configuration, and fail-closed upstream patch sequence shared by production and tests.

### C++ common

- `lib/src/main/cpp/common/binary_payload_budget.h` — Defines bounded accounting for binary payloads crossing the native transport boundary.
- `lib/src/main/cpp/common/checked_fd_io_stream.cpp` — Implements positional reads/writes, checked seeking and truncation, sticky I/O errors, single-read and cumulative scan budgets with measured failures, source-length-bounded allocation, and I/O counters.
- `lib/src/main/cpp/common/checked_fd_io_stream.h` — Declares the checked POSIX descriptor-backed `IOStream`, configurable per-session scan budgets, measured resource-limit failures, and per-session I/O counters.
- `lib/src/main/cpp/common/content_publication_descriptor.h` — Defines the validated native descriptor and identity data used for content-provider publication.
- `lib/src/main/cpp/common/error_codes.h` — Defines stable native error categories shared by the JNI exception translation layer.
- `lib/src/main/cpp/common/jni_byte_array_budget.h` — Provides bounded byte-array transfer accounting for JNI payloads.
- `lib/src/main/cpp/common/jni_helpers.cpp` — Implements shared JNI conversion, exception, and local-reference utilities.
- `lib/src/main/cpp/common/jni_helpers.h` — Declares shared JNI conversion, exception, and local-reference utilities.
- `lib/src/main/cpp/common/native_failure.cpp` — Translates native failures into structured Java exceptions with stable categories and diagnostics.
- `lib/src/main/cpp/common/native_failure.h` — Declares native failure types and the JNI exception translation interface.
- `lib/src/main/cpp/common/scoped_fd.h` — Provides RAII ownership for POSIX file descriptors used by the native backend.
- `lib/src/main/cpp/common/source_file_version.h` — Defines source identity snapshots used to detect observable changes before publication.
- `lib/src/main/cpp/common/taglib_android_compression_budget.cpp` — Implements bounded zlib expansion, session-cumulative per-frame and total input/output limits, integer expansion-ratio checks, measured failures, and strict stream validation.
- `lib/src/main/cpp/common/taglib_android_compression_budget.h` — Declares session-owned ID3v2 decompression budget state, a reference-based thread-local RAII scope, measured counters, and strict frame expansion.
- `lib/src/main/cpp/common/taglib_android_container_budget.cpp` — Implements cumulative session container counters, sticky measured limit failures, and admission hooks consulted by patched TagLib parsers.
- `lib/src/main/cpp/common/taglib_android_container_budget.h` — Declares session-owned container structure state (depth, per-level and total elements), measured failures, and a reference-based RAII scope.
- `lib/src/main/cpp/common/utf16_conversion.h` — Provides checked UTF-16 conversion helpers for JNI string handling.

### C++ formats

- `lib/src/main/cpp/formats/tag_registry.cpp` — Determines the format and session capabilities advertised for each supported metadata and audio-property operation.

### C++ formats / `ape`

- `lib/src/main/cpp/formats/ape/ape_items.cpp` — Converts APE text, binary, locator, and reserved item values without retaining TagLib object references.
- `lib/src/main/cpp/formats/ape/ape_items.h` — Declares conversion between TagLib APE items and detached native DTO records.

### C++ formats / `asf`

- `lib/src/main/cpp/formats/asf/asf_attributes.cpp` — Converts all seven recognized ASF attribute types, including valid WM/Picture values, without retaining TagLib object references.
- `lib/src/main/cpp/formats/asf/asf_attributes.h` — Declares conversion between TagLib ASF attributes/pictures and detached native DTO records.

### C++ formats / `flac`

- `lib/src/main/cpp/formats/flac/flac_file.cpp` — Implements FLAC-specific parser checks and metadata-block preservation safeguards.

### C++ formats / `id3`

- `lib/src/main/cpp/formats/id3/id3v1.cpp` — Implements ID3v1-specific field handling and preservation of raw genre values.
- `lib/src/main/cpp/formats/id3/id3v2_frames.cpp` — Implements typed ID3v2 frame conversion and validation helpers.
- `lib/src/main/cpp/formats/id3/id3v2_tag.cpp` — Routes DSDIFF ID3v2 frame operations to the embedded DSDIFF tag; tracker modules do not advertise ID3v2.

### C++ formats / `mp4`

- `lib/src/main/cpp/formats/mp4/mp4_atoms.cpp` — Scans ISO BMFF atom headers and recognized container hierarchy through `CheckedFdIOStream`, validates offsets/sizes/prefixes, and performs separately bounded leaf-payload reads.
- `lib/src/main/cpp/formats/mp4/mp4_atoms.h` — Declares the bounded MP4 box scanner, scan limits, payload reader, and structural failure type.
- `lib/src/main/cpp/formats/mp4/mp4_chapters.cpp` — Validates Nero atoms and QuickTime chapter tracks/sample tables, derives durations, enforces limits, and delegates mutations to TagLib MP4 chapter holders.
- `lib/src/main/cpp/formats/mp4/mp4_chapters.h` — Declares bounded Nero/QuickTime chapter parsing, mutation, safe removal, and derived-duration conversion.
- `lib/src/main/cpp/formats/mp4/mp4_item_factory.cpp` — Adapts TagLib MP4 item parsing/rendering, preserves raw bytes for unrecognized four-character items and malformed free-form items, and retains TagLib's canonical property-key normalization.
- `lib/src/main/cpp/formats/mp4/mp4_item_factory.h` — Declares the custom MP4 ItemFactory used by the MP4 parser to preserve uninterpretable `ilst` item payloads and expose stable handler names.
- `lib/src/main/cpp/formats/mp4/mp4_items.cpp` — Converts every supported `MP4::Item` value type, including binary, cover-art, STEM, and opaque payloads, without retaining TagLib object references.
- `lib/src/main/cpp/formats/mp4/mp4_items.h` — Declares conversion between TagLib MP4 items and detached native DTO records.

### C++ formats / `mpeg`

- `lib/src/main/cpp/formats/mpeg/mpeg_file.cpp` — Implements MPEG-specific file and technical-property handling.

### C++ formats / `ogg`

- `lib/src/main/cpp/formats/ogg/ogg_codecs.cpp` — Maps Ogg logical-stream identification data to supported codec and property information.
- `lib/src/main/cpp/formats/ogg/ogg_pages.cpp` — Implements bounded Ogg page traversal and page-level metadata inspection.

### C++ formats / `wav`

- `lib/src/main/cpp/formats/wav/inspectable_wav_file.h` — Derives from `RIFF::WAV::File` and publishes only TagLib's protected read-only chunk accessors; no generic chunk mutator is exposed.
- `lib/src/main/cpp/formats/wav/wav_info_fields.cpp` — Implements conversion and validation for WAV INFO metadata fields.
- `lib/src/main/cpp/formats/wav/wav_info_fields.h` — Declares WAV INFO field mappings and conversion helpers.

### C++ jni

- `lib/src/main/cpp/jni/aiff_properties_jni.cpp` — Constructs the detached AIFF audio-properties Java DTO and copies the raw compression identifier into a JNI byte array.
- `lib/src/main/cpp/jni/ape_file_jni.cpp` — Transports Monkey's Audio source tag-presence and technical-property snapshots through JNI.
- `lib/src/main/cpp/jni/ape_items_jni.cpp` — Implements bounded JNI snapshots and mutations for APE items and footer information.
- `lib/src/main/cpp/jni/artwork_jni.cpp` — Implements JNI transport for common embedded-artwork metadata and payloads.
- `lib/src/main/cpp/jni/asf_attributes_jni.cpp` — Enforces cumulative metadata/artwork budgets and exact-name consistency while converting multivalue mutation inputs from Java.
- `lib/src/main/cpp/jni/asf_properties_jni.cpp` — Constructs the detached ASF audio-properties Java DTO.
- `lib/src/main/cpp/jni/audio_properties_jni.cpp` — Implements JNI transport for common audio-property snapshots.
- `lib/src/main/cpp/jni/backend_jni.cpp` — Exposes native backend identity and linked TagLib version information to Java.
- `lib/src/main/cpp/jni/dsdiff_chunk_jni.cpp` — Implements JNI transport for DSDIFF chunk snapshots and bounded payload reads.
- `lib/src/main/cpp/jni/dsdiff_properties_jni.cpp` — Implements JNI transport for DSDIFF-specific audio properties.
- `lib/src/main/cpp/jni/dsf_properties_jni.cpp` — Constructs the detached DSF DTO using primitive JNI fields.
- `lib/src/main/cpp/jni/flac_picture_jni.cpp` — Implements JNI transport for FLAC picture metadata and detached picture payloads.
- `lib/src/main/cpp/jni/id3_jni.cpp` — Implements JNI transport for ID3 tag, frame, and genre operations.
- `lib/src/main/cpp/jni/matroska_attachments_jni.cpp` — Transports metadata-only attachment DTOs and one bounded binary payload per extraction request.
- `lib/src/main/cpp/jni/matroska_chapters_jni.cpp` — Transports nested edition/chapter/display DTO arrays through JNI with bounded counts, strings, and raw 64-bit UID preservation.
- `lib/src/main/cpp/jni/matroska_inspection_jni.cpp` — Transports a selected bounded EBML binary payload as a fresh byte array without adding payload bytes to structural snapshots.
- `lib/src/main/cpp/jni/matroska_properties_jni.cpp` — Transports the detached Matroska properties record through a bounded JNI constructor.
- `lib/src/main/cpp/jni/matroska_tags_jni.cpp` — Transports text/binary values, target/language metadata, and unsigned 64-bit UID bit patterns through detached Java DTOs.
- `lib/src/main/cpp/jni/mp4_atoms_jni.cpp` — Transports atom hierarchy records and bounded leaf payloads through JNI.
- `lib/src/main/cpp/jni/mp4_chapters_jni.cpp` — Implements bounded JNI chapter snapshots and title/start-time input transport.
- `lib/src/main/cpp/jni/mp4_items_jni.cpp` — Implements JNI snapshots and mutations for MP4 items with bounded array transport and detached Java DTOs.
- `lib/src/main/cpp/jni/mp4_properties_jni.cpp` — Transports MP4-specific audio properties and live MP4 tag presence through detached JNI values.
- `lib/src/main/cpp/jni/mpc_properties_jni.cpp` — Constructs the detached Musepack DTO using primitive JNI fields.
- `lib/src/main/cpp/jni/ogg_flac_jni.cpp` — Implements JNI transport for Ogg FLAC metadata and stream information.
- `lib/src/main/cpp/jni/property_jni.cpp` — Implements JNI transport for common PropertyMap values and write results.
- `lib/src/main/cpp/jni/publish_jni.cpp` — Implements JNI entry points for local and content-provider publication.
- `lib/src/main/cpp/jni/riff_chunk_jni.cpp` — Constructs bounded detached chunk DTOs and transports individual payloads as byte arrays.
- `lib/src/main/cpp/jni/session_jni.cpp` — Propagates scan-budget exhaustion from probes and parser construction as a resource-limit failure.
- `lib/src/main/cpp/jni/shorten_properties_jni.cpp` — Transports Shorten-specific technical properties through the detached JNI DTO.
- `lib/src/main/cpp/jni/tag_jni.cpp` — Implements JNI transport for common tag and tag-family operations.
- `lib/src/main/cpp/jni/tracker_properties_jni.cpp` — Transports the four tracker property records through separate JNI constructors without retaining TagLib property objects.
- `lib/src/main/cpp/jni/tta_properties_jni.cpp` — Constructs the detached TrueAudio JNI DTO.
- `lib/src/main/cpp/jni/wav_broadcast_jni.cpp` — Transports broadcast presence, BEXT bytes, and iXML UTF-8 text between native code and Java.
- `lib/src/main/cpp/jni/wav_info_jni.cpp` — Creates bounded detached JNI field snapshots and transports exact-ID reads and mutations.
- `lib/src/main/cpp/jni/wav_properties_jni.cpp` — Transports the detached WAVE technical-properties record through its package-private Java DTO.
- `lib/src/main/cpp/jni/wavpack_properties_jni.cpp` — Transports WavPack-specific technical properties through the detached JNI DTO.

### C++ operations

- `lib/src/main/cpp/operations/aiff_properties_operations.cpp` — Reads `RIFF::AIFF::Properties`, validates the fixed-width compression identifier and bounded compression name, detaches AIFF-specific values, and verifies the checked stream.
- `lib/src/main/cpp/operations/ape_file_operations.cpp` — Reads APE::File source tag-presence flags and detached APE::Properties values for Monkey's Audio sessions.
- `lib/src/main/cpp/operations/ape_item_operations.cpp` — Implements APE item enumeration, lookup, mutation, removal, footer snapshots, read-only enforcement, and resource-budget checks on `NativeSession`.
- `lib/src/main/cpp/operations/asf_attribute_operations.cpp` — Preflights complete ASF attribute snapshots and exact-name reads against aggregate metadata, text-field, container, and artwork budgets before copying values into native DTO collections.
- `lib/src/main/cpp/operations/asf_properties_operations.cpp` — Reads `ASF::Properties`, normalizes unsupported bit depth/codec values, bounds codec text, and verifies the checked stream.
- `lib/src/main/cpp/operations/complex_property_operations.cpp` — Prevents common `PICTURE` writes from overwriting an opaque/uninterpretable MP4 `covr`; explicit empty collection writes remain an intentional removal.
- `lib/src/main/cpp/operations/complex_transport_budget.h` — Defines aggregate limits for nested complex metadata values crossing the JNI boundary.
- `lib/src/main/cpp/operations/dsdiff_chunk_operations.cpp` — Scans bounded root and immediate PROP/DIIN/DST child chunks, preserves the stream position, and reads opaque payloads under metadata/single-read/scan budgets.
- `lib/src/main/cpp/operations/dsdiff_properties_operations.cpp` — Reads bit depth and sample count from `DSDIFF::Properties`.
- `lib/src/main/cpp/operations/dsf_properties_operations.cpp` — Reads the six public `DSF::Properties` measurements and verifies the checked stream.
- `lib/src/main/cpp/operations/matroska_attachment_operations.cpp` — Enumerates metadata-only attachment snapshots, validates independent count/byte/text budgets, reads one selected deferred payload, and performs guarded add/replace/remove operations.
- `lib/src/main/cpp/operations/matroska_chapter_operations.cpp` — Reads direct Matroska chapter editions and performs guarded in-session chapter collection replacement using TagLib's public Chapter APIs and configured resource budgets.
- `lib/src/main/cpp/operations/matroska_inspection_operations.cpp` — Converts validated TagLib track, cue, SeekHead, and Segment EBML snapshots into detached records and enforces per-element/cumulative binary payload read budgets.
- `lib/src/main/cpp/operations/matroska_properties_operations.cpp` — Reads document type/version, codec identifier, Segment title, and bit depth into a detached record under existing text and metadata budgets.
- `lib/src/main/cpp/operations/matroska_tag_operations.cpp` — Reads flat direct-child `Matroska::SimpleTag` records and implements bounded add, replace, indexed remove, and clear operations through the public Tag API.
- `lib/src/main/cpp/operations/mp4_atom_operations.cpp` — Implements read-only atom snapshots, session-generation tokens, Working Copy invalidation, and payload-read validation on `NativeSession`.
- `lib/src/main/cpp/operations/mp4_chapter_operations.cpp` — Connects chapter parsing/staging to the native session and invalidates the write state after partial mutation failure.
- `lib/src/main/cpp/operations/mp4_item_operations.cpp` — Implements MP4 item enumeration, lookup, handler inspection, mutation, removal, and metadata/artwork/container budget enforcement on `NativeSession`.
- `lib/src/main/cpp/operations/mp4_properties_operations.cpp` — Exposes detached `MP4::Properties` snapshots and `hasMP4Tag()`, and validates MP4 atom structure before stripping the `meta`/`ilst` and standalone `stem` structures.
- `lib/src/main/cpp/operations/mpc_properties_operations.cpp` — Reads the public `MPC::Properties` stream version, frame/sample counts, and ReplayGain measurements.
- `lib/src/main/cpp/operations/publish_operations.cpp` — Implements guarded publication of a saved Working Copy to a destination descriptor or provider.
- `lib/src/main/cpp/operations/publish_operations.h` — Declares native publication operations and their result contract.
- `lib/src/main/cpp/operations/read_operations.cpp` — Exposes tracker `Mod::Tag` common properties through the generic metadata snapshot; tracker complex properties remain unsupported.
- `lib/src/main/cpp/operations/riff_chunk_operations.cpp` — Validates chunk IDs, order, offsets, effective sizes, padding and payload limits; restores the TagLib stream position after each payload read.
- `lib/src/main/cpp/operations/save_operations.cpp` — Implements save behavior, including byte-preserving Matroska handling and guarded metadata writes.
- `lib/src/main/cpp/operations/shorten_properties_operations.cpp` — Reads validated Shorten version, file-type code, bit depth, and unsigned sample-frame properties from the public `Shorten::Properties` API.
- `lib/src/main/cpp/operations/tag_operations.cpp` — Enables the intrinsic `TRACKER_METADATA` family snapshot and family-scoped property mutations; separate tag creation remains rejected.
- `lib/src/main/cpp/operations/tracker_properties_operations.cpp` — Converts format-specific tracker audio properties into detached native records.
- `lib/src/main/cpp/operations/tta_properties_operations.cpp` — Reads `TrueAudio::Properties` and exposes only fields parsed by TagLib 2.3.2.
- `lib/src/main/cpp/operations/wav_broadcast_operations.cpp` — Implements WAV-only BEXT/iXML payload access, validated mutation, and effective presence reporting.
- `lib/src/main/cpp/operations/wav_info_operations.cpp` — Implements bounded INFO enumeration/lookup and validated create/replace/removal with mutation postconditions.
- `lib/src/main/cpp/operations/wav_properties_operations.cpp` — Reads public `RIFF::WAV::Properties` getters, validates parser type, and verifies the checked stream.
- `lib/src/main/cpp/operations/wavpack_properties_operations.cpp` — Reads detached WavPack version, bit depth, lossless/DSD mode, and sample-frame properties from the public `WavPack::Properties` API.
- `lib/src/main/cpp/operations/write_operations.cpp` — Routes generic common-property replacement, update, merge, and removal through the existing TagLib tracker property-map implementation while protecting derived tracker names.
- `lib/src/main/cpp/operations/write_operations.h` — Declares grouped metadata mutation operations executed against a native session.

### C++ session

- `lib/src/main/cpp/session/native_session.cpp` — Implements native session state, format access, mutation eligibility, and lifecycle behavior.
- `lib/src/main/cpp/session/native_session.h` — Declares native session state, parser ownership, resource budgets, operation APIs, and lifecycle controls.
- `lib/src/main/cpp/session/parser_factory.cpp` — Orders native parser admission and performs bounded signature/structure probes for DSDIFF, IT, S3M, XM, and explicit-marker MOD files before constructing their TagLib parsers.
- `lib/src/main/cpp/session/parser_factory.h` — Declares the controlled TagLib parser factory and format-admission interface.
- `lib/src/main/cpp/session/session_handle.cpp` — Implements native session-handle lookup, ownership, and lifecycle synchronization.
- `lib/src/main/cpp/session/session_handle.h` — Declares the native session-handle registry and lifecycle contract.
- `lib/src/main/cpp/session/session_types.h` — Appends stable native format identifiers for DSDIFF, MOD, IT, S3M, and XM.

### C++ transport

- `lib/src/main/cpp/transport/complex_property.cpp` — Converts TagLib complex-property values into detached native transport records.
- `lib/src/main/cpp/transport/complex_property.h` — Declares conversion between TagLib complex properties and detached native values.
- `lib/src/main/cpp/transport/complex_property_input.cpp` — Validates and converts detached complex-property inputs before TagLib mutation.
- `lib/src/main/cpp/transport/jni_dto_builders.cpp` — Builds detached Java DTO objects from native snapshots with checked JNI field access.
- `lib/src/main/cpp/transport/jni_dto_builders.h` — Declares builders for the Java DTOs used by the JNI transport layer.
- `lib/src/main/cpp/transport/native_dtos.h` — Defines detached native data-transfer records used to carry metadata and audio-property snapshots through JNI.

## Android instrumentation tests

### Instrumentation assets

- `lib/src/androidTest/AndroidManifest.xml` — Declares the manifest components required by the library instrumentation tests.
- `lib/src/androidTest/assets/README.md` — Records the provenance and intended use of the Android instrumentation fixture.
- `lib/src/androidTest/assets/has-tags.m4a` — Provides a small MP4 fixture with existing tags and artwork for instrumentation tests.

### Instrumentation test sources

- `lib/src/androidTest/java/io/github/jub0h/taglib/android/internal/JniLifecycleInstrumentationTest.java` — Represents the detached jni lifecycle instrumentation test data transferred between native C++ and Kotlin through JNI.
- `lib/src/androidTest/java/io/github/jub0h/taglib/android/publication/AndroidSourceAccessInstrumentationTest.java` — Exercises Android integration behavior for androidsourceaccess.
- `lib/src/androidTest/java/io/github/jub0h/taglib/android/publication/PublicationConcurrencyInstrumentationTest.java` — Exercises Android integration behavior for publicationconcurrency.
- `lib/src/androidTest/java/io/github/jub0h/taglib/android/publication/TestDocumentsProvider.java` — Provides a test Android provider or receiver used by the instrumentation suites (TestDocumentsProvider).
- `lib/src/androidTest/java/io/github/jub0h/taglib/android/publication/TestPublicationPermissionReceiver.java` — Provides a test Android provider or receiver used by the instrumentation suites (TestPublicationPermissionReceiver).
- `lib/src/androidTest/java/io/github/jub0h/taglib/android/publication/TestPublicationProvider.java` — Provides a test Android provider or receiver used by the instrumentation suites (TestPublicationProvider).
- `lib/src/androidTest/java/io/github/jub0h/taglib/android/publication/WritePreservationInstrumentationTest.java` — Exercises Android integration behavior for writepreservation.

## Native host tests

### Native test infrastructure

- `tests/native/CMakeLists.txt` — Builds the host-native regression, format-matrix, complex-structure, and optional fuzz targets.
- `tests/native/README.md` — Explains the native test suite, coverage boundaries, fuzzing campaigns, and local execution commands.
- `tests/native/complex_structures_main.cpp` — Exercises format-specific metadata structures and save/reopen behavior using isolated fixtures.
- `tests/native/format_matrix_main.cpp` — Checks the basic parser and metadata behavior of the supported format families.
- `tests/native/fuzz/api_sequence_fuzzer.cpp` — Fuzzes bounded TagLib FileRef read, mutation, save, and reopen sequences on isolated copies.
- `tests/native/fuzz/parser_fuzzer.cpp` — Provides the format-selected libFuzzer entry point for parser input campaigns.
- `tests/native/fuzz/stream_fault_fuzzer.cpp` — Fuzzes checked-stream behavior with bounded reads, seeks, and injected I/O failures.
- `tests/native/generate_corpus.py` — Generates deterministic malformed and boundary audio fixtures plus format-specific fuzz seed corpora.
- `tests/native/parser_test_support.cpp` — Implements shared parser fixture and checked-stream test helpers.
- `tests/native/parser_test_support.h` — Declares helpers for constructing and exercising TagLib parsers over test streams.
- `tests/native/regression_main.cpp` — Runs deterministic malformed-input and checked-stream regression cases.

## Project documentation

### Documentation

- `docs/architecture/FILES.md` — Maintains this source-of-truth inventory of project files and their responsibilities.
