# TagLib 2.3.2 — Format Capability Matrix

## 1. Purpose and scope

This document audits the 22 format families named by the TagLib-Android coverage roadmap. It records the status of each operation at three independent layers:

1. **TagLib 2.3.2** — the upstream format implementation and its public C++ API.
2. **Native binding (C++/JNI)** — parser admission, native dispatch, and operations actually transported through `NativeBridge`.
3. **Public Kotlin API** — operations callers can invoke through the public Kotlin surface.

A capability at one layer does not imply availability at the next layer. In particular, a public TagLib header, compiled source file, or Kotlin enum value does not establish that the Android parser admits the format or exposes the operation.

This is a source-level audit of the supplied TagLib `v2.3.2` source and the current repository snapshot. It is not a runtime conformance test and does not claim that every valid or malformed media file will behave identically.

## 2. Status vocabulary

| Status | Meaning |
|---|---|
| `IMPLEMENTADO` | The layer has a concrete implementation for the operation. This does not guarantee success for every file. |
| `PARCIAL` | Only a subset, read-only form, conditional form, or normalized/common representation is available. The limitation is described in the format notes. |
| `NO IMPLEMENTADO` | No corresponding operation is connected or exposed at this layer. |
| `NO APLICA` | The operation is not part of the format's relevant model. |
| `LIMITACIÓN DE TAGLIB` | TagLib 2.3.2 itself does not implement the operation or explicitly rejects it. |

The matrix abbreviations are `I`, `P`, `N`, `A`, and `L`, respectively. For compactness, `N` means `NO IMPLEMENTADO` and `L` means `LIMITACIÓN DE TAGLIB`.

### 2.1 Operation columns

| Code | Roadmap operation | Audit interpretation |
|---|---|---|
| `DET` | Detection | Format recognition/admission. At the TagLib layer this means a concrete recognition mechanism exists; at the binding layer it means `createParser()` dispatches to it. |
| `GR` | Generic metadata read | `File::properties()` / common `Tag` representation. |
| `GW` | Generic metadata write | `File::setProperties()` and the format's ability to apply common properties. |
| `TF` | Tag families | Identification of concrete tag families present, not merely the generic `tag()` pointer. |
| `SP` | Specific tags | Typed access to format-specific frames, items, attributes, comments, or tag structures. |
| `AP` | Audio properties | Technical properties supplied by the format's `AudioProperties` implementation. |
| `CP` | Complex structures | Format-specific structures beyond the common text map, such as frames, items, metadata blocks, atoms, chunks, EBML elements, or module data. |
| `AW` | Artwork | Embedded picture/cover-art operations, distinguishing read and write where necessary. |
| `CH` | Chapters | Chapter structures and chapter operations. |
| `AT` | Attachments | Embedded files/attachments distinct from artwork. |
| `BC` | Blocks / atoms / chunks | Direct container-level metadata structure access. |
| `SS` | Save / strip | Persistence and selective or complete metadata removal. |
| `UP` | Unknown-data preservation | Preservation/reporting/removal of metadata that cannot be represented as common properties. |
| `RS` | Restrictions | Material limitations, conditional behavior, or operations that are not supported. |

`CP`, `AW`, and `BC` overlap intentionally: for example, a FLAC picture is both artwork and a metadata block, while a Matroska attachment may contain artwork but is represented by the attachment model. They are separate roadmap questions, not interchangeable claims.

## 3. Current TagLib-Android binding baseline

### 3.1 Parser admission

The current `createParser()` in `lib/src/main/cpp/session/parser_factory.cpp` admits all 22 roadmap format families. MP4 uses the project `Mp4ItemFactory`; WAV uses the project `InspectableWavFile` subclass to expose TagLib's protected read-only RIFF chunk accessors while retaining the `RIFF::WAV::File` base type. DSDIFF and tracker formats use upstream parser classes only after bounded format-specific probes; other admitted formats use their upstream parser recognizers.

- `Matroska::File` (`isSupported(IOStream*)`, with a session-selected bounded read style)
- `DSDIFF::File` (bounded FRM8/DSD signature and exact root-size probe)
- `DSF::File`
- `MPC::File`
- `TrueAudio::File`
- `Ogg::Speex::File`
- `Ogg::Opus::File`
- `Ogg::Vorbis::File`
- `Ogg::FLAC::File`
- `Shorten::File`
- `WavPack::File`
- `FLAC::File`
- `MP4::File` (project `Mp4ItemFactory`)
- `APE::File`
- `ASF::File`
- `RIFF::WAV::File` (project `InspectableWavFile`)
- `RIFF::AIFF::File`
- `IT::File` (bounded `IMPM` header and offset-table probe)
- `S3M::File` (bounded `SCRM` header and pointer-table probe)
- `XM::File` (bounded Extended Module/stripped-XM header probe)
- `Mod::File` (explicit 31-sample marker and pattern-layout probe)
- `MPEG::File`

The Kotlin `AudioFormat` enum declares the tracker formats and includes both `DSDIFF` and `MATROSKA`; their native enum values and parser routes are connected. Matroska uses TagLib's EBML signature check and captures a configurable read style in the session. The current binding admits all 22 roadmap formats.

### 3.2 Public Kotlin and JNI operations

The current public Kotlin surface exposes:

- Common textual properties and multi-value properties through `AudioTag.properties()`.
- Common-property replacement through `AudioTag.setProperties()`.
- Explicit removal of selected unsupported-data identifiers through `removeUnsupportedProperties()`.
- The convenience properties title, artist, album, comment, genre, year, and track.
- A detached common audio-property snapshot: duration, bitrate, sample rate, and channels.
- A detached Matroska-specific audio snapshot: EBML document type/version, first recognized audio CodecID, Segment title, and bit depth; Matroska read style is configurable at open and write style is represented by a guarded save overload.
- Detached tracker-specific property snapshots for MOD, IT, S3M, and XM, including every format-specific getter in the corresponding TagLib `Properties` class; tracker channel counts remain in the common audio-property snapshot.
- Detached artwork metadata and bytes, plus common artwork mutation operations where the active format has a verified adapter.
- Format information, a MIME type, granular capability sets, and detected tag-family identifiers.
- The linked TagLib runtime version and configured TagLib-Android binding version, independently of an open session.
- Optional structured diagnostics attached to native-originated typed exceptions, including the stable error category, native code, operation label, optional errno, and measured resource-limit values.
- Detached cumulative per-session stream, container, decompression, and artwork-transfer metrics through `TagSession.ioMetrics`; these counters do not claim to measure total TagLib heap usage or uninstrumented work.
- ID3v1 and ID3v2 details, ordered frame snapshots, generic frame mutation, and explicit ID3v2 versioned saving and guarded format-specific ID3v2 stripping.
- Typed APE item snapshots, case-insensitive lookup, typed text/binary/locator/reserved values, read-only-aware create/replace/remove, and APE footer snapshots for MPEG, APE, MPC, and WavPack.
- Typed MP4 item snapshots, ItemFactory handler lookup, create/replace/remove, and raw opaque payload transport, including the standalone STEM byte payload.
- Ordered MP4 `covr` cover-art snapshots, complete replacement, append, indexed replacement/removal, and explicit removal using the native `MP4::CoverArt::Format` values.
- Independent Nero and QuickTime chapter snapshots, selected-system replacement/removal, and derived chapter durations.
- MP4-specific audio properties (`bitsPerSample`, encryption state, codec classification and codec FourCC) and live `hasMP4Tag()` inspection.
- Guarded MP4 metadata removal using TagLib `MP4::File::strip(MP4)`, including its standalone STEM removal behavior.
- Save and publication operations through the session API.

The five formats admitted in phase 4.15.1 initially exposed only common audio properties and format identity. Phase 4.15.2 adds DSDIFF common and family-scoped metadata, embedded ID3v2 operations, DIIN title/artist access, selective tag stripping, DSDIFF-specific properties, and bounded read-only chunk inspection/payload reads. Phase 4.15.3 adds the common `TRACKER_METADATA` family to MOD, IT, S3M, and XM, including narrow common-property read/write and TagLib-backed save behavior. Phase 4.15.4 adds detached format-specific property snapshots for all four tracker formats. Pattern, instrument, sample, and effect structures remain outside the current binding. Phase 4.16.1 admits Matroska and exposes public `Matroska::Properties` measurements; phase 4.16.2 adds common PropertyMap reads and flat direct-child SimpleTag operations; phase 4.16.3 adds direct chapter editions/chapters/displays; and phase 4.16.4 adds metadata-only attachment enumeration, bounded selected-payload reads, guarded attachment create/replace/remove, and read-only artwork extraction for image MIME attachments. `MatroskaReadStyle` defaults to bounded FAST scanning, while AVERAGE and ACCURATE are explicit opt-ins. `MatroskaWriteStyle` reaches the upstream serializer only for a guarded source with no pre-existing Tags, Chapters, Attachments, or other complex elements, including empty structural blocks; otherwise save remains byte-preserving. Tag families, nested SimpleTags, nested ChapterAtom structures, Segment/Info internals, raw TimestampScale, typed EBML payload snapshots, VINT/range validation, and separately budgeted single-binary-element reads are available after phases 4.16.5 and 4.16.6; arbitrary EBML mutation and lossless unknown-element rewriting remain outside the binding. Existing source Attachments remain read-only for mutation. Typed operations for FLAC metadata blocks, AIFF chunk traversal, and arbitrary DSDIFF chunk replacement/removal also remain outside the current binding. Shorten exposes its parsed technical properties and an empty read-only tag stub only; it does not provide a persisted metadata family. AIFF ID3v2 presence, frame operations, versioned save, selective strip, and AIFF-specific technical properties are available through the existing ID3v2 adapter and the AIFF properties snapshot; this does not expose AIFF INFO, BEXT, or iXML metadata, which TagLib 2.3.2 does not provide through its public AIFF API. WAV top-level RIFF chunk enumeration and individually bounded payload reads are available through a read-only API. ASF typed attributes/pictures and MP4 atom hierarchy inspection are available through detached bounded APIs; generic MP4 atom mutation remains unavailable.

The binding transports two independently calculated capability sets:

- `formatCapabilities()` reports operations supported by an admitted format through the current public API. It includes common reads, multi-value property transport, common writes where supported, normalized artwork reads, embedded-picture operations for formats with verified mutation adapters, Matroska metadata-only attachment reads and guarded attachment writes, APE item operations for MPEG, APE, MPC, and WavPack, Monkey's Audio file-info and technical-properties reads for APE only, ASF-specific technical-properties reads for ASF, AIFF-specific technical-properties reads for AIFF, DSF-specific technical-properties reads for DSF, Musepack-specific technical-properties reads for MPC, TrueAudio-specific technical-properties reads for TTA, WavPack-specific technical-properties reads for WavPack, Shorten-specific technical-properties reads for Shorten, format-specific MOD/IT/S3M/XM property reads for their respective tracker parsers, RIFF INFO and BEXT/iXML payload operations for WAV, plus WAV RIFF chunk inspection and WAVE-specific technical-property reads, Matroska attachment metadata/payload reads and guarded attachment writes, and MP4-specific item, chapter, atom-read, advanced-audio-properties, and metadata-removal operations for their respective formats. DSDIFF exposes common metadata, DIIN/ID3v2 tag-family operations, embedded ID3v2 artwork, DSDIFF-specific audio properties, and read-only chunk inspection. MOD, IT, S3M, and XM expose `COMMON_TAG_READ` and `COMMON_TAG_WRITE`; the tag map is limited to `TITLE`, `COMMENT`, and (for XM) `TRACKERNAME`. They do not advertise multivalue-property, artwork, tag-create, or strip capabilities.
- `sessionCapabilities()` reports operations enabled by the opened session. APE item reads, Monkey's Audio file-info/properties reads, ASF, AIFF, DSF, MPC, TTA, WavPack, Shorten, MOD, IT, S3M, and XM technical-properties reads, RIFF INFO, WAV broadcast-metadata, RIFF chunk, and WAVE audio-property reads, MP4 item reads, MP4 chapter/atom/advanced-audio-properties reads, and embedded-picture reads are available in read-only or writable sessions when supported; APE/MP4 item mutations, RIFF INFO and WAV broadcast-metadata mutations, MP4 and Matroska chapter mutations, Matroska SimpleTag/common writes and attachment create/replace/remove, and embedded-picture writes are included only when the session has an eligible writable Working Copy. DSDIFF sessions expose the same common metadata reads and Working Copy writes as its format capabilities, plus DSDIFF properties and chunk reads; embedded-picture writes require a writable session. Tracker sessions expose the matching format-specific property read capability and `COMMON_TAG_READ` in read-only and writable sessions, and `COMMON_TAG_WRITE` only with a writable Working Copy. Their shared map remains limited to `TITLE`/`COMMENT` and XM `TRACKERNAME`.
- Kotlin exposes `capabilities` as the intersection of those sets, so a writable-session condition cannot make another format advertise MP4 operations and a format-level write capability cannot appear on a read-only session.

The dedicated APE item API is advertised through `APE_ITEMS_READ`, `APE_ITEMS_CREATE`, `APE_ITEMS_WRITE`, and `APE_ITEMS_REMOVE` for MPEG, APE, MPC, and WavPack; mutation identifiers are included only for writable sessions. Monkey's Audio `APE::File` snapshots are advertised separately through `APE_FILE_INFO_READ` and `APE_AUDIO_PROPERTIES_READ`, and only for the APE parser. ASF technical-property snapshots use `ASF_AUDIO_PROPERTIES_READ`, advertised only for ASF and available in read-only sessions. WAV RIFF INFO fields use `RIFF_INFO_FIELDS_READ`, `RIFF_INFO_FIELDS_CREATE`, `RIFF_INFO_FIELDS_WRITE`, and `RIFF_INFO_FIELDS_REMOVE`; read is available in read-only sessions, while mutations require a writable session. WAV BEXT/iXML metadata uses `WAV_BROADCAST_METADATA_READ`, `WAV_BROADCAST_METADATA_CREATE`, `WAV_BROADCAST_METADATA_WRITE`, and `WAV_BROADCAST_METADATA_REMOVE`; reads are available in read-only sessions, while mutations require a writable session. Top-level RIFF chunk inspection uses `RIFF_CHUNKS_READ`, available in both read-only and writable WAV sessions, with no generic chunk mutation capabilities. Matroska chapter editions use `CHAPTERS_READ` in every Matroska session; `CHAPTERS_WRITE`, `CHAPTERS_CREATE`, and `CHAPTERS_REMOVE` are present only when the session passes the same complete-scan, no-pre-existing-Tags/complex-elements, writable-Working-Copy gate used for Matroska SimpleTag writes. The public chapter model is limited to TagLib's direct editions, chapters, and display strings; existing source Chapters blocks remain read-only because TagLib's renderer cannot preserve nested ChapterAtom children and unknown EBML references.

The dedicated MP4 item API is advertised through `MP4_ITEMS_READ`, `MP4_ITEMS_CREATE`, `MP4_ITEMS_WRITE`, and `MP4_ITEMS_REMOVE`. The specialized `covr` cover-art API is implemented through the typed item transport and existing embedded-picture capabilities. MP4 chapters use `CHAPTERS_READ`, `CHAPTERS_WRITE`, `CHAPTERS_CREATE`, and `CHAPTERS_REMOVE`; mutation identifiers are present only for writable sessions. Bounded atom inspection uses `MP4_ATOMS_READ` at the format and session levels; it has no write/create/remove capability. MP4 properties use `ADVANCED_PROPERTIES_READ`; `FORMAT_SPECIFIC_METADATA_REMOVE` is available for writable MP4 sessions. STEM remains an opaque byte value, not a structured stem/channel model.

### 3.3 Common save and preservation behavior

For metadata-enabled admitted formats, common metadata mutation requires a writable Working Copy, a non-null common tag, and a format other than Shorten. DSDIFF joined the metadata-enabled formats in Phase 4.15.2: common `File::setProperties()` writes use TagLib's embedded ID3v2 tag, family-scoped DIIN and ID3v2 writes target their concrete tags, ID3v2 artwork is kept within APIC, and tag strip uses TagLib's DSDIFF-specific operations. MOD, IT, S3M, and XM now expose the intrinsic common `TRACKER_METADATA` map with limited TagLib-backed writes and concrete `File::save()` behavior; their format-specific property snapshots are implemented in phase 4.15.4, while pattern, instrument, sample, and effect structures remain unavailable. Partial common-property writes are reported through `TagWriteResult.unhandledProperties`; capability availability does not promise that every supplied property is accepted. `saveAndVerify()` invokes TagLib `save()`, synchronizes the Working Copy, reopens it through the parser, and validates that the format and audio properties remain readable. It also performs explicit FLAC/Ogg FLAC preflight checks to avoid known metadata-block loss cases.

The binding reads `File::properties()` and its `unsupportedData()`, and exposes explicit removal of selected unsupported-data entries. This is not a universal promise that every unknown frame, item, block, atom, or chunk is preserved by every format writer.

## 4. Format matrix — TagLib 2.3.2

The following table records upstream capability, independently of whether TagLib-Android currently connects it. Format-specific details and caveats follow in Section 6.

| Format | DET | GR | GW | TF | SP | AP | CP | AW | CH | AT | BC | SS | UP | RS |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| MPEG | I | I | I | I | I | I | I | I | I | P | A | I | P | P |
| FLAC | I | I | I | I | I | I | I | I | A | A | I | I | P | P |
| Ogg Vorbis | I | I | I | I | I | I | P | P | A | A | P | I | P | P |
| Ogg Opus | I | I | I | I | I | I | P | P | A | A | P | I | P | P |
| Ogg Speex | I | I | I | I | I | I | P | P | A | A | P | I | P | P |
| Ogg FLAC | I | I | P | I | I | I | P | P | A | A | P | P | P | L |
| MP4 | I | I | I | I | I | I | I | I | I | A | I | I | P | P |
| APE | I | I | I | I | I | I | I | P | A | A | A | I | P | P |
| ASF | I | I | I | I | I | I | I | I | A | A | A | I | P | P |
| WAV | I | I | I | I | I | I | I | P | A | A | I | I | P | P |
| AIFF | I | I | I | I | I | I | I | P | A | A | I | I | P | P |
| DSF | I | I | I | I | I | I | P | P | A | A | P | I | P | P |
| DSDIFF | I | I | I | I | I | I | I | P | A | A | I | I | P | P |
| MPC | I | I | I | I | I | I | P | P | A | A | A | I | P | P |
| TrueAudio | I | I | I | I | I | I | P | P | A | A | A | I | P | P |
| WavPack | I | I | I | I | I | I | P | P | A | A | A | I | P | P |
| Shorten | I | P | L | L | L | I | N | A | A | A | A | L | P | L |
| Matroska | I | P | P | N | P | I | P | N | N | I | N | P | P | P |
| MOD | P | I | P | I | I | I | I | A | A | A | A | P | P | L |
| IT | P | I | P | I | I | I | I | A | A | A | A | P | P | L |
| S3M | P | I | P | I | I | I | I | A | A | A | A | P | P | L |
| XM | P | I | P | I | I | I | I | A | A | A | A | P | P | L |

**Interpretation note:** `IMPLEMENTADO` at the TagLib layer refers to an upstream C++ implementation/API family, not a guarantee that all optional metadata is present in every file. `PARCIAL` indicates that the API or implementation covers only part of the operation or that the format uses a generic representation with format-specific caveats. For Tracker modules, TagLib recognition remains partial because the file classes do not expose a static `isSupported(IOStream*)` method. The binding now supplies bounded format-specific probes: `IMPM` plus its fixed IT offset table; S3M marker bytes plus its order/pointer table; XM magic (including the documented all-zero stripped form), escape byte and header-size boundary; and explicit 31-sample MOD marker families plus active order/pattern bounds. Markerless MOD fallback is intentionally excluded.

## 5. Format matrix — current TagLib-Android JNI and Kotlin binding

This table answers a different question: what is reachable through the current Android binding. The `GR`, `GW`, and `AP` columns refer to the generic/common operations currently transported through JNI, not full typed access to each format's structures. `AW=P` means read-only normalized artwork extraction exists where the active parser supplies `PICTURE`; no artwork write API is exposed. `TF=P` means source-family presence is inferred from the non-empty fields of the intrinsic `Mod::Tag`; TagLib exposes no physical family-presence flag for tracker modules.

| Format | DET | GR | GW | TF | SP | AP | CP | AW | CH | AT | BC | SS | UP | RS |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| MPEG | I | I | I | I | I | P | I | P | N | N | N | I | P | P |
| FLAC | I | I | I | I | N | P | P | P | N | N | N | I | P | P |
| Ogg Vorbis | I | I | I | P | N | P | N | P | N | N | N | I | P | P |
| Ogg Opus | I | I | I | P | N | P | N | P | N | N | N | I | P | P |
| Ogg Speex | I | I | I | P | N | P | N | P | N | N | N | I | P | P |
| Ogg FLAC | I | I | I | P | N | P | N | P | N | N | N | P | P | P |
| MP4 | I | I | I | P | I | P | I | P | N | A | N | I | P | P |
| APE | I | I | I | I | I | P | I | P | N | N | N | I | P | P |
| ASF | I | I | I | P | I | P | I | I | N | N | N | I | P | P |
| WAV | I | I | I | I | I | P | N | P | N | N | N | I | P | P |
| AIFF | I | I | I | P | N | P | N | P | N | N | N | I | P | P |
| DSF | I | I | I | P | N | P | N | P | N | N | N | I | P | P |
| DSDIFF | I | I | I | I | I | I | P | P | A | A | P | I | P | P |
| MPC | I | I | I | I | I | P | I | P | N | N | N | I | P | P |
| TrueAudio | I | I | I | I | N | P | N | P | N | N | N | I | P | P |
| WavPack | I | I | I | I | I | P | I | P | N | N | N | I | P | P |
| Shorten | I | P | L | N | P | I | N | N | N | N | N | L | P | L |
| Matroska | I | P | P | N | P | P | P | P | P | P | N | P | P | P |
| MOD | I | I | I | P | N | I | N | A | A | A | N | N | N | P |
| IT | I | I | I | P | N | I | N | A | A | A | N | N | N | P |
| S3M | I | I | I | P | N | I | N | A | A | A | N | N | N | P |
| XM | I | I | I | P | N | I | N | A | A | A | N | N | N | P |

For Matroska, parser admission, detached technical audio properties, common PropertyMap reads, flat direct-child SimpleTag operations, direct chapter edition/chapter/display operations, metadata-only attachment enumeration, selected-payload reads, guarded attachment mutations, per-track properties, CuePoint/CueTrackPositions, SeekHead targets, and bounded Segment EBML element inspection are implemented. Track, cue, SeekHead, and EBML inspection is read-only. Image MIME attachments are available through read-only generic artwork extraction. Mutations are restricted to complete writable sources without pre-existing Tags, Chapters, or Attachments structural elements—including empty elements—or other reported complex elements; nested SimpleTags, nested ChapterAtom structures, and source Attachment rewrites remain unavailable. The EBML snapshot is capped at 50,000 descriptors and depth 64, reports incomplete scans, exposes decoded scalar values only, and never returns binary payload bytes or live EBML objects. DSDIFF exposes common metadata, DIIN and ID3v2 families, ID3v2-backed artwork, specific audio properties, save/strip, and bounded read-only root/child chunk inspection; generic chunk replacement/removal remains unavailable. Tracker modules expose the shared common metadata family and detached MOD/IT/S3M/XM property snapshots, but no artwork, multivalue, creation, strip, or pattern/instrument/sample/effect editing capabilities. `RS=P` records these restrictions.

## 6. Format-specific findings and evidence

### 6.1 MPEG

- **TagLib:** `MPEG::File` supports ID3v1, ID3v2, and APE tags, MPEG audio properties, typed ID3v2 frames, attached-picture frames, chapter/table-of-contents frames, and save/strip operations.
- **Binding:** parser admission, generic property read/write, common audio snapshot, ID3v1/ID3v2/APE family detection, ID3v1 version/genre details and Latin-1-safe mutation, TagLib's canonical ID3v1 genre table, ID3v2 structural/frame snapshots, generic ID3v2 frame add/replace/remove, typed APE item/footer access and mutation, version-selectable ID3v2.3/2.4 save, normalized artwork read, default save, and unsupported-data reporting/removal are connected. ID3v1 selective strip remains available through the existing family operation.
- **Not exposed:** typed ID3v2 frame subclasses/semantic field editing, chapter frames, table-of-contents frames, GEOB objects, and MPEG header/Xing details. Generic binary frame operations are exposed. ID3v2 version selection is available through the explicit session save overload.
- **Classification:** generic audio properties are `PARCIAL` because Kotlin returns only duration, bitrate, sample rate, and channels, not the complete MPEG properties/header surface.

### 6.2 FLAC

- **TagLib:** `FLAC::File` supports ID3v1, ID3v2, Xiph comments, FLAC metadata blocks, `FLAC::Picture`, normalized `PICTURE` complex properties, BEXT and iXML data, and metadata save/strip operations.
- **Binding:** parser admission, common properties, tag-family presence, ID3v1 version/genre details and validated ID3v1 mutation, common audio snapshot, normalized artwork read, generic ID3v2 frame snapshots and binary mutations when an ID3v2 tag is present, and guarded save are connected.
- **Safety caveat:** the native save path checks Xiph-comment and picture/BEXT/iXML block sizes before calling `save()`; this is a guard against known upstream block-size/data-loss behavior, not a full FLAC block editing API.
- **Not exposed:** typed metadata-block enumeration/mutation, picture creation/replacement/removal, BEXT/iXML access, and typed ID3v2 frame subclasses/semantic editing. Generic binary frame operations are exposed when an ID3v2 tag is present.

### 6.3 Ogg Vorbis and Ogg Opus

- **TagLib:** each file class exposes Xiph comment properties and format-specific audio properties. Ogg page/container APIs exist, but they are not a general-purpose Android editing interface.
- **Binding:** both parsers are admitted; common properties, audio snapshots, save, and generic `PICTURE` extraction are routed through the common `File` interface.
- **Not exposed:** typed Xiph comments, Ogg page/packet operations, codec-specific property classes, and direct page/chunk editing.
- **Tag-family reporting:** current code reports `XIPH_COMMENT` only when the generic tag exists and is non-empty. This does not enumerate all possible comment packet states.

### 6.4 Ogg Speex

- **TagLib:** `Ogg::Speex::File` exposes Xiph comments and Speex-specific audio properties; the Ogg page/container layer is also available upstream.
- **Binding:** parser admission, common metadata operations, common audio snapshot, save, and normalized artwork extraction are connected through the common file interface.
- **Not exposed:** typed Xiph comment operations, Speex-specific properties beyond the common snapshot, and Ogg page/packet operations. Tag-family reporting is based on a non-empty generic tag.

### 6.5 Ogg FLAC

- **TagLib:** common Xiph comment access and save are implemented, but upstream save has a critical limitation: if the rendered comment packet exceeds the 24-bit metadata-block limit, the writer removes all pictures and retries; save can still fail.
- **Binding:** parser and generic metadata operations are connected. The native save preflight rejects an oversized rendered comment packet before invoking the upstream writer, specifically to avoid the known picture-removal path.
- **Classification:** generic write/save is `PARCIAL`, and the writer limitation is `LIMITACIÓN DE TAGLIB`. There is no typed Ogg-FLAC block/packet API in Kotlin/JNI.

### 6.6 MP4

- **TagLib:** `MP4::File`, `MP4::Tag`, item/value types, atoms, cover art, stems, Nero chapters, and QuickTime chapters are implemented in the upstream source.
- **Binding:** parser admission uses the project `Mp4ItemFactory`; common properties, common audio snapshot, MP4-specific `MP4::Properties` snapshots, live `hasMP4Tag()`, generic artwork read/write, typed `MP4::Tag::itemMap()` snapshots, handler lookup, item create/replace/remove, dedicated ordered `covr` cover-art reads and mutations, independent Nero and QuickTime chapter snapshots/replacement/removal, bounded read-only atom hierarchy snapshots, separately bounded leaf-payload reads, guarded MP4 item-list stripping, and save are connected. Chapter systems are selected explicitly and are never merged or assigned an implicit precedence. `Mp4Chapter.durationMillis` is derived from the next start time or the movie duration when reliable; it is not stored independently and is ignored on writes. The item map includes the standalone `stem` entry when present. `MP4::Item` values are transported as typed Kotlin models for booleans, signed integers, integer pairs, unsigned bytes/integers, 64-bit integers, string lists, binary lists, cover-art lists, raw STEM bytes, and opaque unknown payloads. STEM bytes are transported opaquely; TagLib 2.3.2 exposes `MP4::Stem::data()` but no parser for a structured stem manifest. `Mp4CoverArt` exposes the native format enum, image bytes, and a conventional MIME type derived from recognized enum values; MIME is not separately stored by `MP4::CoverArt` and is null for `Unknown`.
- **Unknown-item behavior:** unrecognized four-character `ilst` keys and items that TagLib cannot parse are stored as opaque raw item payloads and rendered back through the custom factory. Malformed free-form items, and parsed free-form names that cannot be represented by TagLib’s three-part colon-delimited key convention, receive a synthetic opaque key based on their atom offset while retaining their original atom payload. TagLib normalizes the `gnre` atom to its canonical `©gen` item-map key; the wrapper preserves that behavior so the generic `GENRE` property remains available. TagLib's `ItemMap` is keyed by item name, so duplicate occurrences with the same key are collapsed and cannot be guaranteed to survive as duplicates. Opaque preservation applies to `ilst` items only; phase 4.11.4 provides bounded read-only inspection of other atom structures but does not add custom-atom mutation.
- **Atom inspection:** `MP4_ATOMS_READ` is advertised for MP4 sessions. The scanner uses the checked session stream, returns detached preorder hierarchy snapshots, handles normal/extended/zero-sized boxes and UUID headers, and recognizes a bounded set of container types. `meta`, `stsd`, and `dref` receive their required prefixes; sample entries are leaves. Payload reads reject containers and `mdat` and are bounded by `maxMetadataBytes` and the stream scan budgets. Snapshot tokens are session-owned and invalidated by Working Copy mutations.
- **Properties:** `Mp4AudioProperties` exposes the common measurements plus bits per sample, encryption state, TagLib's codec enum and the original codec FourCC. Non-positive numeric measurements become null; the FourCC remains available when the codec enum is unknown.
- **Tag presence and removal:** `hasMp4Tag()` reports the current `moov/udta/meta/ilst` path. `stripTag(MP4_ITEM_LIST)` removes the `ilst` metadata and TagLib's standalone `stem` atom. Because upstream removes the complete `meta` atom, the binding rejects ambiguous or unrecognized direct children before mutation and reapplies the strip after save to prevent TagLib from recreating an empty `ilst`.
- **Not exposed:** generic atom creation, replacement, removal, in-place atom editing, and structured STEM interpretation. Nero chapters are bounded to 255 entries and 255 UTF-8 bytes per title; QuickTime titles are bounded by the 16-bit sample text length, and QuickTime writes require a readable audio track and movie duration. Malformed chapter storage is reported separately from absent storage, and mutation fails closed when the relevant atom/track or offset tables cannot be located safely. The dedicated cover-art API does not add metadata absent from `MP4::CoverArt`: description, picture category, and dimensions are not stored in `covr`.

### 6.7 APE

- **TagLib:** `APE::File` parses the Monkey's Audio format and exposes APE/ID3v1 tags, common properties, `APE::Properties`, and save/strip behavior. APEv2 is also a metadata tag family supported by MPEG, MPC, and WavPack; those formats do not use `APE::File` or `APE::Properties`. APE tags additionally expose typed items and a normalized `PICTURE` complex-property path. Binary APE items and the normalized picture view are distinct from a general-purpose attachment model.
- **Binding:** parser admission, APE and ID3v1 source-presence snapshots, APE-specific version/bit-depth/sample-frame/duration/bitrate/rate/channel properties, common properties, ID3v1 version/genre details and validated ID3v1 mutation, typed APE item snapshots/lookup/create/replace/remove, APE footer details, common audio snapshot, selective APE/ID3v1 strip, common property writes and save are connected. The dedicated `APE_FILE_INFO_READ` and `APE_AUDIO_PROPERTIES_READ` capabilities are advertised only for this parser.
- **Not exposed:** block-level APE structures and a general-purpose attachment model. Text, binary, locator, and reserved items are exposed separately from the normalized `PICTURE` view; generic artwork read must not be interpreted as complete APE artwork support.

### 6.8 ASF

- **TagLib:** ASF exposes typed attributes, tag operations, audio properties, and picture structures.
- **Binding:** parser admission, common properties, common audio snapshot, ASF-specific `bitsPerSample`, codec enum/name/description and encryption snapshot, typed enumeration/lookup and mutation for the seven TagLib-recognized ASF attribute kinds, language/stream selectors, parsed `WM/Picture` values, generic artwork extraction/mutation, and save are connected. `ASF_ATTRIBUTES_READ` and `ASF_AUDIO_PROPERTIES_READ` are available in read-only sessions; attribute mutation capabilities require a writable session. Tag-family reporting still checks whether the generic tag is non-empty before reporting `ASF_TAG`.
- **Preservation boundary:** ordinary binary values and malformed `WM/Picture` payloads are exposed as detached bytes when TagLib retains them. TagLib 2.3.2 discards attributes with unrecognized type codes during parsing, so the binding cannot preserve or report those entries. TagLib save also redistributes attributes among ASF metadata sections according to its own type/size/language/stream rules; original physical placement is not promised.
- **Not exposed:** lower-level ASF object/descriptor structures and unknown attribute type codes discarded upstream. The wrapper does not expose setters for `ASF::Properties`; TagLib treats the values as parser-derived technical information.

### 6.9 WAV

- **TagLib:** `RIFF::WAV::File` supports ID3v2 and RIFF INFO tags, audio properties, BEXT/iXML raw data access, and save/strip operations. Its `RIFF::File` base provides protected chunk enumeration, offset, 64-bit data-size, padding, identifier and payload-read methods.
- **Binding:** WAV parser admission, ID3v2/RIFF INFO family detection, common properties, common audio snapshot, detached `WavAudioProperties` (raw format ID, positive bit depth, and unsigned sample-frame count), normalized artwork read when available through the active tag, ID3v2 structural/frame snapshots and generic binary frame mutations, version-selectable ID3v2.3/2.4 save, default save, typed RIFF INFO field enumeration/exact-ID lookup/create/replace/removal, raw BEXT bytes, complete iXML UTF-8 text, live broadcast-chunk presence, complete-payload BEXT/iXML replacement/removal, top-level RIFF chunk snapshots, and individually bounded chunk payload reads are connected. `RIFF_INFO_FIELDS_READ`, `WAV_BROADCAST_METADATA_READ`, `RIFF_CHUNKS_READ`, and `WAV_AUDIO_PROPERTIES_READ` are available in read-only sessions; the corresponding RIFF INFO and broadcast create/write/remove capabilities still require a writable session.
- **Property semantics:** `formatId` preserves the signed integer returned by TagLib (`0` means unknown; common values include PCM `1`, ADPCM `2`, and IEEE floating point `3`) rather than assuming a closed format-code enum. Non-positive bit depth is null; the unsigned sample-frame count is widened to `Long` and zero is preserved without claiming that TagLib could determine the count. Common duration, bitrate, sample rate, and channels remain in `AudioProperties`.
- **Chunk semantics and limits:** Chunk identifiers retain their exact four-byte ASCII spelling, including significant spaces. `offset` is TagLib's payload-start offset, not the eight-byte chunk-header offset. `dataSize` is the effective size recorded by TagLib; its RIFF parser may clamp a declared size to the bytes available in a truncated file, so it is not a promise of the original header value. Padding is the zero-or-one byte amount TagLib detected. The `isKnown` flag identifies names explicitly handled by the WAV parser, WAV properties reader, or generic RF64/BW64 size handling; for example, a `LIST` identifier may still contain an unparsed subtype. Enumeration is bounded by the configured container item limits. Individual payload reads are bounded by `maxMetadataBytes`, `maxSingleReadBytes`, `ByteVector`'s 32-bit size ceiling, and JNI array length. RF64/BW64 `data` payloads larger than those limits cannot be transported through this API; TagLib only reads the fixed leading `ds64` fields and does not apply its size table to other chunk IDs. TagLib traverses to physical stream length and stops at the first invalid chunk name, so the snapshot is not a strict RIFF conformance validator.
- **Preservation boundary:** TagLib retains valid four-byte INFO identifiers it parses, including identifiers without a common-property mapping. Its map collapses repeated identifiers to one value (the last parsed entry), and the default string handler decodes/encodes UTF-8. BEXT is exposed as the `ByteVector` returned by TagLib; iXML is decoded into `TagLib::String` and therefore is not promised byte-exact UTF-8 round-trip. Duplicate physical BEXT/iXML chunks collapse into TagLib's single internal representation. Other RIFF chunks remain under TagLib's chunk-preservation mechanism. TagLib 2.3.2 drops a present-empty BEXT/iXML chunk on ordinary save; the binding rejects a save that would silently drop an unmodified present-empty chunk, unless the caller explicitly replaces or removes it.
- **Not exposed:** Generic chunk creation, replacement, deletion or reordering. TagLib's corresponding mutators are protected and update the stream immediately; this phase does not bypass the Working Copy save lifecycle to expose them. Structured BEXT fields, XML parsing/node editing, and typed ID3v2 frame subclasses/semantic editing also remain unavailable. RIFF INFO fields remain independent of the ID3v2 tag.

### 6.10 AIFF

- **TagLib:** `RIFF::AIFF::File` supports ID3v2 tags, AIFF audio properties, `hasID3v2Tag()`, and both default and version-selectable save operations. `RIFF::AIFF::Properties` exposes bit depth, sample-frame count, AIFF-C detection, compression identifier, and compression name.
- **Binding:** parser admission, common properties, common audio snapshot, detached AIFF/AIFF-C technical properties, normalized artwork read when available through ID3v2, ID3v2 structural/frame snapshots, generic binary frame mutations, version-selectable ID3v2.3/2.4 save, default save, physical ID3v2 presence, and selective ID3v2 stripping are connected. The tag-family detector reports `ID3V2` when the AIFF ID3v2 chunk is present; the legacy `AIFF_TAG` enum value remains reserved for source compatibility. `AIFF_AUDIO_PROPERTIES_READ` is available at format and session capability layers, including read-only sessions.
- **Save behavior:** TagLib removes both `ID3 ` and `id3 ` chunks and writes at most one rendered `ID3 ` chunk when the tag is non-empty. Other RIFF chunks remain under TagLib's RIFF rewrite implementation, but byte-for-byte whole-file preservation is not promised; duplicate ID3 chunks collapse into the single tag representation.
- **Not exposed:** AIFF INFO, BEXT, and iXML accessors (not provided by TagLib 2.3.2), AIFF chunk traversal/editing, typed ID3v2 frame subclasses/semantic editing, and arbitrary chunk mutation.

### 6.11 DSF

- **TagLib:** `DSF::File` exposes a common tag, default and version-selectable ID3v2 save, and `DSF::Properties`. The tag is ID3v2-backed; the upstream DSF parser is distinct from DSDIFF.
- **Binding:** DSF is admitted and supports common metadata operations, common audio snapshot, detached DSF-specific properties, ID3v2 structural/frame snapshots, explicit ID3v2 creation for absent-tag sources, generic binary frame mutations, version-selectable ID3v2.3/2.4 save, default save, and selective ID3v2 stripping. Generic artwork reads remain available when supplied by the tag. `DSF_AUDIO_PROPERTIES_READ` is advertised at format and session levels, including read-only sessions.
- **Presence and strip:** TagLib always constructs a tag object; `metadataOffset == 0` means no source tag, but the public `DSF::File` API has no `hasID3v2Tag()` accessor. The binding reports a source family only when the parsed frame list is non-empty, so a physically present but empty ID3v2 block cannot be distinguished. Strip snapshots frame pointers and removes each through `ID3v2::Tag::removeFrame()`. When the source was known to contain parsed frames, `DSF::File::save()` clears the metadata offset and removes the block. Empty-tag saves are skipped when no source ID3v2 frames were detected, avoiding truncation of undeclared trailing bytes; an indistinguishable physically empty block is therefore not claimed as removable.
- **Not exposed:** typed ID3v2 frame subclasses/semantic editing and generic DSF/DSDIFF chunk traversal or mutation. DSF artwork mutation is not advertised.

### 6.12 DSDIFF

- **TagLib:** `DSDIFF::File` exposes a `TagUnion` backed by ID3v2 and `DIIN::Tag`, `hasID3v2Tag()`, `hasDIINTag()`, `audioProperties()`, `save()`, `save(tags, strip, ID3v2::Version)`, and `strip(tags)`. `DSDIFF::Properties` exposes bit depth and sample count in addition to common audio properties. `DIIN::Tag` supports only title and artist. DSDIFF's root chunk list and the child lists for PROP, DIIN, and DST are parsed internally; its generic chunk removal/replacement helpers are private.
- **Build:** DSDIFF sources are included by the enabled `WITH_DSF` family gate; no TagLib source or dependency change was necessary.
- **Binding:** retains the bounded `FRM8`/`DSD ` root-header probe and exact declared-root-size check. It exposes `AudioFormat.DSDIFF`, MIME `audio/x-dsdiff`, common properties, detached `DsdiffAudioProperties`, `ID3V2` and `DIIN` family snapshots/presence/creation/mutation/strip, generic ID3v2 frame operations, ID3v2.3/2.4 versioned save, and ID3v2-backed artwork reads/writes through APIC. `DSDIFF_AUDIO_PROPERTIES_READ` and `CONTAINER_CHUNKS_READ` are available at format and session levels. `TagSession.dsdiffChunkSnapshot` returns a bounded depth-first snapshot of root chunks and immediate children within PROP, DIIN, and DST; `readDsdiffChunkData(index)` returns one opaque payload under metadata and single-read budgets.
- **DIIN semantics:** `DIIN::Tag` exposes only `TITLE` and `ARTIST`. Other standard tag getters return empty strings/zero and setters are ignored. `setProperties()` accepts one value for each supported key; additional values and other keys are returned as unhandled. DIIN artwork is not supported; artwork operations are scoped to the embedded ID3v2 tag.
- **Persistence and preservation:** default save delegates to `DSDIFF::File::save()`. Explicit `save(Id3v2WriteVersion)` selects ID3v2.3 or ID3v2.4 through `save(AllTags, StripOthers, version)`. `stripTag(ID3V2)` and `stripTag(DIIN)` use TagLib's tag-family strip flags; TagLib's `strip()` updates the Working Copy immediately. TagLib retains and rewrites its indexed root/child chunk collections while saving metadata, but duplicate ID3v2 chunks can be consolidated and byte-exact whole-file preservation is not promised.
- **Not exposed:** generic chunk replacement/removal. Although the roadmap asks for structurally validated chunk mutation, TagLib 2.3.2 declares `removeRootChunk`, `removeChildChunk`, `setRootChunkData`, and `setChildChunkData` private. Reimplementing their index/offset bookkeeping outside TagLib would risk corrupting the FORM structure, so the public chunk API is read-only. Unknown chunks are still enumerated and their payloads can be read as opaque bytes.

### 6.13 MPC (Musepack)

- **TagLib:** `MPC::File` supports parallel ID3v1 and APEv2 tags, common properties, `MPC::Properties`, and selective save/strip operations. `MPC::Properties` exposes the stream version (SV4–SV8), total frame count, sample-frame count, and track/album gain and peak values.
- **Binding:** parser admission, source-presence reporting for both tag families, explicit APEv2/ID3v1 creation through the generic tag API, common metadata read/write, ID3v1 version/genre details and validated ID3v1 mutation, common audio snapshot, typed APE item snapshots/lookup/create/replace/remove, APE footer information, selective APEv2/ID3v1 strip, default save, and detached Musepack-specific technical properties are connected. `MPC_AUDIO_PROPERTIES_READ` is available at format and session levels, including read-only sessions.
- **Parallel-tag semantics:** `MPC::File::setProperties()` updates an existing ID3v1 tag and the APEv2 tag; `MPC::File::save()` writes/updates ID3v1 and inserts or updates APE metadata before it, adjusting the ID3v1 offset. The binding uses these upstream operations rather than serializing either tag independently. Removing one tag family does not request removal of the other.
- **Property semantics:** `mpcVersion` is null when TagLib returns no positive version. `totalFrames` is preserved as a widened unsigned count; TagLib's SV8 property reader does not populate this legacy field, so it remains zero there. `sampleFrames` is widened from `unsigned long` and is null only if it cannot fit in Kotlin's signed `Long`. ReplayGain values are exposed exactly as TagLib returns them in signed Q8.8 (1/256 dB) units; zero values are preserved and TagLib supplies no separate per-measurement presence flags. Common duration, bitrate, sample rate and channel count remain in `audioProperties`.
- **Not exposed:** ID3v2 is not an MPC tag family; TagLib documents it as invalid and skips it during parsing. No custom metadata parser or APEv2/ID3v1 serializer is introduced.

### 6.14 TrueAudio

- **TagLib:** `TrueAudio::File` supports ID3v1/ID3v2 tags, physical `hasID3v1Tag()` / `hasID3v2Tag()` presence checks, selective `strip()` flags, common properties, `TrueAudio::Properties`, and default `save()`. `TrueAudio::Properties` exposes `ttaVersion()`, `bitsPerSample()`, and unsigned `sampleFrames()`.
- **Binding:** parser admission, physical ID3v1/ID3v2 presence, generic family snapshots/create/mutation/strip, ID3v1 version/genre details and validated mutation, ID3v2 structural/frame snapshots and generic binary frame mutations, normalized artwork read when available, default save, and detached `TtaAudioProperties` are connected. `TTA_AUDIO_PROPERTIES_READ` is advertised at format and session levels, including read-only sessions. The snapshot exposes the version digit and version-1 bit depth/sample-frame count; common duration, bitrate, sample rate and channels remain in `audioProperties`.
- **Parser boundary:** TagLib reads the version digit but parses bit depth and sample frames only for a complete version-1 header. The binding checks positive parsed channel count and sample rate before exposing those fields, so a short TTA1 header does not appear as an all-zero valid snapshot. A zero sample-frame count remains representable for a complete version-1 header.
- **Save restriction:** TagLib 2.3.2 provides only `TrueAudio::File::save()`; it has no `save(ID3v2::Version)` overload. Default save updates/removes the two ID3 families independently. An explicit `TagSession.save(Id3v2WriteVersion)` request is rejected for TrueAudio.
- **Not exposed:** TTA2-specific technical fields, TTA stream-header mutation/repair, caller-selectable ID3v2 versioned serialization, or typed ID3v2 frame subclasses/semantic editing.

### 6.15 WavPack

- **TagLib:** `WavPack::File` supports ID3v1 and APE tags, common properties, `WavPack::Properties`, and save/strip operations. The public properties API exposes the WavPack version, bit depth, lossless flag, DSD flag, and unsigned sample-frame count in addition to common audio properties.
- **Binding:** parser admission, ID3v1/APE family detection, common metadata operations, ID3v1 version/genre details and validated ID3v1 mutation, common audio snapshot, generic artwork read when available, typed APE item snapshots/lookup/create/replace/remove, APE footer information, selective tag stripping, save, and detached `WavPackAudioProperties` snapshots are connected. `WAVPACK_AUDIO_PROPERTIES_READ` is available at format and session levels, including read-only sessions.
- **Parallel tags:** TagLib saves the ID3v1 trailer and APE block independently. When the APE block is inserted, resized, or removed, its writer adjusts the tracked ID3v1 offset; the binding delegates to this upstream save implementation and does not serialize either family itself.
- **Not exposed:** WavPack block/metadata sub-block traversal, separate hybrid-mode/DSD-rate-shifter fields, and generic block-level metadata mutation. `sampleFrames()` is a non-null Kotlin `Long` and may be zero when TagLib cannot recover the final sample index; the API preserves the value without claiming a separate validity flag. A false `isLossless()` result does not distinguish hybrid encoding from other lossy modes.

### 6.16 Shorten

- **TagLib:** `Shorten::File` exposes an audio-property path, but its `Shorten::Tag` is explicitly documented as a stub: standard fields always read as empty/zero, setters are ignored, `properties()` returns an empty map, and `setProperties()` returns all supplied properties as unhandled. `Shorten::File::save()` is an explicit stub that logs that saving is unsupported and returns `false`.
- **Binding:** parser admission, common audio properties, and a detached `ShortenAudioProperties` snapshot are exposed. `SHORTEN_AUDIO_PROPERTIES_READ` is advertised at format and session levels, including read-only sessions. `availableTagTypes()` includes `SHORTEN_TAG`, allowing `tagSnapshots()` to expose the upstream `Shorten::Tag` as an empty read-only stub with `presentInSource = false`; `presentTagTypes` remains empty because no persisted Shorten tag family exists. The common tag property map is empty.
- **Write boundary:** `hasWritableTagSession()` explicitly excludes Shorten, and neither format nor session capabilities advertise `COMMON_TAG_WRITE`. Tag creation, common/family-scoped mutation, strip, and save remain rejected; `strippableTagTypes()` is empty. `Shorten::File::save()` always returns false.
- **Classification:** technical-property reads and the empty stub snapshot are implemented; metadata persistence remains `LIMITACIÓN DE TAGLIB`.

### 6.17 Matroska (MKV/MKA)

- **TagLib:** `Matroska::File` exposes `isSupported(IOStream*)`, a parser constructor with `AudioProperties::ReadStyle`, common file/audio-property interfaces, `save()` and `save(WriteStyle)`. Its public `Matroska::Properties` exposes `docType()`, `docTypeVersion()`, `codecName()`, `title()`, `bitsPerSample()` and the common duration/bitrate/sample-rate/channel getters.
- **Binding:** parser admission uses `Matroska::File::isSupported()` and captures `MatroskaReadStyle` per session. The default is `FAST` (TagLib's bounded initial scan); `AVERAGE` and `ACCURATE` are opt-in. `MatroskaAudioProperties` returns document type/version, codec identifier, Segment title, and bit depth; common duration/bitrate/sample rate/channels remain in `audioProperties`. Common PropertyMap reads, flat SimpleTag snapshots/mutations, direct chapter edition/chapter/display snapshots, metadata-only attachment snapshots, one-selected-payload extraction, all recognized TrackEntry properties, CuePoint/CueTrackPositions, SeekHead entry positions, and bounded Segment EBML element snapshots are connected. Four dedicated track/cue/SeekHead/EBML read capabilities are advertised for Matroska sessions. Track/container inspection is read-only; attachment create/write/remove, chapter write/create/remove, and common/SimpleTag write capabilities remain restricted to eligible writable sessions.
- **Public API boundary:** TagLib 2.3.2 does not expose installed public interfaces for its Segment, Info, TrackEntry, CuePoint, SeekHead, or EBML implementation objects. A fail-closed configure-time patch to the pinned internal parser records detached VariantMap snapshots while the existing TagLib parse runs. Track records cover known TrackEntry identity/flags/codec/name/language, audio frequency/channels/bit depth, video pixel/display dimensions, default duration, codec delay, and seek pre-roll. Cues expose time ticks and per-track cluster/relative positions, optional block/duration/codec-state fields, and reference times. SeekHead positions remain Segment-relative with an optional checked absolute file offset. `codecName()` and `bitsPerSample()` continue to describe TagLib's first recognized audio track, not the new full track list.
- **SimpleTag preservation boundary:** `Tag::simpleTagsList()` is flat; the upstream parser does not recursively expose nested SimpleTag children, and `Tag::renderInternal()` rebuilds the Tags block from that flat list. The binding reads such records but refuses mutations when a Tags block already exists, preventing loss of nested or unknown children. It also refuses mutation when attachments, chapters, or other complex elements are reported.
- **Chapter boundary:** `Matroska::File::chapters()` exposes edition UID/default/ordered flags, direct chapter UID/start/end/hidden fields, and display text/language. The binding preserves source order and raw 64-bit UIDs. TagLib's public model does not represent nested ChapterAtom elements, ChapterTrack, ChapterSegmentUID, ChapterProcess, or unknown EBML children. Existing Chapters blocks therefore remain readable but are never rewritten; chapter mutation is enabled only for complete writable sources with no pre-existing Tags block or reported complex elements. The supported API replaces the complete direct edition collection and does not claim nested chapter-tree editing.
- **Attachments and artwork:** the public `Matroska::File::attachments()` call eagerly loads every deferred payload, so the binding does not use it for metadata enumeration or selected extraction. A fail-closed configure-time patch adds bounded metadata-only listing and one-index payload reads that restore the parser stream position. Image MIME attachments feed `TagSession.artwork()`/`getArtwork()` as `PictureType.OTHER` without dimensions; generic artwork mutation remains disabled. Dedicated limits bound attachment count, one payload, aggregate payload bytes, metadata text, and JNI reads. `Matroska::File::hasAttachmentElement()` and `hasChapterElement()` keep empty structural blocks inside the safe-write gate without loading payloads.
- **Save and resource behavior:** although TagLib exposes `WriteStyle::{Compact, DoNotShrink, AvoidInsert}`, `Matroska::File::save()` eagerly loads deferred attachment payloads. Unchanged copies use a byte-identical no-op save. Changed copies serialize only after the source passed complete-scan and writable-Working-Copy checks and had no pre-existing Tags, Chapters, Attachments—including empty elements—or other complex structures. Session-created attachment bytes are limited before serialization; source attachments remain read-only through the mutation API.
- **Build:** `WITH_MATROSKA` was already enabled; no toolchain, dependency, or CMake format-gate changes are required.
- **Security boundary:** direct chapter snapshots and replacement enforce per-level and total node counts, maximum model depth, per-field text bytes, aggregate metadata bytes, and text-field counts across JNI and Kotlin. These limits do not retroactively cap parser allocations inside TagLib. Independent attachment count, per-payload, aggregate-payload, text, metadata, and JNI transfer budgets are enforced. Track/cue snapshots enforce configured per-level and total counts; EBML descriptors are independently capped in the parser at 50,000 elements and depth 64, then checked against session limits before Kotlin exposure. Binary payloads are never copied into the EBML snapshot; phase 4.16.6 adds a separate bounded read for one eligible non-attachment binary element and hardens the pinned parser against invalid VINTs, ranges, overflows, and malformed nested elements.

### 6.18 MOD

- **TagLib:** `Mod::File` / `Mod::FileBase` and `Mod::Tag` expose limited module metadata and module structures. The common tag map is deliberately narrow (title/comment, plus tracker name for XM); other common fields are unsupported. The `Mod::File` header Doxygen says ProTracker tag saving is unsupported, but TagLib 2.3.2 `modfile.cpp` contains a concrete writer for the title and instrument-name fields; this binding relies only on those implemented fields. Tracker module data structures are distinct from ordinary audio tags.
- **Build:** `WITH_MOD` is enabled.
- **Detection caveat:** the MOD class does not expose the same static `isSupported(IOStream*)` function used by the audio/container file classes. Admission requires a deliberate validity/detection strategy rather than assuming the class is wired by its existence.
- **Binding:** admitted through a bounded `M.K.`/known-marker probe, validated song length/order entries, and a computed minimum pattern-data boundary. Only explicit 31-sample tracker marker families are accepted; unknown markers are rejected rather than falling through to TagLib's permissive 15-sample NoiseTracker parser fallback. The shared `TRACKER_METADATA` family exposes `TITLE` and multiline `COMMENT`; generic common writes persist through `Mod::File::save()`. The comment lines map to instrument names, so writing/clearing COMMENT can overwrite those names. `TRACKERNAME` is derived/read-only. `ModAudioProperties` exposes `instrumentCount` and the header order-length byte as `lengthInPatterns`; common channel count remains in `audioProperties`. The `Properties` setters are not exposed because `Mod::File::save()` does not persist those technical fields. Artwork, multivalue properties, create, strip, and pattern/sample editing remain unavailable.

### 6.19 IT

- **TagLib:** `IT::File` derives from `Mod::FileBase`, exposes a `Mod::Tag`, technical module properties, and a `save()` entry point. The header Doxygen says saving Impulse Tracker tags is unsupported, while TagLib 2.3.2 `itfile.cpp` implements bounded writes for the title, instrument/sample names, and message fields.
- **Build:** `WITH_MOD` is enabled.
- **Detection caveat:** no common static `isSupported(IOStream*)` recognizer is declared on `IT::File`.
- **Binding:** admitted through the bounded `IMPM`/offset-table probe. The shared `TRACKER_METADATA` family exposes `TITLE` and multiline `COMMENT`; generic common writes persist through `IT::File::save()`. Comment lines overwrite instrument and sample names, and remaining lines map to the IT message. `TRACKERNAME` is derived/read-only. `ItAudioProperties` exposes order length, stereo state, instrument/sample/pattern counts, version/compatible version, raw flags/special bits, volume, tempo, speed, panning separation, and pitch-wheel depth. The order length is TagLib's count of non-skip orders before the terminator. Flag constants mirror TagLib's public enum values. The `Properties` setters are not exposed because `IT::File::save()` does not serialize technical property changes. Artwork, multivalue properties, create, strip, and pattern/sample editing remain unavailable.

### 6.20 S3M

- **TagLib:** `S3M::File` exposes a `Mod::Tag`, common properties, module properties, and a `save()` entry point. The header Doxygen says saving ScreamTracker III tags is unsupported, while TagLib 2.3.2 `s3mfile.cpp` implements bounded writes for the title and sample-name fields.
- **Build:** `WITH_MOD` is enabled.
- **Detection caveat:** no common static `isSupported(IOStream*)` recognizer is declared on `S3M::File`.
- **Binding:** admitted through the bounded S3M marker/pointer-table probe. The shared `TRACKER_METADATA` family exposes `TITLE` and multiline `COMMENT`; generic common writes persist through `S3M::File::save()`. Comment lines overwrite sample names. `TRACKERNAME` is derived/read-only. `S3mAudioProperties` exposes order length, stereo state, sample/pattern counts, raw flags, tracker/file-format versions, and volume/tempo/speed fields. The order length is TagLib's count of non-skip orders before the terminator. Flag constants mirror TagLib's public enum values. The `Properties` setters are not exposed because `S3M::File::save()` does not serialize technical property changes. Artwork, multivalue properties, create, strip, and pattern/sample editing remain unavailable.

### 6.21 XM

- **TagLib:** `XM::File` exposes a `Mod::Tag`, common properties, module properties, and a `save()` entry point. The header Doxygen says saving Extended Module tags is unsupported, while TagLib 2.3.2 `xmfile.cpp` implements bounded writes for the title, tracker-name, instrument-name, and sample-name fields.
- **Build:** `WITH_MOD` is enabled.
- **Detection caveat:** no common static `isSupported(IOStream*)` recognizer is declared on `XM::File`.
- **Binding:** admitted through the bounded Extended Module/stripped-XM header probe. The shared `TRACKER_METADATA` family exposes `TITLE`, multiline `COMMENT`, and writable `TRACKERNAME`; `XM::File::save()` writes all three header/name surfaces. Comment lines map to instrument/sample names and can overwrite them. `XmAudioProperties` exposes order length, version, restart position, pattern/instrument/sample counts, raw flags, tempo, and speed. The sample count preserves the full unsigned 32-bit value in a Kotlin `Long`. The `Properties` setters are not exposed because `XM::File::save()` does not serialize technical property changes. Artwork, multivalue properties, create, strip, and pattern/sample editing remain unavailable.


## Common AudioProperties contract (phase 4.17.1)

All admitted parser families expose the shared `AudioProperties` snapshot through
`TagSession.audioProperties`: nullable duration in milliseconds/seconds, bitrate
in kb/s, sample rate in Hz, and channel count. The existing `durationMillis`,
`durationSeconds`, `bitrateKbps`, `sampleRateHz`, and `channels` API remains
available; `lengthInMilliseconds` and `lengthInSeconds` are direct naming aliases
for the TagLib getter contract. The deprecated upstream `length()` alias is not
mirrored.

The JNI layer uses a negative sentinel only when a concrete format does not
implement a common getter: MOD has no common duration; IT, S3M, and XM expose
only common channel count. Implemented getter results are preserved including
zero. A zero is TagLib's reported value, not proof of an exact or playable
zero-length stream. Some concrete getters also use zero when a measurement was
not populated, so TagLib does not always provide enough information to separate
an unknown value from a genuine zero. Null means the getter is unavailable for
that format or no properties object exists. The binding does not synthesize a
zero for an unsupported getter.

`OpenOptions.audioPropertiesReadStyle` exposes TagLib's `Fast`, `Average`, and
`Accurate` request levels in upstream ordinal order. The request is passed to
constructors that accept it, but TagLib 2.3.2 documents that many stream-based
format implementations ignore the argument. No accuracy guarantee is inferred
from the selected enum. Matroska retains its separate `matroskaReadStyle`, which
also governs structural scan completeness and guarded mutation eligibility.

Format-specific fields requested by the roadmap (sample width, sample/frame
counts, codec/version/layer, channel mode, and container-specific details) are
already exposed by the existing typed per-format snapshots and their dedicated
`TagSession` accessors, including MPEG, FLAC, Ogg codecs, APE, ASF, DSF, DSDIFF,
Matroska, tracker modules, MP4, MPC, WAV/AIFF, Shorten, TrueAudio, and WavPack.
They are not flattened into the common model or fabricated for formats that do
not provide them; phase 4.17.2 audits the completeness and nullability of these
models as a separate surface.

## 7. Cross-format capability conclusions

### 7.1 What is genuinely implemented end-to-end today

For the metadata-enabled formats, the current binding provides the common `TagLib::File` property path and existing save/publication workflow subject to per-format constraints. All 21 admitted formats provide a common audio-property snapshot and format identity. MOD, IT, S3M, and XM expose the limited shared `Mod::Tag` property map, their concrete `File::save()` behavior, and detached snapshots of every format-specific `Properties` getter; tracker metadata remains constrained to title/comment (plus XM tracker name), with no artwork, multivalue, create, strip, or structured pattern/instrument/sample/effect editing. DSDIFF now supports its concrete DIIN/ID3v2 metadata families and bounded read-only chunk inspection, but not arbitrary chunk mutation. This is not equivalent to complete format-specific metadata coverage.

### 7.2 What remains upstream-only

The following TagLib API families are present in the 2.3.2 source but do not have typed JNI/Kotlin operations in the current repository:

- ID3v1/ID3v2 typed frames, frame factories, chapter frames, and table-of-contents frames.
- ASF lower-level structures and any attribute type codes discarded by TagLib's parser; typed ASF attributes/pictures and typed APE items are now exposed through phases 4.12.3 and 4.12.1 respectively.
- FLAC metadata blocks, typed picture mutation, BEXT and iXML access.
- Ogg page/packet structures and complete Xiph comment operations.
- Generic MP4 atom mutation and structured STEM interpretation (bounded read-only atom inspection, opaque STEM bytes, and MP4-specific audio properties are implemented in phases 4.11.1–4.11.5).
- AIFF chunk traversal and generic RIFF chunk mutation; WAV INFO fields, BEXT/iXML payload operations, and read-only top-level RIFF chunk inspection are exposed through dedicated APIs.
- Generic DSDIFF chunk replacement/removal; TagLib exposes its corresponding mutation helpers as private members. DIIN and read-only chunk inspection/payload access are implemented in phase 4.15.2.
- Arbitrary Matroska EBML mutation and lossless rewriting of unknown/unparsed elements remain unsupported; detached Track, CuePoint, SeekHead, typed EBML payload snapshots, and separately budgeted non-attachment binary reads are implemented. Direct flat SimpleTags, chapter editions/chapters/displays, and attachment metadata/payload APIs use conservative write gates. Image attachments are exposed through read-only artwork extraction.
- Tracker pattern, instrument, sample, and effect structures; only the four `AudioProperties` classes' scalar getters are exposed.

### 7.3 Capability declarations must remain conservative

`AudioCapability` contains stable identifiers for both implemented and planned operations. Phase 4.6.3 now separates format support from session availability and exposes only their intersection through `AudioFormatInfo.capabilities`. Enum membership alone is never evidence that an operation is implemented. Phase 4.18.1 remains responsible for extending and refining the registry as the typed format-specific APIs are added.

### 7.4 Preservation is not universal

The binding can report unsupported property identifiers and remove selected entries explicitly. Save-time preservation depends on each format writer. The Ogg FLAC caveat is concrete and guarded; other formats still require format-specific regression tests before any universal preservation guarantee is made. The matrix therefore does not mark unknown-data preservation as universally implemented.

## 8. Implementation gaps for subsequent phases

| Gap | Relevant roadmap phases |
|---|---|
| Add DSDIFF parser admission and format identity | 4.15.1 |
| Add generic DSDIFF chunk replacement/removal if a safe public upstream API becomes available | 4.15.2 (currently intentionally unsupported) |
| Add MOD, IT, S3M, and XM safe parser admission | 4.15.1 |
| Add tracker pattern, instrument, sample, and effect structure adapters | Future tracker-structure work; not covered by 4.15.4 |
| Add Matroska admission and bounded EBML, tags, chapters, and attachments | 4.16.1–4.16.6 |
| Extend and refine the capability registry as typed operations are added | 4.18.1 |
| Add typed format-specific JNI/Kotlin operations and detached DTOs | 4.6.4 and format phases 4.9–4.17 |
| Add artwork write and format-specific artwork adapters | 4.8 |
| Add arbitrary lossless EBML mutation only if a future TagLib model can preserve unknown/unparsed elements safely | Intentionally unsupported by 4.16.6; no current roadmap phase |
| Add regression fixtures for every admitted format and every operation | 4.19 |

## 9. Evidence and audit references

### 9.1 TagLib 2.3.2 source

The audit uses the supplied TagLib 2.3.2 source archive. Relevant upstream implementation and public-header families include:

- `taglib/mpeg/` — MPEG, ID3v1, ID3v2, frames, and MPEG properties.
- `taglib/flac/` — FLAC file, metadata blocks, pictures, and properties.
- `taglib/ogg/` — Ogg, Xiph comments, Vorbis, Opus, Speex, and Ogg FLAC.
- `taglib/mp4/` — MP4 file, tag, item, atom, cover art, chapters, and properties.
- `taglib/ape/`, `taglib/asf/`, `taglib/riff/` — APE items, ASF attributes/pictures, RIFF/WAV/AIFF structures.
- `taglib/dsf/`, `taglib/dsdiff/`, `taglib/mpc/`, `taglib/trueaudio/`, `taglib/wavpack/`, `taglib/shorten/` — remaining audio formats.
- `taglib/matroska/` — Matroska file, tags, chapters, attachments, and EBML structures.
- `taglib/mod/`, `taglib/it/`, `taglib/s3m/`, `taglib/xm/` — Tracker module families.

### 9.2 TagLib-Android source

- `lib/src/main/cpp/CMakeLists.txt` — enabled TagLib format-family build gates.
- `lib/src/main/cpp/native_bridge.cpp` — native `Format`, `describeFormat()`, `createParser()`, `NativeSession::formatCapabilities()`, `NativeSession::sessionCapabilities()`, `presentTagTypes()`, common property snapshots/mutation, artwork extraction, and save preflight/validation.
- `lib/src/main/java/io/github/jub0h/taglib/android/internal/NativeBridge.java` — actual JNI method declarations.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioFormatInfo.kt` — public format, capability, and tag-family enums.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioTag.kt` — common metadata read/write and unsupported-data removal contract.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/core/AudioProperties.kt` — detached common audio-property model.
- `lib/src/main/kotlin/io/github/jub0h/taglib/android/artwork/Artwork.kt` — detached artwork models.
- `docs/architecture/TAGLIB-2.3.2-PUBLIC-API-INVENTORY.md` — public upstream API catalogue and implementation/exposure decisions.

## 10. Verification status and limitations

- The current repository baseline used for this implementation update is the clean `main` snapshot at commit `1cd8b9b` (phase 4.11.2 implementation baseline).
- The TagLib source inspected is the supplied archive at upstream commit `deadc2990767dfbda0701e0ab35fdeea653db08f`, matching the exact CMake dependency pin.
- The audit compares upstream declarations/implementations, CMake format gates, native parser dispatch, JNI declarations, and public Kotlin models.
- No Android build, native test suite, media fixture suite, fuzzing campaign, or device test was run for this documentation-only phase.
- Runtime acceptance, preservation of arbitrary unknown metadata, and malformed-file behavior remain to be validated by the format-specific implementation and 4.19 test phases.
- The status `IMPLEMENTADO` must never be read as a guarantee that every optional structure exists in a given file or that a write is accepted for every input.

## 11. Completion criteria

- [x] All 22 roadmap formats are listed individually.
- [x] All 14 roadmap operations are represented in the matrix.
- [x] TagLib 2.3.2 and TagLib-Android are audited in separate matrices.
- [x] JNI and public Kotlin availability are distinguished in the binding matrix and explanatory sections.
- [x] Matroska parser admission, bounded default FAST reads, detached audio-property snapshots, guarded SimpleTag and direct chapter/attachment operations, Track/Cue/SeekHead inspection, typed EBML descriptors, validated VINT/ranges, separately budgeted binary reads, WriteStyle boundary, and unknown-element write restrictions are documented; tracker admission, common metadata, and DSDIFF chunk-inspection boundaries remain documented.
- [x] Shorten and Ogg FLAC upstream limitations are recorded.
- [x] Artwork read-only behavior is distinguished from artwork write support.
- [x] Chapter, attachment, block/atom/chunk, and typed metadata gaps are identified.
- [x] Source-level verification limitations are stated; no build/test success is claimed.


### ID3v2 tag-level operations (phase 4.9.2)

- Structural snapshots are available for present ID3v2 tags in MPEG, FLAC, WAV, AIFF, DSF and TrueAudio. AIFF reports its underlying tag through the shared `ID3V2` family identifier.
- Explicit version-selectable ID3v2.3/2.4 save is available for MPEG, WAV, AIFF and DSF, matching the concrete TagLib 2.3.2 overloads. FLAC and TrueAudio retain their default save behavior and reject an explicit version request.
- Save preflight rejects tag-level unsynchronisation, extended headers, footers, and frame identifiers whose byte length is not four, preventing known TagLib 2.3.2 renderer data loss.


### Typed ID3v2 frame models (phase 4.9.4)

- Typed semantic models are implemented in the Kotlin layer over the generic ID3v2 frame snapshot and mutation operations; no additional TagLib/JNI subclass binding is required.
- Semantic coverage includes text identification/user text (`T***`, `TXXX`), URL/user URL (`W***`, `WXXX`), `COMM`, `USLT`, `SYLT`, `APIC`, `UFID`, `POPM`, `PRIV`, `GEOB`, `OWNE`, `RVA2`, `ETCO`, `CHAP`, `CTOC`, and `PCST`. Unrecognized or malformed frames remain opaque.
- `CHAP` and `CTOC` embedded frames are represented recursively, bounded by configured container depth/item limits.
- Typed encoding is restricted to existing ID3v2.3/2.4 tags and writes zero frame flags. Replacement therefore does not preserve the replaced frame's grouping, compression, encryption, unsynchronisation, data-length-indicator, or preservation flags. Generic phase 4.9.3 binary frame operations remain available when caller-supplied complete frame bytes are required.
