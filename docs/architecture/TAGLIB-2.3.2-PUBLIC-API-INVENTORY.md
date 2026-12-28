# TagLib 2.3.2 Public API Inventory

> Phase 4.6.1 — source-level inventory and Android exposure decisions.
> The upstream API inventory was originally audited against TagLib 2.3.2. This revision records TagLib-Android binding coverage through phase 4.17.5, with TagLib pinned to upstream commit `deadc2990767dfbda0701e0ab35fdeea653db08f`.

## 1. Purpose and audit boundary

This document is the symbol-level planning baseline for exposing the public TagLib 2.3.2 API through TagLib-Android. It distinguishes upstream declarations, upstream implementation/build inclusion, current native binding use, and the proposed Android exposure route. It does not claim that every upstream declaration is already implemented by the Android binding.

The audit uses the `tag_HDRS` list in `taglib/CMakeLists.txt`, the matching source groups in that same CMake file, the generated `taglib_config.h` template and configure step, the Android `lib/src/main/cpp/CMakeLists.txt`, `native_bridge.cpp`, `NativeBridge.java`, and the current public Kotlin package hierarchy. The source version is fixed at TagLib 2.3.2. The Android CMake configuration enables: `WITH_APE`, `WITH_ASF`, `WITH_DSF`, `WITH_MATROSKA`, `WITH_MOD`, `WITH_MP4`, `WITH_RIFF`, `WITH_SHORTEN`, `WITH_TRUEAUDIO`, `WITH_VORBIS`, `WITH_ZLIB`. TagLib’s CMake source groups declare **147 `.cpp` translation units** in `tag_LIB_SRCS` across the enabled families.

The public Kotlin namespace is organized by API domain rather than placing all
models in one package: the root package contains the `TagLib` façade, session,
open options, and exception hierarchy; `core`, `artwork`, and `publication`
contain common API models; and format-specific models live in their matching
format packages (`ape`, `asf`, `flac`, `id3.v1`, `id3.v2`, `matroska`, `mp4`,
`mpeg`, `ogg`, `riff`, `simpleformats`, and `tracker`). Kotlin package names
must match their source-directory hierarchy. The Java JNI bridge and DTOs
remain in the `.internal` package together with the Kotlin adapter/error mapper
that must access their package-private declarations. The standalone Kotlin
codec and publication implementations use `.internal.jni` and
`.internal.publication` respectively.

**Inventory counts:** **132 installed public header/template entries** (131 source-controlled entries plus generated `taglib_config.h`), **137 class/struct definitions with public declarations**, **45 enum declarations**, and **2240 semicolon-terminated public member/alias declaration records** captured from those headers. The last count is a declaration-record count, not a count of unique semantic operations; overloads remain separate.

### 1.1 What “public header” means here

TagLib assigns `PUBLIC_HEADER "${tag_HDRS}"` to the `tag` target and installs that list through `install(TARGETS tag ... PUBLIC_HEADER DESTINATION ...)`. The inventory therefore follows `tag_HDRS`, not every `.h` file in the source tree. The generated `${CMAKE_CURRENT_BINARY_DIR}/../taglib_config.h` is part of the installed list. `taglib_config.h` is generated from `taglib/taglib_config.h.cmake` by the top-level `configure_file()` call.

TagLib also defines `tag_PRIVATE_HDRS`. Those headers are compiled as implementation inputs but are not part of `PUBLIC_HEADER` and are not counted as public API. In particular, the EBML implementation headers under `matroska/ebml/`, plus Matroska cues/seekhead/segment internals, must not be treated as installed public interfaces.

## 2. Build gates and effective format families

| Family | Source-controlled public headers | CMake gate | Android setting |
|---|---:|---|---|
| APE | 5 | WITH_APE |
| ASF | 5 | WITH_ASF |
| Build/export configuration | 1 | Always included |
| Core audio properties | 1 | Always included |
| Core file resolution | 1 | Always included |
| Core metadata | 1 | Always included |
| DSF / DSDIFF | 5 | WITH_DSF |
| FLAC | 4 | WITH_VORBIS |
| MP4 | 12 | WITH_MP4 |
| MPEG / ID3 | 31 | Always included |
| Matroska | 11 | WITH_MATROSKA |
| Musepack | 2 | WITH_APE |
| Ogg / Xiph | 11 | WITH_VORBIS |
| RIFF / WAV / AIFF | 6 | WITH_RIFF |
| Shorten | 3 | WITH_SHORTEN |
| Toolkit and I/O | 18 | Always included |
| Tracker modules | 10 | WITH_MOD |
| TrueAudio | 2 | WITH_TRUEAUDIO |
| WavPack | 2 | WITH_APE |

`WITH_VORBIS` groups Ogg, Xiph, FLAC, Ogg FLAC, Vorbis, Speex and Opus. `WITH_APE` groups APE, Musepack and WavPack. `WITH_DSF` groups DSF and DSDIFF. `WITH_MOD` groups MOD, IT, S3M and XM. `WITH_RIFF` groups RIFF, WAV and AIFF. The core/MPEG/toolkit headers are unconditional in `tag_HDRS`. `WITH_ZLIB` is enabled by the Android CMake file but does not add a public zlib header to `tag_HDRS`.

### 2.1 Public headers not installed

`tag_PRIVATE_HDRS` contains the following implementation-only headers (not public API):

- `matroska/ebml/ebmlbinaryelement.h`
- `matroska/ebml/ebmldeferredbinaryelement.h`
- `matroska/ebml/ebmlelement.h`
- `matroska/ebml/ebmlmasterelement.h`
- `matroska/ebml/ebmlmkattachments.h`
- `matroska/ebml/ebmlmkchapters.h`
- `matroska/ebml/ebmlmkcues.h`
- `matroska/ebml/ebmlmkseekhead.h`
- `matroska/ebml/ebmlmksegment.h`
- `matroska/ebml/ebmlmkinfo.h`
- `matroska/ebml/ebmlmktracks.h`
- `matroska/ebml/ebmlmktags.h`
- `matroska/ebml/ebmlstringelement.h`
- `matroska/ebml/ebmluintelement.h`
- `matroska/ebml/ebmlfloatelement.h`
- `matroska/ebml/ebmlutils.h`
- `matroska/ebml/ebmlvoidelement.h`
- `matroska/matroskacues.h`
- `matroska/matroskaseekhead.h`
- `matroska/matroskasegment.h`

## 3. Complete public-header catalogue

The table lists every source-controlled header and template-implementation entry in `tag_HDRS`. “Implementation” reports whether the corresponding `.cpp` is explicitly present in TagLib’s `tag_LIB_SRCS`; a header without a paired translation unit may still contain templates, inline definitions, macros or declarations implemented in another translation unit.

| Header | Family | Gate | Public classes/structs | Enums | Implementation evidence |
|---|---|---|---|---|---|
| `tag.h` | Core metadata | `Always included` | Tag | — | Compiled translation unit: `tag.cpp` |
| `fileref.h` | Core file resolution | `Always included` | FileRef, FileTypeResolver, StreamTypeResolver | — | Compiled translation unit: `fileref.cpp` |
| `audioproperties.h` | Core audio properties | `Always included` | AudioProperties | ReadStyle | Compiled translation unit: `audioproperties.cpp` |
| `taglib_export.h` | Build/export configuration | `Always included` | — | — | Macro/version header; no separate translation unit |
| `toolkit/taglib.h` | Toolkit and I/O | `Always included` | — | — | Macro/version header; no separate translation unit |
| `toolkit/tstring.h` | Toolkit and I/O | `Always included` | String | Type | Compiled translation unit: `toolkit/tstring.cpp` |
| `toolkit/tlist.h` | Toolkit and I/O | `Always included` | List | — | Header-only/template/utility surface; no same-path translation unit in tag_LIB_SRCS |
| `toolkit/tlist.tcc` | Toolkit and I/O | `Always included` | — | — | Public template implementation included by its matching header |
| `toolkit/tstringlist.h` | Toolkit and I/O | `Always included` | StringList | — | Compiled translation unit: `toolkit/tstringlist.cpp` |
| `toolkit/tbytevector.h` | Toolkit and I/O | `Always included` | ByteVector | — | Compiled translation unit: `toolkit/tbytevector.cpp` |
| `toolkit/tbytevectorlist.h` | Toolkit and I/O | `Always included` | ByteVectorList | — | Compiled translation unit: `toolkit/tbytevectorlist.cpp` |
| `toolkit/tvariant.h` | Toolkit and I/O | `Always included` | Variant | Type | Compiled translation unit: `toolkit/tvariant.cpp` |
| `toolkit/tbytevectorstream.h` | Toolkit and I/O | `Always included` | ByteVectorStream | — | Compiled translation unit: `toolkit/tbytevectorstream.cpp` |
| `toolkit/tiostream.h` | Toolkit and I/O | `Always included` | FileName, IOStream | Position | Compiled translation unit: `toolkit/tiostream.cpp` |
| `toolkit/tfile.h` | Toolkit and I/O | `Always included` | File | Position, StripTags, DuplicateTags | Compiled translation unit: `toolkit/tfile.cpp` |
| `toolkit/tfilestream.h` | Toolkit and I/O | `Always included` | FileStream | — | Compiled translation unit: `toolkit/tfilestream.cpp` |
| `toolkit/tmap.h` | Toolkit and I/O | `Always included` | Map | — | Header-only/template/utility surface; no same-path translation unit in tag_LIB_SRCS |
| `toolkit/tmap.tcc` | Toolkit and I/O | `Always included` | — | — | Public template implementation included by its matching header |
| `toolkit/tpicturetype.h` | Toolkit and I/O | `Always included` | `DECLARE_PICTURE_TYPE_ENUM` macro | — | Compiled translation unit: `toolkit/tpicturetype.cpp` |
| `toolkit/tpropertymap.h` | Toolkit and I/O | `Always included` | PropertyMap | — | Compiled translation unit: `toolkit/tpropertymap.cpp` |
| `toolkit/tdebuglistener.h` | Toolkit and I/O | `Always included` | DebugListener | — | Compiled translation unit: `toolkit/tdebuglistener.cpp` |
| `toolkit/tversionnumber.h` | Toolkit and I/O | `Always included` | VersionNumber | — | Compiled translation unit: `toolkit/tversionnumber.cpp` |
| `mpeg/mpegfile.h` | MPEG / ID3 | `Always included` | File | TagTypes | Compiled translation unit: `mpeg/mpegfile.cpp` |
| `mpeg/mpegproperties.h` | MPEG / ID3 | `Always included` | Properties | — | Compiled translation unit: `mpeg/mpegproperties.cpp` |
| `mpeg/mpegheader.h` | MPEG / ID3 | `Always included` | Header | Version, ChannelMode, ChannelConfiguration | Compiled translation unit: `mpeg/mpegheader.cpp` |
| `mpeg/xingheader.h` | MPEG / ID3 | `Always included` | XingHeader | HeaderType | Compiled translation unit: `mpeg/xingheader.cpp` |
| `mpeg/id3v1/id3v1tag.h` | MPEG / ID3 | `Always included` | StringHandler, Tag | — | Compiled translation unit: `mpeg/id3v1/id3v1tag.cpp` |
| `mpeg/id3v1/id3v1genres.h` | MPEG / ID3 | `Always included` | — | — | Compiled translation unit: `mpeg/id3v1/id3v1genres.cpp` |
| `mpeg/id3v2/id3v2.h` | MPEG / ID3 | `Always included` | — | Version | Header-only/template/utility surface; no same-path translation unit in tag_LIB_SRCS |
| `mpeg/id3v2/id3v2extendedheader.h` | MPEG / ID3 | `Always included` | ExtendedHeader | — | Compiled translation unit: `mpeg/id3v2/id3v2extendedheader.cpp` |
| `mpeg/id3v2/id3v2frame.h` | MPEG / ID3 | `Always included` | Frame, Frame::Header | — | Compiled translation unit: `mpeg/id3v2/id3v2frame.cpp` |
| `mpeg/id3v2/id3v2header.h` | MPEG / ID3 | `Always included` | Header | — | Compiled translation unit: `mpeg/id3v2/id3v2header.cpp` |
| `mpeg/id3v2/id3v2synchdata.h` | MPEG / ID3 | `Always included` | — | — | Compiled translation unit: `mpeg/id3v2/id3v2synchdata.cpp` |
| `mpeg/id3v2/id3v2footer.h` | MPEG / ID3 | `Always included` | Footer | — | Compiled translation unit: `mpeg/id3v2/id3v2footer.cpp` |
| `mpeg/id3v2/id3v2framefactory.h` | MPEG / ID3 | `Always included` | FrameFactory | — | Compiled translation unit: `mpeg/id3v2/id3v2framefactory.cpp` |
| `mpeg/id3v2/id3v2tag.h` | MPEG / ID3 | `Always included` | Latin1StringHandler, Tag | — | Compiled translation unit: `mpeg/id3v2/id3v2tag.cpp` |
| `mpeg/id3v2/frames/attachedpictureframe.h` | MPEG / ID3 | `Always included` | AttachedPictureFrame | Type | Compiled translation unit: `mpeg/id3v2/frames/attachedpictureframe.cpp` |
| `mpeg/id3v2/frames/commentsframe.h` | MPEG / ID3 | `Always included` | CommentsFrame | — | Compiled translation unit: `mpeg/id3v2/frames/commentsframe.cpp` |
| `mpeg/id3v2/frames/eventtimingcodesframe.h` | MPEG / ID3 | `Always included` | EventTimingCodesFrame, SynchedEvent | TimestampFormat, EventType | Compiled translation unit: `mpeg/id3v2/frames/eventtimingcodesframe.cpp` |
| `mpeg/id3v2/frames/generalencapsulatedobjectframe.h` | MPEG / ID3 | `Always included` | GeneralEncapsulatedObjectFrame | — | Compiled translation unit: `mpeg/id3v2/frames/generalencapsulatedobjectframe.cpp` |
| `mpeg/id3v2/frames/ownershipframe.h` | MPEG / ID3 | `Always included` | OwnershipFrame | — | Compiled translation unit: `mpeg/id3v2/frames/ownershipframe.cpp` |
| `mpeg/id3v2/frames/popularimeterframe.h` | MPEG / ID3 | `Always included` | PopularimeterFrame | — | Compiled translation unit: `mpeg/id3v2/frames/popularimeterframe.cpp` |
| `mpeg/id3v2/frames/privateframe.h` | MPEG / ID3 | `Always included` | — | — | Compiled translation unit: `mpeg/id3v2/frames/privateframe.cpp` |
| `mpeg/id3v2/frames/relativevolumeframe.h` | MPEG / ID3 | `Always included` | RelativeVolumeFrame, PeakVolume | ChannelType | Compiled translation unit: `mpeg/id3v2/frames/relativevolumeframe.cpp` |
| `mpeg/id3v2/frames/synchronizedlyricsframe.h` | MPEG / ID3 | `Always included` | SynchronizedLyricsFrame, SynchedText | TimestampFormat, Type | Compiled translation unit: `mpeg/id3v2/frames/synchronizedlyricsframe.cpp` |
| `mpeg/id3v2/frames/textidentificationframe.h` | MPEG / ID3 | `Always included` | TextIdentificationFrame, UserTextIdentificationFrame | — | Compiled translation unit: `mpeg/id3v2/frames/textidentificationframe.cpp` |
| `mpeg/id3v2/frames/uniquefileidentifierframe.h` | MPEG / ID3 | `Always included` | UniqueFileIdentifierFrame | — | Compiled translation unit: `mpeg/id3v2/frames/uniquefileidentifierframe.cpp` |
| `mpeg/id3v2/frames/unknownframe.h` | MPEG / ID3 | `Always included` | UnknownFrame | — | Compiled translation unit: `mpeg/id3v2/frames/unknownframe.cpp` |
| `mpeg/id3v2/frames/unsynchronizedlyricsframe.h` | MPEG / ID3 | `Always included` | UnsynchronizedLyricsFrame | — | Compiled translation unit: `mpeg/id3v2/frames/unsynchronizedlyricsframe.cpp` |
| `mpeg/id3v2/frames/urllinkframe.h` | MPEG / ID3 | `Always included` | UrlLinkFrame, UserUrlLinkFrame | — | Compiled translation unit: `mpeg/id3v2/frames/urllinkframe.cpp` |
| `mpeg/id3v2/frames/chapterframe.h` | MPEG / ID3 | `Always included` | ChapterFrame | — | Compiled translation unit: `mpeg/id3v2/frames/chapterframe.cpp` |
| `mpeg/id3v2/frames/tableofcontentsframe.h` | MPEG / ID3 | `Always included` | TableOfContentsFrame | — | Compiled translation unit: `mpeg/id3v2/frames/tableofcontentsframe.cpp` |
| `mpeg/id3v2/frames/podcastframe.h` | MPEG / ID3 | `Always included` | PodcastFrame | — | Compiled translation unit: `mpeg/id3v2/frames/podcastframe.cpp` |
| `ogg/oggfile.h` | Ogg / Xiph | `WITH_VORBIS` | File | — | Compiled translation unit: `ogg/oggfile.cpp` |
| `ogg/oggpage.h` | Ogg / Xiph | `WITH_VORBIS` | Page | ContainsPacketFlags, PaginationStrategy | Compiled translation unit: `ogg/oggpage.cpp` |
| `ogg/oggpageheader.h` | Ogg / Xiph | `WITH_VORBIS` | PageHeader | — | Compiled translation unit: `ogg/oggpageheader.cpp` |
| `ogg/xiphcomment.h` | Ogg / Xiph | `WITH_VORBIS` | XiphComment | — | Compiled translation unit: `ogg/xiphcomment.cpp` |
| `ogg/vorbis/vorbisfile.h` | Ogg / Xiph | `WITH_VORBIS` | File | — | Compiled translation unit: `ogg/vorbis/vorbisfile.cpp` |
| `ogg/vorbis/vorbisproperties.h` | Ogg / Xiph | `WITH_VORBIS` | Properties | — | Compiled translation unit: `ogg/vorbis/vorbisproperties.cpp` |
| `ogg/flac/oggflacfile.h` | Ogg / Xiph | `WITH_VORBIS` | File | — | Compiled translation unit: `ogg/flac/oggflacfile.cpp` |
| `ogg/speex/speexfile.h` | Ogg / Xiph | `WITH_VORBIS` | File | — | Compiled translation unit: `ogg/speex/speexfile.cpp` |
| `ogg/speex/speexproperties.h` | Ogg / Xiph | `WITH_VORBIS` | Properties | — | Compiled translation unit: `ogg/speex/speexproperties.cpp` |
| `ogg/opus/opusfile.h` | Ogg / Xiph | `WITH_VORBIS` | File | — | Compiled translation unit: `ogg/opus/opusfile.cpp` |
| `ogg/opus/opusproperties.h` | Ogg / Xiph | `WITH_VORBIS` | Properties | — | Compiled translation unit: `ogg/opus/opusproperties.cpp` |
| `flac/flacfile.h` | FLAC | `WITH_VORBIS` | File | TagTypes | Compiled translation unit: `flac/flacfile.cpp` |
| `flac/flacpicture.h` | FLAC | `WITH_VORBIS` | Picture | Type | Compiled translation unit: `flac/flacpicture.cpp` |
| `flac/flacproperties.h` | FLAC | `WITH_VORBIS` | Properties | — | Compiled translation unit: `flac/flacproperties.cpp` |
| `flac/flacmetadatablock.h` | FLAC | `WITH_VORBIS` | MetadataBlock | BlockType | Compiled translation unit: `flac/flacmetadatablock.cpp` |
| `ape/apefile.h` | APE | `WITH_APE` | File | TagTypes | Compiled translation unit: `ape/apefile.cpp` |
| `ape/apeproperties.h` | APE | `WITH_APE` | Properties | — | Compiled translation unit: `ape/apeproperties.cpp` |
| `ape/apetag.h` | APE | `WITH_APE` | Tag | — | Compiled translation unit: `ape/apetag.cpp` |
| `ape/apefooter.h` | APE | `WITH_APE` | Footer | — | Compiled translation unit: `ape/apefooter.cpp` |
| `ape/apeitem.h` | APE | `WITH_APE` | Item | ItemTypes | Compiled translation unit: `ape/apeitem.cpp` |
| `mpc/mpcfile.h` | Musepack | `WITH_APE` | File | TagTypes | Compiled translation unit: `mpc/mpcfile.cpp` |
| `mpc/mpcproperties.h` | Musepack | `WITH_APE` | Properties | — | Compiled translation unit: `mpc/mpcproperties.cpp` |
| `wavpack/wavpackfile.h` | WavPack | `WITH_APE` | File | TagTypes | Compiled translation unit: `wavpack/wavpackfile.cpp` |
| `wavpack/wavpackproperties.h` | WavPack | `WITH_APE` | Properties | — | Compiled translation unit: `wavpack/wavpackproperties.cpp` |
| `trueaudio/trueaudiofile.h` | TrueAudio | `WITH_TRUEAUDIO` | File | TagTypes | Compiled translation unit: `trueaudio/trueaudiofile.cpp` |
| `trueaudio/trueaudioproperties.h` | TrueAudio | `WITH_TRUEAUDIO` | Properties | — | Compiled translation unit: `trueaudio/trueaudioproperties.cpp` |
| `riff/rifffile.h` | RIFF / WAV / AIFF | `WITH_RIFF` | File | Endianness | Compiled translation unit: `riff/rifffile.cpp` |
| `riff/aiff/aifffile.h` | RIFF / WAV / AIFF | `WITH_RIFF` | File | — | Compiled translation unit: `riff/aiff/aifffile.cpp` |
| `riff/aiff/aiffproperties.h` | RIFF / WAV / AIFF | `WITH_RIFF` | Properties | — | Compiled translation unit: `riff/aiff/aiffproperties.cpp` |
| `riff/wav/wavfile.h` | RIFF / WAV / AIFF | `WITH_RIFF` | File | TagTypes | Compiled translation unit: `riff/wav/wavfile.cpp` |
| `riff/wav/wavproperties.h` | RIFF / WAV / AIFF | `WITH_RIFF` | Properties | — | Compiled translation unit: `riff/wav/wavproperties.cpp` |
| `riff/wav/infotag.h` | RIFF / WAV / AIFF | `WITH_RIFF` | StringHandler, Tag | — | Compiled translation unit: `riff/wav/infotag.cpp` |
| `asf/asffile.h` | ASF | `WITH_ASF` | File | — | Compiled translation unit: `asf/asffile.cpp` |
| `asf/asfproperties.h` | ASF | `WITH_ASF` | Properties | Codec | Compiled translation unit: `asf/asfproperties.cpp` |
| `asf/asftag.h` | ASF | `WITH_ASF` | Tag | — | Compiled translation unit: `asf/asftag.cpp` |
| `asf/asfattribute.h` | ASF | `WITH_ASF` | Attribute | AttributeTypes | Compiled translation unit: `asf/asfattribute.cpp` |
| `asf/asfpicture.h` | ASF | `WITH_ASF` | Picture | Type | Compiled translation unit: `asf/asfpicture.cpp` |
| `mp4/mp4file.h` | MP4 | `WITH_MP4` | File | TagTypes | Compiled translation unit: `mp4/mp4file.cpp` |
| `mp4/mp4atom.h` | MP4 | `WITH_MP4` | AtomData, Atom, Atoms | AtomDataType | Compiled translation unit: `mp4/mp4atom.cpp` |
| `mp4/mp4tag.h` | MP4 | `WITH_MP4` | Tag | — | Compiled translation unit: `mp4/mp4tag.cpp` |
| `mp4/mp4item.h` | MP4 | `WITH_MP4` | Item, IntPair | Type | Compiled translation unit: `mp4/mp4item.cpp` |
| `mp4/mp4properties.h` | MP4 | `WITH_MP4` | Properties | Codec | Compiled translation unit: `mp4/mp4properties.cpp` |
| `mp4/mp4coverart.h` | MP4 | `WITH_MP4` | CoverArt | Format | Compiled translation unit: `mp4/mp4coverart.cpp` |
| `mp4/mp4stem.h` | MP4 | `WITH_MP4` | Stem | — | Compiled translation unit: `mp4/mp4stem.cpp` |
| `mp4/mp4itemfactory.h` | MP4 | `WITH_MP4` | ItemFactory | ItemHandlerType | Compiled translation unit: `mp4/mp4itemfactory.cpp` |
| `mp4/mp4chapter.h` | MP4 | `WITH_MP4` | Chapter | — | Compiled translation unit: `mp4/mp4chapter.cpp` |
| `mp4/mp4chapterholder.h` | MP4 | `WITH_MP4` | ChapterHolder | — | Header-only/template/utility surface; no same-path translation unit in tag_LIB_SRCS |
| `mp4/mp4nerochapterlist.h` | MP4 | `WITH_MP4` | NeroChapterList | — | Compiled translation unit: `mp4/mp4nerochapterlist.cpp` |
| `mp4/mp4qtchapterlist.h` | MP4 | `WITH_MP4` | QtChapterList | — | Compiled translation unit: `mp4/mp4qtchapterlist.cpp` |
| `mod/modfilebase.h` | Tracker modules | `WITH_MOD` | FileBase | — | Compiled translation unit: `mod/modfilebase.cpp` |
| `mod/modfile.h` | Tracker modules | `WITH_MOD` | File | — | Compiled translation unit: `mod/modfile.cpp` |
| `mod/modtag.h` | Tracker modules | `WITH_MOD` | Tag | — | Compiled translation unit: `mod/modtag.cpp` |
| `mod/modproperties.h` | Tracker modules | `WITH_MOD` | Properties | — | Compiled translation unit: `mod/modproperties.cpp` |
| `it/itfile.h` | Tracker modules | `WITH_MOD` | File | — | Compiled translation unit: `it/itfile.cpp` |
| `it/itproperties.h` | Tracker modules | `WITH_MOD` | Properties | — | Compiled translation unit: `it/itproperties.cpp` |
| `s3m/s3mfile.h` | Tracker modules | `WITH_MOD` | File | — | Compiled translation unit: `s3m/s3mfile.cpp` |
| `s3m/s3mproperties.h` | Tracker modules | `WITH_MOD` | Properties | — | Compiled translation unit: `s3m/s3mproperties.cpp` |
| `xm/xmfile.h` | Tracker modules | `WITH_MOD` | File | — | Compiled translation unit: `xm/xmfile.cpp` |
| `xm/xmproperties.h` | Tracker modules | `WITH_MOD` | Properties | — | Compiled translation unit: `xm/xmproperties.cpp` |
| `dsf/dsffile.h` | DSF / DSDIFF | `WITH_DSF` | File | — | Compiled translation unit: `dsf/dsffile.cpp` |
| `dsf/dsfproperties.h` | DSF / DSDIFF | `WITH_DSF` | Properties | — | Compiled translation unit: `dsf/dsfproperties.cpp` |
| `dsdiff/dsdifffile.h` | DSF / DSDIFF | `WITH_DSF` | File | TagTypes, Endianness | Compiled translation unit: `dsdiff/dsdifffile.cpp` |
| `dsdiff/dsdiffproperties.h` | DSF / DSDIFF | `WITH_DSF` | Properties | — | Compiled translation unit: `dsdiff/dsdiffproperties.cpp` |
| `dsdiff/dsdiffdiintag.h` | DSF / DSDIFF | `WITH_DSF` | Tag | — | Compiled translation unit: `dsdiff/dsdiffdiintag.cpp` |
| `shorten/shortenfile.h` | Shorten | `WITH_SHORTEN` | File | — | Compiled translation unit: `shorten/shortenfile.cpp` |
| `shorten/shortenproperties.h` | Shorten | `WITH_SHORTEN` | Properties | — | Compiled translation unit: `shorten/shortenproperties.cpp` |
| `shorten/shortentag.h` | Shorten | `WITH_SHORTEN` | Tag | — | Compiled translation unit: `shorten/shortentag.cpp` |
| `matroska/matroskaattachedfile.h` | Matroska | `WITH_MATROSKA` | AttachedFile | — | Compiled translation unit: `matroska/matroskaattachedfile.cpp` |
| `matroska/matroskaattachments.h` | Matroska | `WITH_MATROSKA` | Attachments | — | Compiled translation unit: `matroska/matroskaattachments.cpp` |
| `matroska/matroskachapter.h` | Matroska | `WITH_MATROSKA` | Chapter, Display | — | Compiled translation unit: `matroska/matroskachapter.cpp` |
| `matroska/matroskachapteredition.h` | Matroska | `WITH_MATROSKA` | ChapterEdition | — | Compiled translation unit: `matroska/matroskachapteredition.cpp` |
| `matroska/matroskachapters.h` | Matroska | `WITH_MATROSKA` | Chapters | — | Compiled translation unit: `matroska/matroskachapters.cpp` |
| `matroska/matroskaelement.h` | Matroska | `WITH_MATROSKA` | Element | — | Compiled translation unit: `matroska/matroskaelement.cpp` |
| `matroska/matroskafile.h` | Matroska | `WITH_MATROSKA` | File | — | Compiled translation unit: `matroska/matroskafile.cpp` |
| `matroska/matroskaproperties.h` | Matroska | `WITH_MATROSKA` | Properties | — | Compiled translation unit: `matroska/matroskaproperties.cpp` |
| `matroska/matroskasimpletag.h` | Matroska | `WITH_MATROSKA` | SimpleTag | TargetTypeValue, ValueType | Compiled translation unit: `matroska/matroskasimpletag.cpp` |
| `matroska/matroskatag.h` | Matroska | `WITH_MATROSKA` | Tag | — | Compiled translation unit: `matroska/matroskatag.cpp` |
| `matroska/matroskawritestyle.h` | Matroska | `WITH_MATROSKA` | — | WriteStyle | Header-only/template/utility surface; no same-path translation unit in tag_LIB_SRCS |

### 3.1 Generated header

| Header | Source template | Generation | Gate values |
|---|---|---|---|
| `taglib_config.h` | `taglib/taglib_config.h.cmake` | Top-level `configure_file()`; generated into the build directory and included in `tag_HDRS` | `TAGLIB_WITH_APE`, `ASF`, `DSF`, `MATROSKA`, `MOD`, `MP4`, `RIFF`, `SHORTEN`, `TRUEAUDIO`, `VORBIS` |

## 4. Symbol-level member inventory

The following sections enumerate the public class/struct declarations and public member declarations found in the installed headers. Overloads are kept separate. Public enum declarations and their listed values are included. Class-level decisions apply to the member set unless an explicit exception is documented in Section 7. Pointer/reference return types are C++ implementation details and are not permission to expose native object lifetimes through JNI.

### 4.1 Exposure decision vocabulary

- **`EXPOSE`** — expose the concept directly in Kotlin as a stable enum, immutable value model, or operation contract. Do not expose the C++ enum representation or mutable native object itself.
- **`WRAPPER`** — expose through a purpose-built Kotlin API and detached DTOs; Java declares the JNI transport and C++ owns all TagLib calls and object lifetimes.
- **`INTERNAL`** — retain inside C++/JNI as a mechanism, parser primitive, stream abstraction, or low-level utility. No direct public Kotlin surface.
- **`EXCLUDED`** — do not expose as a functional Android capability because the upstream implementation is a stub or the contract is not meaningful/safe for application use. The exclusion must not be generalized to unrelated capabilities in the same format family.

### 4.2 Member declarations by public header

### `tag.h`

**`Tag` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `virtual ~Tag();`
- `Tag(const Tag &) = delete;`
- `Tag &operator=(const Tag &) = delete;`
- `virtual PropertyMap properties() const;`
- `virtual void removeUnsupportedProperties(const StringList& properties);`
- `virtual PropertyMap setProperties(const PropertyMap &origProps);`
- `virtual StringList complexPropertyKeys() const;`
- `virtual List<VariantMap> complexProperties(const String &key) const;`
- `virtual bool setComplexProperties(const String &key, const List<VariantMap> &value);`
- `virtual String title() const = 0;`
- `virtual String artist() const = 0;`
- `virtual String album() const = 0;`
- `virtual String comment() const = 0;`
- `virtual String genre() const = 0;`
- `virtual unsigned int year() const = 0;`
- `virtual unsigned int track() const = 0;`
- `virtual void setTitle(const String &s) = 0;`
- `virtual void setArtist(const String &s) = 0;`
- `virtual void setAlbum(const String &s) = 0;`
- `virtual void setComment(const String &s) = 0;`
- `virtual void setGenre(const String &s) = 0;`
- `virtual void setYear(unsigned int i) = 0;`
- `virtual void setTrack(unsigned int i) = 0;`
- `virtual bool isEmpty() const;`
- `static void duplicate(const Tag *source, Tag *target, bool overwrite = true);`
- `static String joinTagValues(const StringList &values);`

### `fileref.h`

**`FileRef` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `FileRef();`
- `explicit FileRef(FileName fileName, bool readAudioProperties = true, AudioProperties::ReadStyle audioPropertiesStyle = AudioProperties::Average);`
- `explicit FileRef(IOStream* stream, bool readAudioProperties = true, AudioProperties::ReadStyle audioPropertiesStyle = AudioProperties::Average);`
- `explicit FileRef(File *file);`
- `FileRef(const FileRef &ref);`
- `~FileRef();`
- `Tag *tag() const;`
- `PropertyMap properties() const;`
- `void removeUnsupportedProperties(const StringList& properties);`
- `PropertyMap setProperties(const PropertyMap &properties);`
- `StringList complexPropertyKeys() const;`
- `List<VariantMap> complexProperties(const String &key) const;`
- `bool setComplexProperties(const String &key, const List<VariantMap> &value);`
- `AudioProperties *audioProperties() const;`
- `File *file() const;`
- `bool save();`
- `static const FileTypeResolver *addFileTypeResolver(const FileTypeResolver *resolver);`
- `static void clearFileTypeResolvers();`
- `static StringList defaultFileExtensions();`
- `bool isNull() const;`
- `FileRef &operator=(const FileRef &ref);`
- `void swap(FileRef &ref) noexcept;`
- `bool operator==(const FileRef &ref) const;`
- `bool operator!=(const FileRef &ref) const;`

**`FileTypeResolver` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `FileTypeResolver();`
- `virtual ~FileTypeResolver() = 0;`
- `FileTypeResolver(const FileTypeResolver &) = delete;`
- `FileTypeResolver &operator=(const FileTypeResolver &) = delete;`
- `virtual File *createFile(FileName fileName, bool readAudioProperties = true, AudioProperties::ReadStyle audioPropertiesStyle = AudioProperties::Average) const = 0;`

**`StreamTypeResolver` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `StreamTypeResolver();`
- `virtual ~StreamTypeResolver() override = 0;`
- `StreamTypeResolver(const StreamTypeResolver &) = delete;`
- `StreamTypeResolver &operator=(const StreamTypeResolver &) = delete;`
- `virtual File *createFileFromStream(IOStream *stream, bool readAudioProperties = true, AudioProperties::ReadStyle audioPropertiesStyle = AudioProperties::Average) const = 0;`

**Android mapping:** `FileRef` is not exposed as a separate public wrapper. Its generic tag/property/audio-property/save role is covered by the lifecycle-bound `TagSession`, while native `File*`, `Tag*`, and `AudioProperties*` pointers remain inside the session. `FileTypeResolver` and `StreamTypeResolver` are not exposed or registered: TagLib 2.3.2 stores resolver pointers in a process-global, unsynchronized list without owning their lifetime. Android source resolution instead uses the binding-owned `FileSourceResolver`, followed by the session parser dispatcher. The dispatcher detects formats from content and does not open a native path or rely on an extension hint.

### `audioproperties.h`

**`AudioProperties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `virtual ~AudioProperties();`
- `AudioProperties(const AudioProperties &) = delete;`
- `AudioProperties &operator=(const AudioProperties &) = delete;`
- `TAGLIB_DEPRECATED virtual int length() const;` — deliberately not mirrored because `lengthInSeconds()` is the supported replacement.
- `virtual int lengthInSeconds() const;` — exposed as `AudioProperties.lengthInSeconds`, derived from milliseconds; all supported TagLib 2.3.2 implementations that override it use the same integer division.
- `virtual int lengthInMilliseconds() const;` — exposed as `AudioProperties.lengthInMilliseconds` and retained under the existing `durationMillis` Kotlin name.
- `virtual int bitrate() const;` — exposed as nullable `bitrateKbps`.
- `virtual int sampleRate() const;` — exposed as nullable `sampleRateHz`.
- `virtual int channels() const = 0;` — exposed as nullable `channels`.

**`enum ReadStyle` — `EXPOSE`.** Values: `Fast`, `Average`, `Accurate`. Kotlin exposes `AudioPropertiesReadStyle` through `OpenOptions.audioPropertiesReadStyle`. The enum values preserve upstream ordinal order. The requested value is passed to stream parser constructors, but TagLib 2.3.2 explicitly ignores it in several implementations; it is not a promise of exact measurements. Matroska uses its existing `matroskaReadStyle` option because that setting also controls bounded container scanning and write eligibility.

**Value availability:** the JNI snapshot uses a negative transport sentinel for getters that the concrete format does not implement (MOD duration; IT/S3M/XM duration, bitrate and sample rate). A non-negative value, including zero, is preserved as reported by an implemented getter. This separates an unsupported getter from an explicit zero result without claiming that TagLib can prove the underlying measurement is exact.

### `toolkit/tstring.h`

**`String` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `using Iterator = std::wstring::iterator;`
- `using ConstIterator = std::wstring::const_iterator;`
- `String();`
- `String(const String &s);`
- `String(const std::string &s, Type t = Latin1);`
- `String(const std::wstring &s);`
- `String(const std::wstring &s, Type t);`
- `String(const wchar_t *s);`
- `String(const wchar_t *s, Type t);`
- `String(char c, Type t = Latin1);`
- `String(wchar_t c, Type t = Latin1);`
- `String(const char *s, Type t = Latin1);`
- `String(const ByteVector &v, Type t = Latin1);`
- `~String();`
- `std::string to8Bit(bool unicode = false) const;`
- `std::wstring toWString() const;`
- `const char *toCString(bool unicode = false) const;`
- `const wchar_t *toCWString() const;`
- `Iterator begin();`
- `ConstIterator begin() const;`
- `ConstIterator cbegin() const;`
- `Iterator end();`
- `ConstIterator end() const;`
- `ConstIterator cend() const;`
- `int find(const String &s, int offset = 0) const;`
- `int rfind(const String &s, int offset = -1) const;`
- `StringList split(const String &separator = " ") const;`
- `bool startsWith(const String &s) const;`
- `String substr(unsigned int position, unsigned int n = 0xffffffff) const;`
- `String &append(const String &s);`
- `String &clear();`
- `String upper() const;`
- `unsigned int size() const;`
- `unsigned int length() const;`
- `bool isEmpty() const;`
- `ByteVector data(Type t) const;`
- `int toInt(bool *ok = nullptr) const;`
- `long long toLongLong(bool *ok = nullptr, int base = 10) const;`
- `unsigned long long toULongLong(bool *ok = nullptr, int base = 10) const;`
- `String stripWhiteSpace() const;`
- `bool isLatin1() const;`
- `bool isAscii() const;`
- `static String number(int n);`
- `static String fromLongLong(long long n);`
- `static String fromULongLong(unsigned long long n);`
- `wchar_t &operator[](int i);`
- `const wchar_t &operator[](int i) const;`
- `bool operator==(const String &s) const;`
- `bool operator!=(const String &s) const;`
- `bool operator==(const char *s) const;`
- `bool operator!=(const char *s) const;`
- `bool operator==(const wchar_t *s) const;`
- `bool operator!=(const wchar_t *s) const;`
- `String &operator+=(const String &s);`
- `String &operator+=(const wchar_t* s);`
- `String &operator+=(const char* s);`
- `String &operator+=(wchar_t c);`
- `String &operator+=(char c);`
- `String &operator=(const String &s);`
- `String &operator=(const std::string &s);`
- `String &operator=(const std::wstring &s);`
- `String &operator=(const wchar_t *s);`
- `String &operator=(char c);`
- `String &operator=(wchar_t c);`
- `String &operator=(const char *s);`
- `String &operator=(const ByteVector &v);`
- `void swap(String &s) noexcept;`
- `bool operator<(const String &s) const;`

**`enum Type` — `EXPOSE`.** Values: `Latin1 = 0`, `UTF16 = 1`, `UTF16BE = 2`, `UTF8 = 3`, `UTF16LE = 4`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `toolkit/tlist.h`

**`List` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `using Iterator = typename std::list<T>::iterator;`
- `using ConstIterator = typename std::list<T>::const_iterator;`
- `List();`
- `List(const List<T> &l);`
- `List(std::initializer_list<T> init);`
- `~List();`
- `Iterator begin();`
- `ConstIterator begin() const;`
- `ConstIterator cbegin() const;`
- `Iterator end();`
- `ConstIterator end() const;`
- `ConstIterator cend() const;`
- `Iterator insert(Iterator it, const T &item);`
- `List<T> &sortedInsert(const T &value, bool unique = false);`
- `List<T> &append(const T &item);`
- `List<T> &append(const List<T> &l);`
- `List<T> &prepend(const T &item);`
- `List<T> &prepend(const List<T> &l);`
- `List<T> &clear();`
- `unsigned int size() const;`
- `bool isEmpty() const;`
- `Iterator find(const T &value);`
- `ConstIterator find(const T &value) const;`
- `ConstIterator cfind(const T &value) const;`
- `bool contains(const T &value) const;`
- `Iterator erase(Iterator it);`
- `const T &front() const;`
- `T &front();`
- `const T &back() const;`
- `T &back();`
- `void setAutoDelete(bool autoDelete);`
- `bool autoDelete() const;`
- `T &operator[](unsigned int i);`
- `const T &operator[](unsigned int i) const;`
- `List<T> &operator=(const List<T> &l);`
- `List<T> &operator=(std::initializer_list<T> init);`
- `void swap(List<T> &l) noexcept;`
- `bool operator==(const List<T> &l) const;`
- `bool operator!=(const List<T> &l) const;`
- `void sort();`
- `template<class Compare> void sort(Compare&& comp);`

### `toolkit/tstringlist.h`

**`StringList` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `TAGLIB_EXPORT StringList();`
- `TAGLIB_EXPORT StringList(const StringList &l);`
- `TAGLIB_EXPORT StringList(std::initializer_list<String> init);`
- `TAGLIB_EXPORT StringList &operator=(const StringList &);`
- `TAGLIB_EXPORT StringList &operator=(std::initializer_list<String> init);`
- `TAGLIB_EXPORT StringList(const String &s);`
- `TAGLIB_EXPORT StringList(const ByteVectorList &bl, String::Type t = String::Latin1);`
- `TAGLIB_EXPORT ~StringList();`
- `TAGLIB_EXPORT String toString(const String &separator = " ") const;`
- `TAGLIB_EXPORT StringList &append(const String &s);`
- `TAGLIB_EXPORT StringList &append(const StringList &l);`
- `TAGLIB_EXPORT static StringList split(const String &s, const String &pattern);`

### `toolkit/tbytevector.h`

**`ByteVector` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `using Iterator = std::vector<char>::iterator;`
- `using ConstIterator = std::vector<char>::const_iterator;`
- `using ReverseIterator = std::vector<char>::reverse_iterator;`
- `using ConstReverseIterator = std::vector<char>::const_reverse_iterator;`
- `ByteVector();`
- `ByteVector(unsigned int size, char value = 0);`
- `ByteVector(const ByteVector &v);`
- `ByteVector(const ByteVector &v, unsigned int offset, unsigned int length);`
- `ByteVector(char c);`
- `ByteVector(const char *data, unsigned int length);`
- `ByteVector(const char *data);`
- `~ByteVector();`
- `ByteVector &setData(const char *s, unsigned int length);`
- `ByteVector &setData(const char *data);`
- `char *data();`
- `const char *data() const;`
- `ByteVector mid(unsigned int index, unsigned int length = 0xffffffff) const;`
- `char at(unsigned int index) const;`
- `int find(const ByteVector &pattern, unsigned int offset = 0, int byteAlign = 1) const;`
- `int find(char c, unsigned int offset = 0, int byteAlign = 1) const;`
- `int rfind(const ByteVector &pattern, unsigned int offset = 0, int byteAlign = 1) const;`
- `bool containsAt(const ByteVector &pattern, unsigned int offset, unsigned int patternOffset = 0, unsigned int patternLength = 0xffffffff) const;`
- `bool startsWith(const ByteVector &pattern) const;`
- `bool endsWith(const ByteVector &pattern) const;`
- `ByteVector &replace(char oldByte, char newByte);`
- `ByteVector &replace(const ByteVector &pattern, const ByteVector &with);`
- `int endsWithPartialMatch(const ByteVector &pattern) const;`
- `ByteVector &append(const ByteVector &v);`
- `ByteVector &append(char c);`
- `ByteVector &clear();`
- `unsigned int size() const;`
- `ByteVector &resize(unsigned int size, char padding = 0);`
- `Iterator begin();`
- `ConstIterator begin() const;`
- `ConstIterator cbegin() const;`
- `Iterator end();`
- `ConstIterator end() const;`
- `ConstIterator cend() const;`
- `ReverseIterator rbegin();`
- `ConstReverseIterator rbegin() const;`
- `ReverseIterator rend();`
- `ConstReverseIterator rend() const;`
- `bool isEmpty() const;`
- `unsigned int toUInt(bool mostSignificantByteFirst = true) const;`
- `unsigned int toUInt(unsigned int offset, bool mostSignificantByteFirst = true) const;`
- `unsigned int toUInt(unsigned int offset, unsigned int length, bool mostSignificantByteFirst = true) const;`
- `short toShort(bool mostSignificantByteFirst = true) const;`
- `short toShort(unsigned int offset, bool mostSignificantByteFirst = true) const;`
- `unsigned short toUShort(bool mostSignificantByteFirst = true) const;`
- `unsigned short toUShort(unsigned int offset, bool mostSignificantByteFirst = true) const;`
- `long long toLongLong(bool mostSignificantByteFirst = true) const;`
- `long long toLongLong(unsigned int offset, bool mostSignificantByteFirst = true) const;`
- `unsigned long long toULongLong(bool mostSignificantByteFirst = true) const;`
- `unsigned long long toULongLong(unsigned int offset, bool mostSignificantByteFirst = true) const;`
- `float toFloat32LE(size_t offset) const;`
- `float toFloat32BE(size_t offset) const;`
- `double toFloat64LE(size_t offset) const;`
- `double toFloat64BE(size_t offset) const;`
- `long double toFloat80LE(size_t offset) const;`
- `long double toFloat80BE(size_t offset) const;`
- `static ByteVector fromUInt(unsigned int value, bool mostSignificantByteFirst = true);`
- `static ByteVector fromShort(short value, bool mostSignificantByteFirst = true);`
- `static ByteVector fromUShort(unsigned short value, bool mostSignificantByteFirst = true);`
- `static ByteVector fromLongLong(long long value, bool mostSignificantByteFirst = true);`
- `static ByteVector fromULongLong(unsigned long long value, bool mostSignificantByteFirst = true);`
- `static ByteVector fromFloat32LE(float value);`
- `static ByteVector fromFloat32BE(float value);`
- `static ByteVector fromFloat64LE(double value);`
- `static ByteVector fromFloat64BE(double value);`
- `static ByteVector fromCString(const char *s, unsigned int length = 0xffffffff);`
- `const char &operator[](int index) const;`
- `char &operator[](int index);`
- `bool operator==(const ByteVector &v) const;`
- `bool operator!=(const ByteVector &v) const;`
- `bool operator==(const char *s) const;`
- `bool operator!=(const char *s) const;`
- `bool operator<(const ByteVector &v) const;`
- `bool operator>(const ByteVector &v) const;`
- `ByteVector operator+(const ByteVector &v) const;`
- `ByteVector &operator=(const ByteVector &v);`
- `ByteVector &operator=(char c);`
- `ByteVector &operator=(const char *data);`
- `void swap(ByteVector &v) noexcept;`
- `ByteVector toHex() const;`
- `ByteVector toBase64() const;`
- `static ByteVector fromBase64(const ByteVector &);`

### `toolkit/tbytevectorlist.h`

**`ByteVectorList` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `TAGLIB_EXPORT ByteVectorList();`
- `TAGLIB_EXPORT ~ByteVectorList();`
- `TAGLIB_EXPORT ByteVectorList(const ByteVectorList &l);`
- `TAGLIB_EXPORT ByteVectorList(std::initializer_list<ByteVector> init);`
- `TAGLIB_EXPORT ByteVectorList &operator=(const ByteVectorList &);`
- `TAGLIB_EXPORT ByteVectorList &operator=(std::initializer_list<ByteVector> init);`
- `TAGLIB_EXPORT ByteVector toByteVector(const ByteVector &separator = " ") const;`
- `TAGLIB_EXPORT static ByteVectorList split(const ByteVector &v, const ByteVector &pattern, int byteAlign = 1, int max = 0);`

### `toolkit/tvariant.h`

**`Variant` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Variant();`
- `Variant(int val);`
- `Variant(unsigned int val);`
- `Variant(long long val);`
- `Variant(unsigned long long val);`
- `Variant(bool val);`
- `Variant(double val);`
- `Variant(const char *val);`
- `Variant(const TagLib::String &val);`
- `Variant(const TagLib::StringList &val);`
- `Variant(const TagLib::ByteVector &val);`
- `Variant(const TagLib::ByteVectorList &val);`
- `Variant(const TagLib::List<TagLib::Variant> &val);`
- `Variant(const TagLib::Map<TagLib::String, TagLib::Variant> &val);`
- `Variant(const Variant &v);`
- `~Variant();`
- `Type type() const;`
- `bool isEmpty() const;`
- `int toInt(bool *ok = nullptr) const;`
- `unsigned int toUInt(bool *ok = nullptr) const;`
- `long long toLongLong(bool *ok = nullptr) const;`
- `unsigned long long toULongLong(bool *ok = nullptr) const;`
- `bool toBool(bool *ok = nullptr) const;`
- `double toDouble(bool *ok = nullptr) const;`
- `TagLib::String toString(bool *ok = nullptr) const;`
- `TagLib::StringList toStringList(bool *ok = nullptr) const;`
- `TagLib::ByteVector toByteVector(bool *ok = nullptr) const;`
- `TagLib::ByteVectorList toByteVectorList(bool *ok = nullptr) const;`
- `TagLib::List<TagLib::Variant> toList(bool *ok = nullptr) const;`
- `TagLib::Map<TagLib::String, TagLib::Variant> toMap(bool *ok = nullptr) const;`
- `template<typename T> T value(bool *ok = nullptr) const;`
- `bool operator==(const Variant &v) const;`
- `bool operator!=(const Variant &v) const;`
- `Variant &operator=(const Variant &v);`

**`enum Type` — `EXPOSE`.** Values: `Void`, `Bool`, `Int`, `UInt`, `LongLong`, `ULongLong`, `Double`, `String`, `StringList`, `ByteVector`, `ByteVectorList`, `VariantList`, `VariantMap`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `toolkit/tbytevectorstream.h`

**`ByteVectorStream` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `ByteVectorStream(const ByteVector &data);`
- `~ByteVectorStream() override;`
- `ByteVectorStream(const ByteVectorStream &) = delete;`
- `ByteVectorStream &operator=(const ByteVectorStream &) = delete;`
- `FileName name() const override;`
- `ByteVector readBlock(size_t length) override;`
- `void writeBlock(const ByteVector &data) override;`
- `void insert(const ByteVector &data, offset_t start = 0, size_t replace = 0) override;`
- `void removeBlock(offset_t start = 0, size_t length = 0) override;`
- `bool readOnly() const override;`
- `bool isOpen() const override;`
- `void seek(offset_t offset, Position p = Beginning) override;`
- `void clear() override;`
- `offset_t tell() const override;`
- `offset_t length() override;`
- `void truncate(offset_t length) override;`
- `ByteVector *data();`

### `toolkit/tiostream.h`

**`FileName` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `FileName(const wchar_t *name);`
- `FileName(const char *name);`
- `FileName(const FileName &name);`
- `operator const wchar_t *() const;`
- `const std::wstring &wstr() const;`
- `String toString() const;`

**`IOStream` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `IOStream();`
- `virtual ~IOStream();`
- `IOStream(const IOStream &) = delete;`
- `IOStream &operator=(const IOStream &) = delete;`
- `virtual FileName name() const = 0;`
- `virtual ByteVector readBlock(size_t length) = 0;`
- `virtual void writeBlock(const ByteVector &data) = 0;`
- `virtual void insert(const ByteVector &data, offset_t start = 0, size_t replace = 0) = 0;`
- `virtual void removeBlock(offset_t start = 0, size_t length = 0) = 0;`
- `virtual bool readOnly() const = 0;`
- `virtual bool isOpen() const = 0;`
- `virtual void seek(offset_t offset, Position p = Beginning) = 0;`
- `virtual void clear();`
- `virtual offset_t tell() const = 0;`
- `virtual offset_t length() = 0;`
- `virtual void truncate(offset_t length) = 0;`

**`enum Position` — `EXPOSE`.** Values: `Beginning`, `Current`, `End`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `toolkit/tfile.h`

**`File` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `virtual ~File();`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `FileName name() const;`
- `virtual Tag *tag() const = 0;`
- `virtual PropertyMap properties() const;`
- `virtual void removeUnsupportedProperties(const StringList& properties);`
- `virtual PropertyMap setProperties(const PropertyMap &properties);`
- `virtual StringList complexPropertyKeys() const;`
- `virtual List<VariantMap> complexProperties(const String &key) const;`
- `virtual bool setComplexProperties(const String &key, const List<VariantMap> &value);`
- `virtual AudioProperties *audioProperties() const = 0;`
- `virtual bool save() = 0;`
- `ByteVector readBlock(size_t length);`
- `void writeBlock(const ByteVector &data);`
- `offset_t find(const ByteVector &pattern, offset_t fromOffset = 0, const ByteVector &before = ByteVector());`
- `offset_t rfind(const ByteVector &pattern, offset_t fromOffset = 0, const ByteVector &before = ByteVector());`
- `void insert(const ByteVector &data, offset_t start = 0, size_t replace = 0);`
- `void removeBlock(offset_t start = 0, size_t length = 0);`
- `bool readOnly() const;`
- `bool isOpen() const;`
- `bool isValid() const;`
- `void seek(offset_t offset, Position p = Beginning);`
- `void clear();`
- `offset_t tell() const;`
- `offset_t length();`

**`enum Position` — `EXPOSE`.** Values: `Beginning`, `Current`, `End`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

**`enum StripTags` — `EXPOSE`.** Values: `StripNone`, `StripOthers`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

**`enum DuplicateTags` — `EXPOSE`.** Values: `Duplicate`, `DoNotDuplicate`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `toolkit/tfilestream.h`

**`FileStream` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `FileStream(FileName fileName, bool openReadOnly = false);`
- `FileStream(int fileDescriptor, bool openReadOnly = false);`
- `~FileStream() override;`
- `FileStream(const FileStream &) = delete;`
- `FileStream &operator=(const FileStream &) = delete;`
- `FileName name() const override;`
- `ByteVector readBlock(size_t length) override;`
- `void writeBlock(const ByteVector &data) override;`
- `void insert(const ByteVector &data, offset_t start = 0, size_t replace = 0) override;`
- `void removeBlock(offset_t start = 0, size_t length = 0) override;`
- `bool readOnly() const override;`
- `bool isOpen() const override;`
- `void seek(offset_t offset, Position p = Beginning) override;`
- `void clear() override;`
- `offset_t tell() const override;`
- `offset_t length() override;`
- `void truncate(offset_t length) override;`

### `toolkit/tmap.h`

**`Map` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `using Iterator = typename std::map<class Key, class T>::iterator;`
- `using ConstIterator = typename std::map<class Key, class T>::const_iterator;`
- `using Iterator = typename std::map<Key, T>::iterator;`
- `using ConstIterator = typename std::map<Key, T>::const_iterator;`
- `Map();`
- `Map(const Map<Key, T> &m);`
- `Map(std::initializer_list<std::pair<const Key, T>> init);`
- `~Map();`
- `Iterator begin();`
- `ConstIterator begin() const;`
- `ConstIterator cbegin() const;`
- `Iterator end();`
- `ConstIterator end() const;`
- `ConstIterator cend() const;`
- `Map<Key, T> &insert(const Key &key, const T &value);`
- `Map<Key, T> &clear();`
- `unsigned int size() const;`
- `bool isEmpty() const;`
- `Iterator find(const Key &key);`
- `ConstIterator find(const Key &key) const;`
- `bool contains(const Key &key) const;`
- `Map<Key, T> &erase(Iterator it);`
- `Map<Key, T> &erase(const Key &key);`
- `T value(const Key &key, const T &defaultValue = T()) const;`
- `const T &operator[](const Key &key) const;`
- `T &operator[](const Key &key);`
- `Map<Key, T> &operator=(const Map<Key, T> &m);`
- `Map<Key, T> &operator=(std::initializer_list<std::pair<const Key, T>> init);`
- `void swap(Map<Key, T> &m) noexcept;`
- `bool operator==(const Map<Key, T> &m) const;`
- `bool operator!=(const Map<Key, T> &m) const;`

### `toolkit/tpropertymap.h`

**`PropertyMap` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `using Iterator = SimplePropertyMap::Iterator;`
- `using ConstIterator = SimplePropertyMap::ConstIterator;`
- `TAGLIB_EXPORT PropertyMap();`
- `TAGLIB_EXPORT PropertyMap(const PropertyMap &m);`
- `TAGLIB_EXPORT PropertyMap &operator=(const PropertyMap &other);`
- `TAGLIB_EXPORT PropertyMap(const SimplePropertyMap &m);`
- `TAGLIB_EXPORT ~PropertyMap();`
- `TAGLIB_EXPORT bool insert(const String &key, const StringList &values);`
- `TAGLIB_EXPORT bool replace(const String &key, const StringList &values);`
- `TAGLIB_EXPORT Iterator find(const String &key);`
- `TAGLIB_EXPORT ConstIterator find(const String &key) const;`
- `TAGLIB_EXPORT bool contains(const String &key) const;`
- `TAGLIB_EXPORT bool contains(const PropertyMap &other) const;`
- `TAGLIB_EXPORT PropertyMap &erase(const String &key);`
- `TAGLIB_EXPORT PropertyMap &erase(const PropertyMap &other);`
- `TAGLIB_EXPORT PropertyMap &merge(const PropertyMap &other);`
- `TAGLIB_EXPORT StringList value(const String &key, const StringList &defaultValue = StringList()) const;`
- `TAGLIB_EXPORT const StringList &operator[](const String &key) const;`
- `TAGLIB_EXPORT StringList &operator[](const String &key);`
- `TAGLIB_EXPORT bool operator==(const PropertyMap &other) const;`
- `TAGLIB_EXPORT bool operator!=(const PropertyMap &other) const;`
- `TAGLIB_EXPORT const StringList &unsupportedData() const;`
- `TAGLIB_EXPORT void addUnsupportedData(const String &key);`
- `TAGLIB_EXPORT void removeEmpty();`
- `TAGLIB_EXPORT String toString() const;`

### `toolkit/tdebuglistener.h`

**`DebugListener` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `DebugListener();`
- `virtual ~DebugListener();`
- `DebugListener(const DebugListener &) = delete;`
- `DebugListener &operator=(const DebugListener &) = delete;`
- `virtual void printMessage(const String &msg) = 0;`

### `toolkit/tversionnumber.h`

**`VersionNumber` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `constexpr VersionNumber(unsigned int major, unsigned int minor, unsigned int patch = 0) : m_combined(((major & 0xff) << 16) | ((minor & 0xff) << 8) | (patch & 0xff));`
- `constexpr unsigned int combinedVersion() const;`
- `constexpr unsigned int majorVersion() const;`
- `constexpr unsigned int minorVersion() const;`
- `constexpr unsigned int patchVersion() const;`
- `constexpr bool operator==(const VersionNumber &rhs) const;`
- `constexpr bool operator!=(const VersionNumber &rhs) const;`
- `constexpr bool operator<(const VersionNumber &rhs) const;`
- `constexpr bool operator>(const VersionNumber &rhs) const;`
- `constexpr bool operator<=(const VersionNumber &rhs) const;`
- `constexpr bool operator>=(const VersionNumber &rhs) const;`
- `String toString() const;`

### `mpeg/mpegfile.h`

**`File` — `WRAPPER`.** Phase 4.12.2 exposes source APE/ID3v1 presence and the detached `Properties` values for Monkey's Audio sessions; common properties, selective tag creation/removal, and save continue through existing session operations. Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle readStyle = Properties::Average, ID3v2::FrameFactory *frameFactory = nullptr);`
- `TAGLIB_DEPRECATED File(FileName file, ID3v2::FrameFactory *frameFactory, bool readProperties = true, Properties::ReadStyle readStyle = Properties::Average);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle readStyle = Properties::Average, ID3v2::FrameFactory *frameFactory = nullptr);`
- `TAGLIB_DEPRECATED File(IOStream *stream, ID3v2::FrameFactory *frameFactory, bool readProperties = true, Properties::ReadStyle readStyle = Properties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `Tag *tag() const override;`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &properties) override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `bool save(int tags, StripTags strip = StripOthers, ID3v2::Version version = ID3v2::v4, DuplicateTags duplicate = Duplicate);`
- `ID3v2::Tag *ID3v2Tag(bool create = false);`
- `ID3v1::Tag *ID3v1Tag(bool create = false);`
- `APE::Tag *APETag(bool create = false);`
- `bool strip(int tags = AllTags, bool freeMemory = true);`
- `offset_t firstFrameOffset();`
- `offset_t nextFrameOffset(offset_t position);`
- `offset_t previousFrameOffset(offset_t position);`
- `offset_t lastFrameOffset();`
- `bool hasID3v1Tag() const;`
- `bool hasID3v2Tag() const;`
- `bool hasAPETag() const;`
- `static bool isSupported(IOStream *stream);`

**`enum TagTypes` — `EXPOSE`.** Values: `NoTags = 0x0000`, `ID3v1 = 0x0001`, `ID3v2 = 0x0002`, `APE = 0x0004`, `AllTags = 0xffff`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mpeg/mpegproperties.h`

**`Properties` — `WRAPPER`.** Phase 4.12.2 exposes all seven measurements through `ApeAudioProperties`, normalizes invalid negative signed measurements to zero, and widens `sampleFrames()` from unsigned 32-bit to Kotlin `Long`. Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(File *file, ReadStyle style = Average);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `const XingHeader *xingHeader() const;`
- `Header::Version version() const;`
- `int layer() const;`
- `bool protectionEnabled() const;`
- `Header::ChannelMode channelMode() const;`
- `Header::ChannelConfiguration channelConfiguration() const;`
- `bool isADTS() const;`
- `bool isCopyrighted() const;`
- `bool isOriginal() const;`

### `mpeg/mpegheader.h`

**`Header` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Header(File *file, offset_t offset, bool checkLength = true);`
- `Header(const Header &h);`
- `~Header();`
- `bool isValid() const;`
- `Version version() const;`
- `int layer() const;`
- `bool protectionEnabled() const;`
- `int bitrate() const;`
- `int sampleRate() const;`
- `bool isPadded() const;`
- `ChannelMode channelMode() const;`
- `ChannelConfiguration channelConfiguration() const;`
- `bool isADTS() const;`
- `bool isCopyrighted() const;`
- `bool isOriginal() const;`
- `int frameLength() const;`
- `int samplesPerFrame() const;`
- `Header &operator=(const Header &h);`

**`enum Version` — `EXPOSE`.** Values: `Version1 = 0`, `Version2 = 1`, `Version2_5 = 2`, `Version4 = 3`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

**`enum ChannelMode` — `EXPOSE`.** Values: `Stereo = 0`, `JointStereo = 1`, `DualChannel = 2`, `SingleChannel = 3`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

**`enum ChannelConfiguration` — `EXPOSE`.** Values: `Custom = 0`, `FrontCenter = 1`, `FrontLeftRight = 2`, `FrontCenterLeftRight = 3`, `FrontCenterLeftRightBackCenter = 4`, `FrontCenterLeftRightBackLeftRight = 5`, `FrontCenterLeftRightBackLeftRightLFE = 6`, `FrontCenterLeftRightSideLeftRightBackLeftRightLFE = 7`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mpeg/xingheader.h`

**`XingHeader` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `XingHeader(const ByteVector &data);`
- `~XingHeader();`
- `XingHeader(const XingHeader &) = delete;`
- `XingHeader &operator=(const XingHeader &) = delete;`
- `bool isValid() const;`
- `unsigned int totalFrames() const;`
- `unsigned int totalSize() const;`
- `HeaderType type() const;`

**`enum HeaderType` — `EXPOSE`.** Values: `Invalid = 0`, `Xing = 1`, `VBRI = 2`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mpeg/id3v1/id3v1tag.h`

**`StringHandler` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `StringHandler();`
- `virtual ~StringHandler();`
- `StringHandler(const StringHandler &) = delete;`
- `StringHandler &operator=(const StringHandler &) = delete;`
- `virtual String parse(const ByteVector &data) const;`
- `virtual ByteVector render(const String &s) const;`

**`Tag` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Tag();`
- `Tag(File *file, offset_t tagOffset);`
- `~Tag() override;`
- `Tag(const Tag &) = delete;`
- `Tag &operator=(const Tag &) = delete;`
- `ByteVector render() const;`
- `static ByteVector fileIdentifier();`
- `String title() const override;`
- `String artist() const override;`
- `String album() const override;`
- `String comment() const override;`
- `String genre() const override;`
- `unsigned int year() const override;`
- `unsigned int track() const override;`
- `void setTitle(const String &s) override;`
- `void setArtist(const String &s) override;`
- `void setAlbum(const String &s) override;`
- `void setComment(const String &s) override;`
- `void setGenre(const String &s) override;`
- `void setYear(unsigned int i) override;`
- `void setTrack(unsigned int i) override;`
- `unsigned int genreNumber() const;`
- `void setGenreNumber(unsigned int i);`
- `static void setStringHandler(const StringHandler *handler);`

### ID3v1 TagLib-Android binding (Phase 4.9.1)

`TagSession.id3v1TagInfo()` returns null when the active format has no ID3v1 accessor or no current ID3v1 tag. For a present tag it reports `ID3V1_0` or `ID3V1_1` using TagLib 2.3.2's parser rule: the reserved penultimate comment byte is zero and the final track byte is non-zero. The model also reports the raw unsigned genre byte, parsed track number, the default `ISO_8859_1` text encoding, and source/write field-width information. This version is inferred from the state TagLib exposes; TagLib has no public ID3v1 version accessor.

`TagSession.id3v1GenreNumber()` reads the raw 0..255 genre byte. `setId3v1GenreNumber()` writes that byte directly and requires an existing ID3v1 tag; it does not map through the canonical genre table. The raw setter is also available in `TagWriteTransaction`. `Id3v1Genres` obtains the canonical ordered list from `ID3v1::genreList()` at runtime. `nameOf()` returns null for values outside the list, and `indexOf()` is case-sensitive like `ID3v1::genreIndex()`.

Family-scoped `setProperties`, `updateProperties`, and `mergeProperties` validate the values actually consumed by TagLib's `Tag::setProperties()`: TITLE/ARTIST/ALBUM are at most 30 Latin-1 bytes, COMMENT at most 28 bytes, DATE is 0..9999 in at most four decimal digits, TRACKNUMBER is 1..255, and GENRE must exactly match a canonical TagLib genre name. Extra values remain TagLib-unhandled rather than being treated as the field value. Kotlin preflight and native validation both enforce these constraints. Unrelated updates, merges and selective property removals preserve the raw genre byte, including values unknown to the canonical table; an explicit GENRE change/removal or full property replacement retains normal PropertyMap semantics. TagLib's `render()` always emits the 28-byte comment plus separator and track layout; therefore saving an ID3v1.0 source normalizes it to the ID3v1.1 layout. No global `StringHandler` override is installed because TagLib's handler is process-global.

The ID3v1 adapter is available through TagLib accessors for MPEG, FLAC, APE, MPC, TrueAudio and WavPack. Existing `createTag(AudioTagType.ID3V1)` and `stripTag(AudioTagType.ID3V1)` remain the explicit creation/removal operations where the concrete file API supports them.

### `mpeg/id3v2/id3v2.h`

**`enum Version` — `EXPOSE`.** Values: `v3 = 3`, `v4 = 4`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mpeg/id3v2/id3v2extendedheader.h`

**`ExtendedHeader` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `ExtendedHeader();`
- `~ExtendedHeader();`
- `ExtendedHeader(const ExtendedHeader &) = delete;`
- `ExtendedHeader &operator=(const ExtendedHeader &) = delete;`
- `unsigned int size() const;`
- `void setData(const ByteVector &data);`

### `mpeg/id3v2/id3v2frame.h`

**`Frame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations. Generic frame snapshots and binary construction are exposed by phase 4.9.3; typed subclass field editing remains deferred.

- `virtual ~Frame();`
- `Frame(const Frame &) = delete;`
- `Frame &operator=(const Frame &) = delete;`
- `ByteVector frameID() const;`
- `unsigned int size() const;`
- `unsigned int headerSize() const;`
- `void setData(const ByteVector &data);`
- `virtual void setText(const String &text);`
- `virtual String toString() const = 0;`
- `virtual StringList toStringList() const;`
- `ByteVector render() const;`
- `Header *header() const;`
- `static ByteVector textDelimiter(String::Type t);`
- `static ByteVector keyToFrameID(const String &);`
- `static String frameIDToKey(const ByteVector &);`
- `static const String instrumentPrefix;`
- `static const String commentPrefix;`
- `static const String lyricsPrefix;`
- `static const String urlPrefix;`

**`Frame::Header` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `explicit Header(const ByteVector &data, unsigned int version = 4);`
- `virtual ~Header();`
- `Header(const Header &) = delete;`
- `Header &operator=(const Header &) = delete;`
- `void setData(const ByteVector &data, unsigned int version = 4);`
- `ByteVector frameID() const;`
- `void setFrameID(const ByteVector &id);`
- `unsigned int frameSize() const;`
- `void setFrameSize(unsigned int size);`
- `unsigned int version() const;`
- `void setVersion(unsigned int version);`
- `unsigned int size() const;`
- `bool tagAlterPreservation() const;`
- `void setTagAlterPreservation(bool preserve);`
- `bool fileAlterPreservation() const;`
- `bool readOnly() const;`
- `bool groupingIdentity() const;`
- `bool compression() const;`
- `bool encryption() const;`
- `bool unsynchronisation() const;`
- `bool dataLengthIndicator() const;`
- `ByteVector render() const;`

### `mpeg/id3v2/id3v2header.h`

**`Header` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Header();`
- `Header(const ByteVector &data);`
- `~Header();`
- `Header(const Header &) = delete;`
- `Header &operator=(const Header &) = delete;`
- `unsigned int majorVersion() const;`
- `void setMajorVersion(unsigned int version);`
- `unsigned int revisionNumber() const;`
- `bool unsynchronisation() const;`
- `bool extendedHeader() const;`
- `bool experimentalIndicator() const;`
- `bool footerPresent() const;`
- `unsigned int tagSize() const;`
- `unsigned int completeTagSize() const;`
- `void setTagSize(unsigned int s);`
- `static unsigned int size();`
- `static ByteVector fileIdentifier();`
- `void setData(const ByteVector &data);`
- `ByteVector render() const;`

### `mpeg/id3v2/id3v2footer.h`

**`Footer` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Footer();`
- `~Footer();`
- `Footer(const Footer &) = delete;`
- `Footer &operator=(const Footer &) = delete;`
- `static unsigned int size();`
- `ByteVector render(const Header *header) const;`

### `mpeg/id3v2/id3v2framefactory.h`

**`FrameFactory` — `WRAPPER`.** `instance()` and `createFrame(const ByteVector &, const Header *)` are used internally by the phase 4.9.3 generic binary frame API; custom factory subclassing and property-specific frame construction remain internal.

- `FrameFactory(const FrameFactory &) = delete;`
- `FrameFactory &operator=(const FrameFactory &) = delete;`
- `static FrameFactory *instance();`
- `virtual Frame *createFrame(const ByteVector &origData, const Header *tagHeader) const;`
- `virtual Frame *createFrameForProperty( const String &key, const StringList &values) const;`
- `virtual void rebuildAggregateFrames(ID3v2::Tag *tag) const;`
- `String::Type defaultTextEncoding() const;`
- `void setDefaultTextEncoding(String::Type encoding);`
- `bool isUsingDefaultTextEncoding() const;`

### `mpeg/id3v2/id3v2tag.h`

**`Latin1StringHandler` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Latin1StringHandler();`
- `virtual ~Latin1StringHandler();`
- `Latin1StringHandler(const Latin1StringHandler &) = delete;`
- `Latin1StringHandler &operator=(const Latin1StringHandler &) = delete;`
- `virtual String parse(const ByteVector &data) const;`

**`Tag` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations. Phase 4.9.3 uses ordered frame enumeration, add, indexed remove/rebuild, and remove-by-ID operations.

- `Tag();`
- `Tag(File *file, offset_t tagOffset, const FrameFactory *factory = FrameFactory::instance());`
- `~Tag() override;`
- `Tag(const Tag &) = delete;`
- `Tag &operator=(const Tag &) = delete;`
- `String title() const override;`
- `String artist() const override;`
- `String album() const override;`
- `String comment() const override;`
- `String genre() const override;`
- `unsigned int year() const override;`
- `unsigned int track() const override;`
- `void setTitle(const String &s) override;`
- `void setArtist(const String &s) override;`
- `void setAlbum(const String &s) override;`
- `void setComment(const String &s) override;`
- `void setGenre(const String &s) override;`
- `void setYear(unsigned int i) override;`
- `void setTrack(unsigned int i) override;`
- `bool isEmpty() const override;`
- `Header *header() const;`
- `ExtendedHeader *extendedHeader() const;`
- `const FrameListMap &frameListMap() const;`
- `const FrameList &frameList() const;`
- `const FrameList &frameList(const ByteVector &frameID) const;`
- `void addFrame(Frame *frame);`
- `void removeFrame(Frame *frame, bool del = true);`
- `void removeFrames(const ByteVector &id);`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &properties) override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `StringList complexPropertyKeys() const override;`
- `List<VariantMap> complexProperties(const String &key) const override;`
- `bool setComplexProperties(const String &key, const List<VariantMap> &value) override;`
- `ByteVector render() const;`
- `ByteVector render(Version version) const;`
- `static Latin1StringHandler const *latin1StringHandler();`
- `static void setLatin1StringHandler(const Latin1StringHandler *handler);`

### `mpeg/id3v2/frames/attachedpictureframe.h`

**`AttachedPictureFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `DECLARE_PICTURE_TYPE_ENUM(Type) AttachedPictureFrame();`
- `explicit AttachedPictureFrame(const ByteVector &data);`
- `~AttachedPictureFrame() override;`
- `AttachedPictureFrame(const AttachedPictureFrame &) = delete;`
- `AttachedPictureFrame &operator=(const AttachedPictureFrame &) = delete;`
- `String toString() const override;`
- `StringList toStringList() const override;`
- `String::Type textEncoding() const;`
- `void setTextEncoding(String::Type t);`
- `String mimeType() const;`
- `void setMimeType(const String &m);`
- `Type type() const;`
- `void setType(Type t);`
- `String description() const;`
- `void setDescription(const String &desc);`
- `ByteVector picture() const;`
- `void setPicture(const ByteVector &p);`

**`enum Type` — `EXPOSE`.** Values: `Other=0x00`, `FileIcon=0x01`, `OtherFileIcon=0x02`, `FrontCover=0x03`, `BackCover=0x04`, `LeafletPage=0x05`, `Media=0x06`, `LeadArtist=0x07`, `Artist=0x08`, `Conductor=0x09`, `Band=0x0A`, `Composer=0x0B`, `Lyricist=0x0C`, `RecordingLocation=0x0D`, `DuringRecording=0x0E`, `DuringPerformance=0x0F`, `MovieScreenCapture=0x10`, `ColouredFish=0x11`, `Illustration=0x12`, `BandLogo=0x13`, `PublisherLogo=0x14`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mpeg/id3v2/frames/commentsframe.h`

**`CommentsFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `explicit CommentsFrame(String::Type encoding = String::Latin1);`
- `explicit CommentsFrame(const ByteVector &data);`
- `~CommentsFrame() override;`
- `CommentsFrame(const CommentsFrame &) = delete;`
- `CommentsFrame &operator=(const CommentsFrame &) = delete;`
- `String toString() const override;`
- `ByteVector language() const;`
- `String description() const;`
- `String text() const;`
- `void setLanguage(const ByteVector &languageEncoding);`
- `void setDescription(const String &s);`
- `void setText(const String &s) override;`
- `String::Type textEncoding() const;`
- `void setTextEncoding(String::Type encoding);`
- `PropertyMap asProperties() const override;`
- `static CommentsFrame *findByDescription(const Tag *tag, const String &d);`

### `mpeg/id3v2/frames/eventtimingcodesframe.h`

**`EventTimingCodesFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `using SynchedEventList = TagLib::List<SynchedEvent>;`
- `explicit EventTimingCodesFrame();`
- `explicit EventTimingCodesFrame(const ByteVector &data);`
- `~EventTimingCodesFrame() override;`
- `EventTimingCodesFrame(const EventTimingCodesFrame &) = delete;`
- `EventTimingCodesFrame &operator=(const EventTimingCodesFrame &) = delete;`
- `String toString() const override;`
- `TimestampFormat timestampFormat() const;`
- `SynchedEventList synchedEvents() const;`
- `void setTimestampFormat(TimestampFormat f);`
- `void setSynchedEvents(const SynchedEventList &e);`

**`SynchedEvent` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `SynchedEvent(unsigned int ms, EventType t) : time(ms), type(t);`
- `unsigned int time;`
- `EventType type;`

**`enum TimestampFormat` — `EXPOSE`.** Values: `Unknown = 0x00`, `AbsoluteMpegFrames = 0x01`, `AbsoluteMilliseconds = 0x02`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

**`enum EventType` — `EXPOSE`.** Values: `Padding = 0x00`, `EndOfInitialSilence = 0x01`, `IntroStart = 0x02`, `MainPartStart = 0x03`, `OutroStart = 0x04`, `OutroEnd = 0x05`, `VerseStart = 0x06`, `RefrainStart = 0x07`, `InterludeStart = 0x08`, `ThemeStart = 0x09`, `VariationStart = 0x0a`, `KeyChange = 0x0b`, `TimeChange = 0x0c`, `MomentaryUnwantedNoise = 0x0d`, `SustainedNoise = 0x0e`, `SustainedNoiseEnd = 0x0f`, `IntroEnd = 0x10`, `MainPartEnd = 0x11`, `VerseEnd = 0x12`, `RefrainEnd = 0x13`, `ThemeEnd = 0x14`, `Profanity = 0x15`, `ProfanityEnd = 0x16`, `NotPredefinedSynch0 = 0xe0`, `NotPredefinedSynch1 = 0xe1`, `NotPredefinedSynch2 = 0xe2`, `NotPredefinedSynch3 = 0xe3`, `NotPredefinedSynch4 = 0xe4`, `NotPredefinedSynch5 = 0xe5`, `NotPredefinedSynch6 = 0xe6`, `NotPredefinedSynch7 = 0xe7`, `NotPredefinedSynch8 = 0xe8`, `NotPredefinedSynch9 = 0xe9`, `NotPredefinedSynchA = 0xea`, `NotPredefinedSynchB = 0xeb`, `NotPredefinedSynchC = 0xec`, `NotPredefinedSynchD = 0xed`, `NotPredefinedSynchE = 0xee`, `NotPredefinedSynchF = 0xef`, `AudioEnd = 0xfd`, `AudioFileEnds = 0xfe`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mpeg/id3v2/frames/generalencapsulatedobjectframe.h`

**`GeneralEncapsulatedObjectFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `GeneralEncapsulatedObjectFrame();`
- `explicit GeneralEncapsulatedObjectFrame(const ByteVector &data);`
- `~GeneralEncapsulatedObjectFrame() override;`
- `GeneralEncapsulatedObjectFrame(const GeneralEncapsulatedObjectFrame &) = delete;`
- `GeneralEncapsulatedObjectFrame &operator=(const GeneralEncapsulatedObjectFrame &) = delete;`
- `String toString() const override;`
- `StringList toStringList() const override;`
- `String::Type textEncoding() const;`
- `void setTextEncoding(String::Type encoding);`
- `String mimeType() const;`
- `void setMimeType(const String &type);`
- `String fileName() const;`
- `void setFileName(const String &name);`
- `String description() const;`
- `void setDescription(const String &desc);`
- `ByteVector object() const;`
- `void setObject(const ByteVector &data);`

### `mpeg/id3v2/frames/ownershipframe.h`

**`OwnershipFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `explicit OwnershipFrame(String::Type encoding = String::Latin1);`
- `explicit OwnershipFrame(const ByteVector &data);`
- `~OwnershipFrame() override;`
- `OwnershipFrame(const OwnershipFrame &) = delete;`
- `OwnershipFrame &operator=(const OwnershipFrame &) = delete;`
- `String toString() const override;`
- `StringList toStringList() const override;`
- `String datePurchased() const;`
- `void setDatePurchased(const String &s);`
- `String pricePaid() const;`
- `void setPricePaid(const String &s);`
- `String seller() const;`
- `void setSeller(const String &seller);`
- `String::Type textEncoding() const;`
- `void setTextEncoding(String::Type encoding);`

### `mpeg/id3v2/frames/popularimeterframe.h`

**`PopularimeterFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `explicit PopularimeterFrame();`
- `explicit PopularimeterFrame(const ByteVector &data);`
- `~PopularimeterFrame() override;`
- `PopularimeterFrame(const PopularimeterFrame &) = delete;`
- `PopularimeterFrame &operator=(const PopularimeterFrame &) = delete;`
- `String toString() const override;`
- `StringList toStringList() const override;`
- `String email() const;`
- `void setEmail(const String &s);`
- `int rating() const;`
- `void setRating(int s);`
- `unsigned int counter() const;`
- `void setCounter(unsigned int s);`

### `mpeg/id3v2/frames/relativevolumeframe.h`

**`RelativeVolumeFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `RelativeVolumeFrame();`
- `RelativeVolumeFrame(const ByteVector &data);`
- `~RelativeVolumeFrame() override;`
- `RelativeVolumeFrame(const RelativeVolumeFrame &) = delete;`
- `RelativeVolumeFrame &operator=(const RelativeVolumeFrame &) = delete;`
- `String toString() const override;`
- `List<ChannelType> channels() const;`
- `short volumeAdjustmentIndex(ChannelType type = MasterVolume) const;`
- `void setVolumeAdjustmentIndex(short index, ChannelType type = MasterVolume);`
- `float volumeAdjustment(ChannelType type = MasterVolume) const;`
- `void setVolumeAdjustment(float adjustment, ChannelType type = MasterVolume);`
- `PeakVolume peakVolume(ChannelType type = MasterVolume) const;`
- `void setPeakVolume(const PeakVolume &peak, ChannelType type = MasterVolume);`
- `String identification() const;`
- `void setIdentification(const String &s);`

**`PeakVolume` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `ByteVector peakVolume;`

**`enum ChannelType` — `EXPOSE`.** Values: `Other = 0x00`, `MasterVolume = 0x01`, `FrontRight = 0x02`, `FrontLeft = 0x03`, `BackRight = 0x04`, `BackLeft = 0x05`, `FrontCentre = 0x06`, `BackCentre = 0x07`, `Subwoofer = 0x08`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mpeg/id3v2/frames/synchronizedlyricsframe.h`

**`SynchronizedLyricsFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `using SynchedTextList = TagLib::List<SynchedText>;`
- `explicit SynchronizedLyricsFrame(String::Type encoding = String::Latin1);`
- `explicit SynchronizedLyricsFrame(const ByteVector &data);`
- `~SynchronizedLyricsFrame() override;`
- `SynchronizedLyricsFrame(const SynchronizedLyricsFrame &) = delete;`
- `SynchronizedLyricsFrame &operator=(const SynchronizedLyricsFrame &) = delete;`
- `String toString() const override;`
- `String::Type textEncoding() const;`
- `ByteVector language() const;`
- `TimestampFormat timestampFormat() const;`
- `Type type() const;`
- `String description() const;`
- `SynchedTextList synchedText() const;`
- `void setTextEncoding(String::Type encoding);`
- `void setLanguage(const ByteVector &languageEncoding);`
- `void setTimestampFormat(TimestampFormat f);`
- `void setType(Type t);`
- `void setDescription(const String &s);`
- `void setSynchedText(const SynchedTextList &t);`

**`SynchedText` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `SynchedText(unsigned int ms, const String &str) : time(ms), text(str);`
- `unsigned int time;`
- `String text;`

**`enum TimestampFormat` — `EXPOSE`.** Values: `Unknown = 0x00`, `AbsoluteMpegFrames = 0x01`, `AbsoluteMilliseconds = 0x02`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

**`enum Type` — `EXPOSE`.** Values: `Other = 0x00`, `Lyrics = 0x01`, `TextTranscription = 0x02`, `Movement = 0x03`, `Events = 0x04`, `Chord = 0x05`, `Trivia = 0x06`, `WebpageUrls = 0x07`, `ImageUrls = 0x08`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mpeg/id3v2/frames/textidentificationframe.h`

**`TextIdentificationFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `TextIdentificationFrame(const ByteVector &type, String::Type encoding);`
- `explicit TextIdentificationFrame(const ByteVector &data);`
- `static TextIdentificationFrame *createTIPLFrame(const PropertyMap &properties);`
- `static TextIdentificationFrame *createTMCLFrame(const PropertyMap &properties);`
- `~TextIdentificationFrame() override;`
- `TextIdentificationFrame(const TextIdentificationFrame &) = delete;`
- `TextIdentificationFrame &operator=(const TextIdentificationFrame &) = delete;`
- `void setText(const StringList &l);`
- `void setText(const String &s) override;`
- `String toString() const override;`
- `StringList toStringList() const override;`
- `String::Type textEncoding() const;`
- `void setTextEncoding(String::Type encoding);`
- `StringList fieldList() const;`
- `static const KeyConversionMap &involvedPeopleMap();`
- `PropertyMap asProperties() const override;`

**`UserTextIdentificationFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `explicit UserTextIdentificationFrame(String::Type encoding = String::Latin1);`
- `explicit UserTextIdentificationFrame(const ByteVector &data);`
- `UserTextIdentificationFrame(const String &description, const StringList &values, String::Type encoding = String::UTF8);`
- `~UserTextIdentificationFrame() override;`
- `UserTextIdentificationFrame(const UserTextIdentificationFrame &) = delete;`
- `UserTextIdentificationFrame &operator=(const UserTextIdentificationFrame &) = delete;`
- `String toString() const override;`
- `String description() const;`
- `void setDescription(const String &s);`
- `void setText(const String &text) override;`
- `void setText(const StringList &fields);`
- `PropertyMap asProperties() const override;`
- `static UserTextIdentificationFrame *find(const Tag *tag, const String &description);`
- `static String keyToTXXX(const String &);`
- `static String txxxToKey(const String &);`

### `mpeg/id3v2/frames/uniquefileidentifierframe.h`

**`UniqueFileIdentifierFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `UniqueFileIdentifierFrame(const ByteVector &data);`
- `UniqueFileIdentifierFrame(const String &owner, const ByteVector &id);`
- `~UniqueFileIdentifierFrame() override;`
- `UniqueFileIdentifierFrame(const UniqueFileIdentifierFrame &) = delete;`
- `UniqueFileIdentifierFrame &operator=(const UniqueFileIdentifierFrame &) = delete;`
- `String owner() const;`
- `ByteVector identifier() const;`
- `void setOwner(const String &s);`
- `void setIdentifier(const ByteVector &v);`
- `String toString() const override;`
- `PropertyMap asProperties() const override;`
- `static UniqueFileIdentifierFrame *findByOwner(const Tag *tag, const String &o);`

### `mpeg/id3v2/frames/unknownframe.h`

**`UnknownFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `UnknownFrame(const ByteVector &data);`
- `~UnknownFrame() override;`
- `UnknownFrame(const UnknownFrame &) = delete;`
- `UnknownFrame &operator=(const UnknownFrame &) = delete;`
- `String toString() const override;`
- `ByteVector data() const;`

### `mpeg/id3v2/frames/unsynchronizedlyricsframe.h`

**`UnsynchronizedLyricsFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `explicit UnsynchronizedLyricsFrame(String::Type encoding = String::Latin1);`
- `explicit UnsynchronizedLyricsFrame(const ByteVector &data);`
- `~UnsynchronizedLyricsFrame() override;`
- `UnsynchronizedLyricsFrame(const UnsynchronizedLyricsFrame &) = delete;`
- `UnsynchronizedLyricsFrame &operator=(const UnsynchronizedLyricsFrame &) = delete;`
- `String toString() const override;`
- `ByteVector language() const;`
- `String description() const;`
- `String text() const;`
- `void setLanguage(const ByteVector &languageEncoding);`
- `void setDescription(const String &s);`
- `void setText(const String &s) override;`
- `String::Type textEncoding() const;`
- `void setTextEncoding(String::Type encoding);`
- `PropertyMap asProperties() const override;`
- `static UnsynchronizedLyricsFrame *findByDescription(const Tag *tag, const String &d);`

### `mpeg/id3v2/frames/urllinkframe.h`

**`UrlLinkFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `explicit UrlLinkFrame(const ByteVector &data);`
- `~UrlLinkFrame() override;`
- `UrlLinkFrame(const UrlLinkFrame &) = delete;`
- `UrlLinkFrame &operator=(const UrlLinkFrame &) = delete;`
- `virtual String url() const;`
- `virtual void setUrl(const String &s);`
- `void setText(const String &s) override;`
- `String toString() const override;`
- `PropertyMap asProperties() const override;`

**`UserUrlLinkFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `explicit UserUrlLinkFrame(String::Type encoding = String::Latin1);`
- `explicit UserUrlLinkFrame(const ByteVector &data);`
- `~UserUrlLinkFrame() override;`
- `UserUrlLinkFrame(const UserUrlLinkFrame &) = delete;`
- `UserUrlLinkFrame &operator=(const UserUrlLinkFrame &) = delete;`
- `String toString() const override;`
- `String::Type textEncoding() const;`
- `void setTextEncoding(String::Type encoding);`
- `String description() const;`
- `void setDescription(const String &s);`
- `PropertyMap asProperties() const override;`
- `static UserUrlLinkFrame *find(const Tag *tag, const String &description);`

### `mpeg/id3v2/frames/chapterframe.h`

**`ChapterFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `ChapterFrame(const ID3v2::Header *tagHeader, const ByteVector &data);`
- `ChapterFrame(const ByteVector &elementID, unsigned int startTime, unsigned int endTime, unsigned int startOffset, unsigned int endOffset, const FrameList &embeddedFrames = FrameList());`
- `~ChapterFrame() override;`
- `ChapterFrame(const ChapterFrame &) = delete;`
- `ChapterFrame &operator=(const ChapterFrame &) = delete;`
- `ByteVector elementID() const;`
- `unsigned int startTime() const;`
- `unsigned int endTime() const;`
- `unsigned int startOffset() const;`
- `unsigned int endOffset() const;`
- `void setElementID(const ByteVector &eID);`
- `void setStartTime(const unsigned int &sT);`
- `void setEndTime(const unsigned int &eT);`
- `void setStartOffset(const unsigned int &sO);`
- `void setEndOffset(const unsigned int &eO);`
- `const FrameListMap &embeddedFrameListMap() const;`
- `const FrameList &embeddedFrameList() const;`
- `const FrameList &embeddedFrameList(const ByteVector &frameID) const;`
- `void addEmbeddedFrame(Frame *frame);`
- `void removeEmbeddedFrame(Frame *frame, bool del = true);`
- `void removeEmbeddedFrames(const ByteVector &id);`
- `String toString() const override;`
- `PropertyMap asProperties() const override;`
- `static ChapterFrame *findByElementID(const Tag *tag, const ByteVector &eID);`

### `mpeg/id3v2/frames/tableofcontentsframe.h`

**`TableOfContentsFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `TableOfContentsFrame(const ID3v2::Header *tagHeader, const ByteVector &data);`
- `TableOfContentsFrame(const ByteVector &elementID, const ByteVectorList &children = ByteVectorList(), const FrameList &embeddedFrames = FrameList());`
- `~TableOfContentsFrame() override;`
- `TableOfContentsFrame(const TableOfContentsFrame &) = delete;`
- `TableOfContentsFrame &operator=(const TableOfContentsFrame &) = delete;`
- `ByteVector elementID() const;`
- `bool isTopLevel() const;`
- `bool isOrdered() const;`
- `unsigned int entryCount() const;`
- `ByteVectorList childElements() const;`
- `void setElementID(const ByteVector &eID);`
- `void setIsTopLevel(const bool &t);`
- `void setIsOrdered(const bool &o);`
- `void setChildElements(const ByteVectorList &l);`
- `void addChildElement(const ByteVector &cE);`
- `void removeChildElement(const ByteVector &cE);`
- `const FrameListMap &embeddedFrameListMap() const;`
- `const FrameList &embeddedFrameList() const;`
- `const FrameList &embeddedFrameList(const ByteVector &frameID) const;`
- `void addEmbeddedFrame(Frame *frame);`
- `void removeEmbeddedFrame(Frame *frame, bool del = true);`
- `void removeEmbeddedFrames(const ByteVector &id);`
- `String toString() const override;`
- `PropertyMap asProperties() const override;`
- `static TableOfContentsFrame *findByElementID(const Tag *tag, const ByteVector &eID);`
- `static TableOfContentsFrame *findTopLevel(const Tag *tag);`

### `mpeg/id3v2/frames/podcastframe.h`

**`PodcastFrame` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `PodcastFrame();`
- `~PodcastFrame() override;`
- `PodcastFrame(const PodcastFrame &) = delete;`
- `PodcastFrame &operator=(const PodcastFrame &) = delete;`
- `String toString() const override;`
- `PropertyMap asProperties() const override;`

### `ogg/oggfile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `ByteVector packet(unsigned int i);`
- `void setPacket(unsigned int i, const ByteVector &p);`
- `const PageHeader *firstPageHeader();`
- `const PageHeader *lastPageHeader();`
- `bool save() override;`

### `ogg/oggpage.h`

**`Page` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Page(File *file, offset_t pageOffset);`
- `~Page();`
- `Page(const Page &) = delete;`
- `Page &operator=(const Page &) = delete;`
- `offset_t fileOffset() const;`
- `const PageHeader *header() const;`
- `int pageSequenceNumber() const;`
- `void setPageSequenceNumber(int sequenceNumber);`
- `int firstPacketIndex() const;`
- `void setFirstPacketIndex(int index);`
- `ContainsPacketFlags containsPacket(int index) const;`
- `unsigned int packetCount() const;`
- `ByteVectorList packets() const;`
- `int size() const;`
- `ByteVector render() const;`
- `static List<Page *> paginate(const ByteVectorList &packets, PaginationStrategy strategy, unsigned int streamSerialNumber, int firstPage, bool firstPacketContinued = false, bool lastPacketCompleted = true, bool containsLastPacket = false);`

**`enum ContainsPacketFlags` — `EXPOSE`.** Values: `DoesNotContainPacket = 0x0000`, `CompletePacket = 0x0001`, `BeginsWithPacket = 0x0002`, `EndsWithPacket = 0x0004`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

**`enum PaginationStrategy` — `EXPOSE`.** Values: `SinglePagePerGroup`, `Repaginate`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `ogg/oggpageheader.h`

**`PageHeader` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `PageHeader(File *file = nullptr, offset_t pageOffset = -1);`
- `~PageHeader();`
- `PageHeader(const PageHeader &) = delete;`
- `PageHeader &operator=(const PageHeader &) = delete;`
- `bool isValid() const;`
- `List<int> packetSizes() const;`
- `void setPacketSizes(const List<int> &sizes);`
- `bool firstPacketContinued() const;`
- `void setFirstPacketContinued(bool continued);`
- `bool lastPacketCompleted() const;`
- `void setLastPacketCompleted(bool completed);`
- `bool firstPageOfStream() const;`
- `void setFirstPageOfStream(bool first);`
- `bool lastPageOfStream() const;`
- `void setLastPageOfStream(bool last);`
- `long long absoluteGranularPosition() const;`
- `void setAbsoluteGranularPosition(long long agp);`
- `unsigned int streamSerialNumber() const;`
- `void setStreamSerialNumber(unsigned int n);`
- `int pageSequenceNumber() const;`
- `void setPageSequenceNumber(int sequenceNumber);`
- `int size() const;`
- `int dataSize() const;`
- `ByteVector render() const;`

### `ogg/xiphcomment.h`

**`XiphComment` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `XiphComment();`
- `XiphComment(const ByteVector &data);`
- `~XiphComment() override;`
- `XiphComment(const XiphComment &) = delete;`
- `XiphComment &operator=(const XiphComment &) = delete;`
- `String title() const override;`
- `String artist() const override;`
- `String album() const override;`
- `String comment() const override;`
- `String genre() const override;`
- `unsigned int year() const override;`
- `unsigned int track() const override;`
- `void setTitle(const String &s) override;`
- `void setArtist(const String &s) override;`
- `void setAlbum(const String &s) override;`
- `void setComment(const String &s) override;`
- `void setGenre(const String &s) override;`
- `void setYear(unsigned int i) override;`
- `void setTrack(unsigned int i) override;`
- `bool isEmpty() const override;`
- `unsigned int fieldCount() const;`
- `const FieldListMap &fieldListMap() const;`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap&) override;`
- `StringList complexPropertyKeys() const override;`
- `List<VariantMap> complexProperties(const String &key) const override;`
- `bool setComplexProperties(const String &key, const List<VariantMap> &value) override;`
- `static bool checkKey(const String&);`
- `String vendorID() const;`
- `void addField(const String &key, const String &value, bool replace = true);`
- `void removeFields(const String &key);`
- `void removeFields(const String &key, const String &value);`
- `void removeAllFields();`
- `bool contains(const String &key) const;`
- `ByteVector render(bool addFramingBit = true) const;`
- `List<FLAC::Picture *> pictureList();`
- `void removePicture(FLAC::Picture *picture, bool del = true);`
- `void removeAllPictures();`
- `void addPicture(FLAC::Picture *picture);`

### `ogg/vorbis/vorbisfile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `Ogg::XiphComment *tag() const override;`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `static bool isSupported(IOStream *stream);`

### `ogg/vorbis/vorbisproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(File *file, ReadStyle style = Average);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int vorbisVersion() const;`
- `int bitrateMaximum() const;`
- `int bitrateNominal() const;`
- `int bitrateMinimum() const;`

### `ogg/flac/oggflacfile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `XiphComment *tag() const override;`
- `Properties *audioProperties() const override;`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `bool save() override;`
- `offset_t streamLength();`
- `bool hasXiphComment() const;`
- `static bool isSupported(IOStream *stream);`

### `ogg/speex/speexfile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `Ogg::XiphComment *tag() const override;`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `static bool isSupported(IOStream *stream);`

### `ogg/speex/speexproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(File *file, ReadStyle style = Average);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int bitrateNominal() const;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int speexVersion() const;`

### `ogg/opus/opusfile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `Ogg::XiphComment *tag() const override;`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `static bool isSupported(IOStream *stream);`

### `ogg/opus/opusproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(File *file, ReadStyle style = Average);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int inputSampleRate() const;`
- `int opusVersion() const;`
- `int outputGain() const;`

### `flac/flacfile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average, ID3v2::FrameFactory *frameFactory = nullptr);`
- `TAGLIB_DEPRECATED File(FileName file, ID3v2::FrameFactory *frameFactory, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average, ID3v2::FrameFactory *frameFactory = nullptr);`
- `TAGLIB_DEPRECATED File(IOStream *stream, ID3v2::FrameFactory *frameFactory, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `TagLib::Tag *tag() const override;`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &) override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `StringList complexPropertyKeys() const override;`
- `List<VariantMap> complexProperties(const String &key) const override;`
- `bool setComplexProperties(const String &key, const List<VariantMap> &value) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `ID3v2::Tag *ID3v2Tag(bool create = false);`
- `ID3v1::Tag *ID3v1Tag(bool create = false);`
- `Ogg::XiphComment *xiphComment(bool create = false);`
- `List<Picture *> pictureList();`
- `void removePicture(Picture *picture, bool del = true);`
- `void removePictures();`
- `void addPicture(Picture *picture);`
- `String iXMLData() const;`
- `void setiXMLData(const String &data);`
- `ByteVector BEXTData() const;`
- `void setBEXTData(const ByteVector &data);`
- `void strip(int tags = AllTags);`
- `bool hasXiphComment() const;`
- `bool hasID3v1Tag() const;`
- `bool hasID3v2Tag() const;`
- `bool hasiXMLData() const;`
- `bool hasBEXTData() const;`
- `static bool isSupported(IOStream *stream);`

**`enum TagTypes` — `EXPOSE`.** Values: `NoTags = 0x0000`, `XiphComment = 0x0001`, `ID3v1 = 0x0002`, `ID3v2 = 0x0004`, `AllTags = 0xffff`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `flac/flacpicture.h`

**`Picture` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `DECLARE_PICTURE_TYPE_ENUM(Type) Picture();`
- `Picture(const ByteVector &data);`
- `~Picture() override;`
- `Picture(const Picture &item) = delete;`
- `Picture &operator=(const Picture &item) = delete;`
- `Type type() const;`
- `void setType(Type type);`
- `String mimeType() const;`
- `void setMimeType(const String &mimeType);`
- `String description() const;`
- `void setDescription(const String &description);`
- `int width() const;`
- `void setWidth(int width);`
- `int height() const;`
- `void setHeight(int height);`
- `int colorDepth() const;`
- `void setColorDepth(int colorDepth);`
- `int numColors() const;`
- `void setNumColors(int numColors);`
- `ByteVector data() const;`
- `void setData(const ByteVector &data);`
- `int code() const override;`
- `ByteVector render() const override;`
- `bool parse(const ByteVector &data);`

**`enum Type` — `EXPOSE`.** Values: `Other=0x00`, `FileIcon=0x01`, `OtherFileIcon=0x02`, `FrontCover=0x03`, `BackCover=0x04`, `LeafletPage=0x05`, `Media=0x06`, `LeadArtist=0x07`, `Artist=0x08`, `Conductor=0x09`, `Band=0x0A`, `Composer=0x0B`, `Lyricist=0x0C`, `RecordingLocation=0x0D`, `DuringRecording=0x0E`, `DuringPerformance=0x0F`, `MovieScreenCapture=0x10`, `ColouredFish=0x11`, `Illustration=0x12`, `BandLogo=0x13`, `PublisherLogo=0x14`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `flac/flacproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(const ByteVector &data, offset_t streamLength, ReadStyle style = Average);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int bitsPerSample() const;`
- `unsigned long long sampleFrames() const;`
- `ByteVector signature() const;`

### `flac/flacmetadatablock.h`

**`MetadataBlock` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `MetadataBlock();`
- `virtual ~MetadataBlock();`
- `MetadataBlock(const MetadataBlock &item) = delete;`
- `MetadataBlock &operator=(const MetadataBlock &item) = delete;`
- `virtual int code() const = 0;`
- `virtual ByteVector render() const = 0;`

**`enum BlockType` — `EXPOSE`.** Values: `StreamInfo = 0`, `Padding`, `Application`, `SeekTable`, `VorbisComment`, `CueSheet`, `Picture`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `ape/apefile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `TagLib::Tag *tag() const override;`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &properties) override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `ID3v1::Tag *ID3v1Tag(bool create = false);`
- `APE::Tag *APETag(bool create = false);`
- `void strip(int tags = AllTags);`
- `bool hasAPETag() const;`
- `bool hasID3v1Tag() const;`
- `static bool isSupported(IOStream *stream);`

**`enum TagTypes` — `EXPOSE`.** Values: `NoTags = 0x0000`, `ID3v1 = 0x0001`, `APE = 0x0002`, `AllTags = 0xffff`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `ape/apeproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(File *file, offset_t streamLength, ReadStyle style = Average);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int bitsPerSample() const;`
- `unsigned int sampleFrames() const;`
- `int version() const;`

### `ape/apetag.h`

**`Tag` — `WRAPPER`.** Phase 4.12.1 uses `itemListMap()`, `setItem()`, `removeItem()`, `footer()`, and `checkKey()` for detached typed item snapshots, bounded item mutation, and footer inspection. The general common-tag and normalized `PICTURE` paths remain separate. Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Tag();`
- `Tag(TagLib::File *file, offset_t footerLocation);`
- `~Tag() override;`
- `Tag(const Tag &) = delete;`
- `Tag &operator=(const Tag &) = delete;`
- `ByteVector render() const;`
- `static ByteVector fileIdentifier();`
- `String title() const override;`
- `String artist() const override;`
- `String album() const override;`
- `String comment() const override;`
- `String genre() const override;`
- `unsigned int year() const override;`
- `unsigned int track() const override;`
- `void setTitle(const String &s) override;`
- `void setArtist(const String &s) override;`
- `void setAlbum(const String &s) override;`
- `void setComment(const String &s) override;`
- `void setGenre(const String &s) override;`
- `void setYear(unsigned int i) override;`
- `void setTrack(unsigned int i) override;`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &properties) override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `StringList complexPropertyKeys() const override;`
- `List<VariantMap> complexProperties(const String &key) const override;`
- `bool setComplexProperties(const String &key, const List<VariantMap> &value) override;`
- `static bool checkKey(const String&);`
- `Footer *footer() const;`
- `const ItemListMap &itemListMap() const;`
- `void removeItem(const String &key);`
- `void addValue(const String &key, const String &value, bool replace = true);`
- `void setData(const String &key, const ByteVector &value);`
- `void setItem(const String &key, const Item &item);`
- `bool isEmpty() const override;`

### `ape/apefooter.h`

**`Footer` — `WRAPPER`.** Phase 4.12.1 exposes the parsed version, header/footer flags, declared item count, tag size, and complete tag size through `ApeTagInfo`; footer mutation/render helpers remain internal. Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Footer();`
- `Footer(const ByteVector &data);`
- `~Footer();`
- `Footer(const Footer &) = delete;`
- `Footer &operator=(const Footer &) = delete;`
- `unsigned int version() const;`
- `bool headerPresent() const;`
- `bool footerPresent() const;`
- `bool isHeader() const;`
- `void setHeaderPresent(bool b) const;`
- `unsigned int itemCount() const;`
- `void setItemCount(unsigned int s);`
- `unsigned int tagSize() const;`
- `unsigned int completeTagSize() const;`
- `void setTagSize(unsigned int s);`
- `static unsigned int size();`
- `static ByteVector fileIdentifier();`
- `void setData(const ByteVector &data);`
- `ByteVector renderFooter() const;`
- `ByteVector renderHeader() const;`

### `ape/apeitem.h`

**`Item` — `WRAPPER`.** Phase 4.12.1 transports the key, text values or opaque non-text bytes, numeric type (including reserved value 3), and read-only flag into detached Kotlin models. Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Item();`
- `Item(const String &key, const StringList &values);`
- `Item(const String &key, const ByteVector &value, bool binary);`
- `Item(const Item &item);`
- `~Item();`
- `Item &operator=(const Item &item);`
- `void swap(Item &item) noexcept;`
- `String key() const;`
- `ByteVector binaryData() const;`
- `void setBinaryData(const ByteVector &value);`
- `void setKey(const String &key);`
- `void setValue(const String &value);`
- `void setValues(const StringList &values);`
- `void appendValue(const String &value);`
- `void appendValues(const StringList &values);`
- `int size() const;`
- `String toString() const;`
- `StringList values() const;`
- `ByteVector render() const;`
- `void parse(const ByteVector& data);`
- `void setReadOnly(bool readOnly);`
- `bool isReadOnly() const;`
- `void setType(ItemTypes val);`
- `ItemTypes type() const;`
- `bool isEmpty() const;`

**`enum ItemTypes` — `EXPOSE`.** Values: `Text = 0`, `Binary = 1`, `Locator = 2`; numeric value `3` is reserved and has no named enumerator. The binding transports value `3` as an opaque reserved item without assigning it additional semantics.

### `mpc/mpcfile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `TagLib::Tag *tag() const override;`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &properties) override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `ID3v1::Tag *ID3v1Tag(bool create = false);`
- `APE::Tag *APETag(bool create = false);`
- `void strip(int tags = AllTags);`
- `bool hasID3v1Tag() const;`
- `bool hasAPETag() const;`
- `static bool isSupported(IOStream *stream);`

**`enum TagTypes` — `EXPOSE`.** Values: `NoTags = 0x0000`, `ID3v1 = 0x0001`, `ID3v2 = 0x0002`, `APE = 0x0004`, `AllTags = 0xffff`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mpc/mpcproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(File *file, offset_t streamLength, ReadStyle style = Average);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int mpcVersion() const;`
- `unsigned int totalFrames() const;`
- `unsigned long sampleFrames() const;`
- `int trackGain() const;`
- `int trackPeak() const;`
- `int albumGain() const;`
- `int albumPeak() const;`

### `wavpack/wavpackfile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `TagLib::Tag *tag() const override;`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &unsupported) override;`
- `PropertyMap setProperties(const PropertyMap&) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `ID3v1::Tag *ID3v1Tag(bool create = false);`
- `APE::Tag *APETag(bool create = false);`
- `void strip(int tags = AllTags);`
- `bool hasID3v1Tag() const;`
- `bool hasAPETag() const;`
- `static bool isSupported(IOStream *stream);`

**`enum TagTypes` — `EXPOSE`.** Values: `NoTags = 0x0000`, `ID3v1 = 0x0001`, `APE = 0x0002`, `AllTags = 0xffff`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `wavpack/wavpackproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(File *file, offset_t streamLength, ReadStyle style = Average);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int bitsPerSample() const;`
- `bool isLossless() const;`
- `bool isDsd() const;`
- `unsigned int sampleFrames() const;`
- `int version() const;`

The Android binding exposes `version()`, `bitsPerSample()`, `isLossless()`, `isDsd()`, and `sampleFrames()` through a detached `WavPackAudioProperties` snapshot. A snapshot is omitted unless the raw version is within TagLib 2.3.2's accepted range (`0x402` through `0x410`) and the parsed channel count is positive; TagLib assigns the raw version before validating that range. The unsigned sample-frame count is widened to a non-null Kotlin `Long`; TagLib can return zero when its final-index fallback cannot recover a count. A false `isLossless()` result does not distinguish hybrid encoding from other lossy modes.

### `trueaudio/trueaudiofile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average, ID3v2::FrameFactory *frameFactory = nullptr);`
- `TAGLIB_DEPRECATED File(FileName file, ID3v2::FrameFactory *frameFactory, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average, ID3v2::FrameFactory *frameFactory = nullptr);`
- `TAGLIB_DEPRECATED File(IOStream *stream, ID3v2::FrameFactory *frameFactory, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `TagLib::Tag *tag() const override;`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `void removeUnsupportedProperties(const StringList &unsupported) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `ID3v1::Tag *ID3v1Tag(bool create = false);`
- `ID3v2::Tag *ID3v2Tag(bool create = false);`
- `void strip(int tags = AllTags);`
- `bool hasID3v1Tag() const;`
- `bool hasID3v2Tag() const;`
- `static bool isSupported(IOStream *stream);`

**`enum TagTypes` — `EXPOSE`.** Values: `NoTags = 0x0000`, `ID3v1 = 0x0001`, `ID3v2 = 0x0002`, `AllTags = 0xffff`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `trueaudio/trueaudioproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(const ByteVector &data, offset_t streamLength, ReadStyle style = Average);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInSeconds() const override;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int bitsPerSample() const;`
- `unsigned int sampleFrames() const;`
- `int ttaVersion() const;`

### `riff/rifffile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`

**`enum Endianness` — `EXPOSE`.** Values: `BigEndian`, `LittleEndian`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `riff/aiff/aifffile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average, ID3v2::FrameFactory *frameFactory = nullptr);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average, ID3v2::FrameFactory *frameFactory = nullptr);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `ID3v2::Tag *tag() const override;`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &unsupported) override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `bool save(ID3v2::Version version);`
- `bool hasID3v2Tag() const;`
- `static bool isSupported(IOStream *stream);`

### `riff/aiff/aiffproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(File *file, ReadStyle style);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int bitsPerSample() const;`
- `unsigned int sampleFrames() const;`
- `bool isAiffC() const;`
- `ByteVector compressionType() const;`
- `String compressionName() const;`

### `riff/wav/wavfile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average, ID3v2::FrameFactory *frameFactory = nullptr);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average, ID3v2::FrameFactory *frameFactory = nullptr);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `TagLib::Tag *tag() const override;`
- `ID3v2::Tag *ID3v2Tag() const;`
- `Info::Tag *InfoTag() const;`
- `String iXMLData() const;`
- `void setiXMLData(const String &data);`
- `ByteVector BEXTData() const;`
- `void setBEXTData(const ByteVector &data);`
- `void strip(TagTypes tags = AllTags);`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &unsupported) override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `bool save(TagTypes tags, StripTags strip = StripOthers, ID3v2::Version version = ID3v2::v4);`
- `bool hasID3v2Tag() const;`
- `bool hasInfoTag() const;`
- `bool hasiXMLData() const;`
- `bool hasBEXTData() const;`
- `static bool isSupported(IOStream *stream);`

**`enum TagTypes` — `EXPOSE`.** Values: `NoTags = 0x0000`, `ID3v2 = 0x0001`, `Info = 0x0002`, `AllTags = 0xffff`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `riff/wav/wavproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(File *file, ReadStyle style);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int bitsPerSample() const;`
- `unsigned int sampleFrames() const;`
- `int format() const;`

### `riff/wav/infotag.h`

**`StringHandler` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `StringHandler();`
- `virtual ~StringHandler();`
- `StringHandler(const StringHandler &) = delete;`
- `StringHandler &operator=(const StringHandler &) = delete;`
- `virtual String parse(const ByteVector &data) const;`
- `virtual ByteVector render(const String &s) const;`

**`Tag` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Tag();`
- `Tag(const ByteVector &data);`
- `~Tag() override;`
- `Tag(const Tag &) = delete;`
- `Tag &operator=(const Tag &) = delete;`
- `String title() const override;`
- `String artist() const override;`
- `String album() const override;`
- `String comment() const override;`
- `String genre() const override;`
- `unsigned int year() const override;`
- `unsigned int track() const override;`
- `void setTitle(const String &s) override;`
- `void setArtist(const String &s) override;`
- `void setAlbum(const String &s) override;`
- `void setComment(const String &s) override;`
- `void setGenre(const String &s) override;`
- `void setYear(unsigned int i) override;`
- `void setTrack(unsigned int i) override;`
- `bool isEmpty() const override;`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &props) override;`
- `PropertyMap setProperties(const PropertyMap &props) override;`
- `FieldListMap fieldListMap() const;`
- `String fieldText(const ByteVector &id) const;`
- `void setFieldText(const ByteVector &id, const String &s);`
- `void removeField(const ByteVector &id);`
- `ByteVector render() const;`
- `static void setStringHandler(const StringHandler *handler);`

### `asf/asffile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `Tag *tag() const override;`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &properties) override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `static bool isSupported(IOStream *stream);`

### `asf/asfproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties();`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int bitsPerSample() const;`
- `Codec codec() const;`
- `String codecName() const;`
- `String codecDescription() const;`
- `bool isEncrypted() const;`
- `void setLengthInMilliseconds(int value);`
- `void setBitrate(int value);`
- `void setSampleRate(int value);`
- `void setChannels(int value);`
- `void setBitsPerSample(int value);`
- `void setCodec(int value);`
- `void setCodecName(const String &value);`
- `void setCodecDescription(const String &value);`
- `void setEncrypted(bool value);`

**`enum Codec` — `EXPOSE`.** Values: `Unknown = 0`, `WMA1`, `WMA2`, `WMA9Pro`, `WMA9Lossless`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `asf/asftag.h`

**`Tag` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Tag();`
- `~Tag() override;`
- `Tag(const Tag &) = delete;`
- `Tag &operator=(const Tag &) = delete;`
- `String title() const override;`
- `String artist() const override;`
- `String album() const override;`
- `String comment() const override;`
- `String genre() const override;`
- `virtual String rating() const;`
- `virtual String copyright() const;`
- `unsigned int year() const override;`
- `unsigned int track() const override;`
- `void setTitle(const String &value) override;`
- `void setArtist(const String &value) override;`
- `void setAlbum(const String &value) override;`
- `void setComment(const String &value) override;`
- `virtual void setRating(const String &value);`
- `virtual void setCopyright(const String &value);`
- `void setGenre(const String &value) override;`
- `void setYear(unsigned int value) override;`
- `void setTrack(unsigned int value) override;`
- `bool isEmpty() const override;`
- `AttributeListMap &attributeListMap();`
- `const AttributeListMap &attributeListMap() const;`
- `bool contains(const String &key) const;`
- `void removeItem(const String &key);`
- `AttributeList attribute(const String &name) const;`
- `void setAttribute(const String &name, const Attribute &attribute);`
- `void setAttribute(const String &name, const AttributeList &values);`
- `void addAttribute(const String &name, const Attribute &attribute);`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &props) override;`
- `PropertyMap setProperties(const PropertyMap &props) override;`
- `StringList complexPropertyKeys() const override;`
- `List<VariantMap> complexProperties(const String &key) const override;`
- `bool setComplexProperties(const String &key, const List<VariantMap> &value) override;`

### `asf/asfattribute.h`

**`Attribute` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Attribute();`
- `Attribute(const String &value);`
- `Attribute(const ByteVector &value);`
- `Attribute(const Picture &value);`
- `Attribute(unsigned int value);`
- `Attribute(unsigned long long value);`
- `Attribute(unsigned short value);`
- `Attribute(bool value);`
- `Attribute(const Attribute &other);`
- `Attribute &operator=(const Attribute &other);`
- `void swap(Attribute &other) noexcept;`
- `~Attribute();`
- `AttributeTypes type() const;`
- `unsigned short toBool() const;`
- `unsigned short toUShort() const;`
- `unsigned int toUInt() const;`
- `unsigned long long toULongLong() const;`
- `String toString() const;`
- `ByteVector toByteVector() const;`
- `Picture toPicture() const;`
- `static Attribute fromGuid(const ByteVector &guid);`
- `int language() const;`
- `void setLanguage(int value);`
- `int stream() const;`
- `void setStream(int value);`
- `String parse(ASF::File &file, int kind = 0);`
- `int dataSize() const;`

**`enum AttributeTypes` — `EXPOSE`.** Values: `UnicodeType = 0`, `BytesType = 1`, `BoolType = 2`, `DWordType = 3`, `QWordType = 4`, `WordType = 5`, `GuidType = 6`. The wrapper maps these recognized values to sealed Kotlin value types. TagLib 2.3.2 discards an ASF attribute when its parsed type code is not one of these values; an unknown type code therefore cannot be retained by this wrapper.

### `asf/asfpicture.h`

**`Picture` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `DECLARE_PICTURE_TYPE_ENUM(Type) Picture();`
- `Picture(const Picture& other);`
- `~Picture();`
- `Picture& operator=(const Picture& other);`
- `void swap(Picture &other) noexcept;`
- `bool isValid() const;`
- `String mimeType() const;`
- `void setMimeType(const String &value);`
- `Type type() const;`
- `void setType(const ASF::Picture::Type& t);`
- `String description() const;`
- `void setDescription(const String &desc);`
- `ByteVector picture() const;`
- `void setPicture(const ByteVector &p);`
- `ByteVector render() const;`
- `int dataSize() const;`
- `void parse(const ByteVector& );`
- `static Picture fromInvalid();`

**`enum Type` — `EXPOSE`.** Values: `Other=0x00`, `FileIcon=0x01`, `OtherFileIcon=0x02`, `FrontCover=0x03`, `BackCover=0x04`, `LeafletPage=0x05`, `Media=0x06`, `LeadArtist=0x07`, `Artist=0x08`, `Conductor=0x09`, `Band=0x0A`, `Composer=0x0B`, `Lyricist=0x0C`, `RecordingLocation=0x0D`, `DuringRecording=0x0E`, `DuringPerformance=0x0F`, `MovieScreenCapture=0x10`, `ColouredFish=0x11`, `Illustration=0x12`, `BandLogo=0x13`, `PublisherLogo=0x14`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mp4/mp4file.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle audioPropertiesStyle = Properties::Average, ItemFactory *itemFactory = nullptr);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle audioPropertiesStyle = Properties::Average, ItemFactory *itemFactory = nullptr);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `Tag *tag() const override;`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &properties) override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `Properties *audioProperties() const override;`
- `ChapterList neroChapters();`
- `void setNeroChapters(const ChapterList &chapters);`
- `ChapterList qtChapters();`
- `void setQtChapters(const ChapterList &chapters);`
- `bool save() override;`
- `bool strip(int tags = AllTags);`
- `bool hasMP4Tag() const;`
- `static bool isSupported(IOStream *stream);`

**`enum TagTypes` — `EXPOSE`.** Values: `NoTags = 0x0000`, `MP4 = 0x0001`, `AllTags = 0xffff`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mp4/mp4atom.h`

**`AtomData` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `AtomData(AtomDataType ptype, const ByteVector &pdata) : type(ptype), data(pdata);`
- `AtomDataType type;`
- `ByteVector data;`

**`Atom` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Atom(File *file);`
- `~Atom();`
- `Atom(const Atom &) = delete;`
- `Atom &operator=(const Atom &) = delete;`
- `Atom *find(const char *name1, const char *name2 = nullptr, const char *name3 = nullptr, const char *name4 = nullptr);`
- `bool path(AtomList &path, const char *name1, const char *name2 = nullptr, const char *name3 = nullptr);`
- `AtomList findall(const char *name, bool recursive = false) const;`
- `void addToOffset(offset_t delta);`
- `void prependChild(Atom *atom);`
- `bool removeChild(Atom *meta);`
- `offset_t offset() const;`
- `offset_t length() const;`
- `const ByteVector &name() const;`
- `const AtomList &children() const;`

**`Atoms` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Atoms(File *file);`
- `~Atoms();`
- `Atoms(const Atoms &) = delete;`
- `Atoms &operator=(const Atoms &) = delete;`
- `Atom *find(const char *name1, const char *name2 = nullptr, const char *name3 = nullptr, const char *name4 = nullptr) const;`
- `AtomList path(const char *name1, const char *name2 = nullptr, const char *name3 = nullptr, const char *name4 = nullptr) const;`
- `bool checkRootLevelAtoms();`
- `const AtomList &atoms() const;`

**Binding decision:** `MP4::Atom` and `MP4::Atoms` remain classified as `INTERNAL` and are not exposed or retained by the Android binding. Phase 4.11.4 implements a separate bounded read-only box scanner over the session-owned `CheckedFdIOStream`, producing detached Kotlin snapshots. This avoids depending on TagLib internal atom object ownership and does not provide generic atom mutation.

**`enum AtomDataType` — `EXPOSE`.** Values: `TypeImplicit = 0`, `TypeUTF8 = 1`, `TypeUTF16 = 2`, `TypeSJIS = 3`, `TypeHTML = 6`, `TypeXML = 7`, `TypeUUID = 8`, `TypeISRC = 9`, `TypeMI3P = 10`, `TypeGIF = 12`, `TypeJPEG = 13`, `TypePNG = 14`, `TypeURL = 15`, `TypeDuration = 16`, `TypeDateTime = 17`, `TypeGenred = 18`, `TypeInteger = 21`, `TypeRIAAPA = 24`, `TypeUPC = 25`, `TypeBMP = 27`, `TypeUndefined = 255`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mp4/mp4tag.h`

**`Tag` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Tag();`
- `Tag(TagLib::File *file, Atoms *atoms, const ItemFactory *factory = nullptr);`
- `~Tag() override;`
- `Tag(const Tag &) = delete;`
- `Tag &operator=(const Tag &) = delete;`
- `bool save();`
- `String title() const override;`
- `String artist() const override;`
- `String album() const override;`
- `String comment() const override;`
- `String genre() const override;`
- `unsigned int year() const override;`
- `unsigned int track() const override;`
- `void setTitle(const String &value) override;`
- `void setArtist(const String &value) override;`
- `void setAlbum(const String &value) override;`
- `void setComment(const String &value) override;`
- `void setGenre(const String &value) override;`
- `void setYear(unsigned int value) override;`
- `void setTrack(unsigned int value) override;`
- `bool isEmpty() const override;`
- `const ItemMap &itemMap() const;`
- `Item item(const String &key) const;`
- `void setItem(const String &key, const Item &value);`
- `void removeItem(const String &key);`
- `bool contains(const String &key) const;`
- `bool strip();`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &props) override;`
- `PropertyMap setProperties(const PropertyMap &props) override;`
- `StringList complexPropertyKeys() const override;`
- `List<VariantMap> complexProperties(const String &key) const override;`
- `bool setComplexProperties(const String &key, const List<VariantMap> &value) override;`

### `mp4/mp4item.h`

**`Item` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Item();`
- `Item(const Item &item);`
- `Item &operator=(const Item &item);`
- `void swap(Item &item) noexcept;`
- `~Item();`
- `Item(int value);`
- `Item(unsigned char value);`
- `Item(unsigned int value);`
- `Item(long long value);`
- `Item(bool value);`
- `Item(int value1, int value2);`
- `Item(const StringList &value);`
- `Item(const ByteVectorList &value);`
- `Item(const CoverArtList &value);`
- `Item(const Stem &value);`
- `void setAtomDataType(AtomDataType type);`
- `AtomDataType atomDataType() const;`
- `int toInt() const;`
- `unsigned char toByte() const;`
- `unsigned int toUInt() const;`
- `long long toLongLong() const;`
- `bool toBool() const;`
- `IntPair toIntPair() const;`
- `StringList toStringList() const;`
- `ByteVectorList toByteVectorList() const;`
- `CoverArtList toCoverArtList() const;`
- `Stem toStem() const;`
- `bool isValid() const;`
- `Type type() const;`
- `bool operator==(const Item &other) const;`
- `bool operator!=(const Item &other) const;`

**`IntPair` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `int first, second;`

**`enum Type` — `EXPOSE`.** Values: `Void`, `Bool`, `Int`, `IntPair`, `Byte`, `UInt`, `LongLong`, `StringList`, `ByteVectorList`, `CoverArtList`, `Stem`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mp4/mp4properties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(File *file, const Atoms *atoms, ReadStyle style = Average);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `virtual int bitsPerSample() const;`
- `bool isEncrypted() const;`
- `Codec codec() const;`
- `String codecId() const;`

**`enum Codec` — `EXPOSE`.** Values: `Unknown = 0`, `AAC`, `ALAC`, `AC3`, `EAC3`, `FLAC`, `DTS`, `Opus`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mp4/mp4coverart.h`

**`CoverArt` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `CoverArt(Format format, const ByteVector &data);`
- `~CoverArt();`
- `CoverArt(const CoverArt &item);`
- `CoverArt &operator=(const CoverArt &item);`
- `void swap(CoverArt &item) noexcept;`
- `Format format() const;`
- `ByteVector data() const;`
- `bool operator==(const CoverArt &other) const;`
- `bool operator!=(const CoverArt &other) const;`

**`enum Format` — `EXPOSE`.** Values: `JPEG = TypeJPEG`, `PNG = TypePNG`, `BMP = TypeBMP`, `GIF = TypeGIF`, `Unknown = TypeImplicit`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `mp4/mp4stem.h`

**`Stem` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Stem();`
- `explicit Stem(const ByteVector &data);`
- `~Stem();`
- `Stem(const Stem &item);`
- `Stem &operator=(const Stem &item);`
- `void swap(Stem &item) noexcept;`
- `ByteVector data() const;`
- `bool operator==(const Stem &other) const;`
- `bool operator!=(const Stem &other) const;`

### `mp4/mp4itemfactory.h`

**`ItemFactory` — `WRAPPER`.** The factory remains an internal C++ mechanism; a derived adapter is installed in `MP4::File` and exposes detached handler identifiers through `TagSession.mp4ItemHandler()`. The Android wrapper does not expose the native factory instance or its protected enum ordinal.

- `ItemFactory(const ItemFactory &) = delete;`
- `ItemFactory &operator=(const ItemFactory &) = delete;`
- `static ItemFactory *instance();`
- `virtual std::pair<String, Item> parseItem( const Atom *atom, const ByteVector &data) const;`
- `virtual ByteVector renderItem( const String &itemName, const Item &item) const;`
- `virtual std::pair<ByteVector, Item> itemFromProperty( const String &key, const StringList &values) const;`
- `virtual std::pair<String, StringList> itemToProperty( const ByteVector &itemName, const Item &item) const;`
- `virtual String propertyKeyForName(const ByteVector &name) const;`
- `virtual ByteVector nameForPropertyKey(const String &key) const;`

**`enum ItemHandlerType` — `WRAPPER`.** Protected TagLib implementation detail; the derived adapter maps its values to stable Kotlin handler names and never exposes native enum ordinals. Values: `Unknown`, `FreeForm`, `IntPair`, `IntPairNoTrailing`, `Bool`, `Int`, `TextOrInt`, `UInt`, `LongLong`, `Byte`, `Gnre`, `Covr`, `Stem`, `TextImplicit`, `Text`.

### `mp4/mp4chapter.h`

**`Chapter` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Chapter(const String &title, long long startTime);`
- `Chapter(const Chapter &other);`
- `Chapter(Chapter &&other) noexcept;`
- `~Chapter();`
- `Chapter &operator=(const Chapter &other);`
- `Chapter &operator=(Chapter &&other) noexcept;`
- `bool operator==(const Chapter &other) const;`
- `bool operator!=(const Chapter &other) const;`
- `void swap(Chapter &other) noexcept;`
- `const String &title() const;`
- `long long startTime() const;`

### `mp4/mp4chapterholder.h`

**`ChapterHolder` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `ChapterList chapters() const;`
- `void setChapters(const ChapterList &chapters);`
- `bool isModified() const;`
- `void setModified(bool chaptersModified);`

### `mp4/mp4nerochapterlist.h`

**`NeroChapterList` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `bool read(TagLib::File *file);`
- `bool write(TagLib::File *file);`
- `bool remove(TagLib::File *file);`

### `mp4/mp4qtchapterlist.h`

**`QtChapterList` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `bool read(TagLib::File *file);`
- `bool write(TagLib::File *file);`
- `bool remove(TagLib::File *file);`


**Binding decision:** `MP4::File::neroChapters()`, `setNeroChapters()`, `qtChapters()`, and `setQtChapters()` are exposed through `TagSession.mp4Chapters()`, `setMp4Chapters()`, and `removeMp4Chapters()`. The Kotlin API selects Nero or QuickTime explicitly; it does not merge the two stores. Chapter duration is derived because `MP4::Chapter` stores only title and start time.


**`MP4::Properties` — `EXPOSE`.** The MP4 binding maps `bitsPerSample()`, `isEncrypted()`, `codec()`, and `codecId()` together with inherited duration, bitrate, sample rate, and channels into the detached `Mp4AudioProperties` snapshot. Non-positive measurements become null in Kotlin. The codec enum maps the pinned TagLib values in declaration order; `codecId` is retained independently so an unknown classification does not discard the sample-description FourCC.

**`MP4::File::hasMP4Tag()` — `EXPOSE`.** `TagSession.hasMp4Tag()` reports whether the current TagLib atom tree contains the exact `moov/udta/meta/ilst` path. It is a live structural check, not the source-time `hasTag(AudioTagType.MP4_ITEM_LIST)` snapshot and not a test for arbitrary STEM/chapter atoms.

**`MP4::File::strip(MP4)` — `WRAPPER`.** `TagSession.stripTag(AudioTagType.MP4_ITEM_LIST)` uses TagLib's selective MP4 strip implementation. In TagLib 2.3.2 this clears the `ilst` item map and also removes the standalone `stem` atom. Before mutation the binding scans the target `moov/udta/meta` structure and rejects ambiguous paths or unrecognized direct `meta` children, because upstream removes the complete `meta` atom rather than only `ilst`. The pending strip is repeated and verified after `MP4::File::save()`, which otherwise recreates an empty `ilst`. Nero and QuickTime chapter structures are separate from this strip target.

**`MP4::Stem` — `WRAPPER`.** `StemValue` transports the exact `Stem::data()` byte vector as an opaque value with metadata-byte and field-count limits. TagLib 2.3.2 provides no structured parser for its contents, so no channel/stem schema is inferred. A strip operation removes this standalone `stem` atom as part of TagLib's documented implementation behavior.

### `mod/modfilebase.h`

**`FileBase` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `~FileBase() override;`
- `FileBase(const FileBase &) = delete;`
- `FileBase& operator=(const FileBase &) = delete;`

### `mod/modfile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, AudioProperties::ReadStyle propertiesStyle = AudioProperties::Average);`
- `File(IOStream *stream, bool readProperties = true, AudioProperties::ReadStyle propertiesStyle = AudioProperties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `Mod::Tag *tag() const override;`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `Mod::Properties *audioProperties() const override;`
- `bool save() override;`

### `mod/modtag.h`

**`Tag` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Tag();`
- `~Tag() override;`
- `Tag(const Tag &) = delete;`
- `Tag &operator=(const Tag &) = delete;`
- `String title() const override;`
- `String artist() const override;`
- `String album() const override;`
- `String comment() const override;`
- `String genre() const override;`
- `unsigned int year() const override;`
- `unsigned int track() const override;`
- `String trackerName() const;`
- `void setTitle(const String &title) override;`
- `void setArtist(const String &artist) override;`
- `void setAlbum(const String &album) override;`
- `void setComment(const String &comment) override;`
- `void setGenre(const String &genre) override;`
- `void setYear(unsigned int year) override;`
- `void setTrack(unsigned int track) override;`
- `void setTrackerName(const String &trackerName);`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap &) override;`

### `mod/modproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(AudioProperties::ReadStyle propertiesStyle);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `unsigned int instrumentCount() const;`
- `unsigned char lengthInPatterns() const;`
- `void setChannels(int channels);`
- `void setInstrumentCount(unsigned int instrumentCount);`
- `void setLengthInPatterns(unsigned char lengthInPatterns);`

**Binding decision:** `TagSession.modAudioProperties` exposes detached snapshots of `instrumentCount()` and `lengthInPatterns()`. The latter preserves TagLib's unsigned-byte value. `channels()` remains in the common `TagSession.audioProperties` snapshot. The setters are not exposed: `Mod::File::save()` writes tag title and instrument-name fields, not modified `Mod::Properties` values.

### `it/itfile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, AudioProperties::ReadStyle propertiesStyle = AudioProperties::Average);`
- `File(IOStream *stream, bool readProperties = true, AudioProperties::ReadStyle propertiesStyle = AudioProperties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `Mod::Tag *tag() const override;`
- `IT::Properties *audioProperties() const override;`
- `bool save() override;`

### `it/itproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(AudioProperties::ReadStyle propertiesStyle);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int channels() const override;`
- `unsigned short lengthInPatterns() const;`
- `bool stereo() const;`
- `unsigned short instrumentCount() const;`
- `unsigned short sampleCount() const;`
- `unsigned short patternCount() const;`
- `unsigned short version() const;`
- `unsigned short compatibleVersion() const;`
- `unsigned short flags() const;`
- `unsigned short special() const;`
- `unsigned char globalVolume() const;`
- `unsigned char mixVolume() const;`
- `unsigned char tempo() const;`
- `unsigned char bpmSpeed() const;`
- `unsigned char panningSeparation() const;`
- `unsigned char pitchWheelDepth() const;`
- `void setChannels(int channels);`
- `void setLengthInPatterns(unsigned short lengthInPatterns);`
- `void setInstrumentCount(unsigned short instrumentCount);`
- `void setSampleCount(unsigned short sampleCount);`
- `void setPatternCount(unsigned short patternCount);`
- `void setVersion(unsigned short version);`
- `void setCompatibleVersion(unsigned short compatibleVersion);`
- `void setFlags(unsigned short flags);`
- `void setSpecial(unsigned short special);`
- `void setGlobalVolume(unsigned char globalVolume);`
- `void setMixVolume(unsigned char mixVolume);`
- `void setTempo(unsigned char tempo);`
- `void setBpmSpeed(unsigned char bpmSpeed);`
- `void setPanningSeparation(unsigned char panningSeparation);`
- `void setPitchWheelDepth(unsigned char pitchWheelDepth);`

**Binding decision:** `TagSession.itAudioProperties` exposes every format-specific getter, including the decoded `stereo()` value, raw flag/special masks, unsigned header counters/versions, and byte-sized volume/tempo/panning fields. `channels()` remains in the common audio-properties snapshot. The setters are not exposed because `IT::File::save()` does not serialize technical-property changes.

### `s3m/s3mfile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, AudioProperties::ReadStyle propertiesStyle = AudioProperties::Average);`
- `File(IOStream *stream, bool readProperties = true, AudioProperties::ReadStyle propertiesStyle = AudioProperties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `Mod::Tag *tag() const override;`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `S3M::Properties *audioProperties() const override;`
- `bool save() override;`

### `s3m/s3mproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(AudioProperties::ReadStyle propertiesStyle);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int channels() const override;`
- `unsigned short lengthInPatterns() const;`
- `bool stereo() const;`
- `unsigned short sampleCount() const;`
- `unsigned short patternCount() const;`
- `unsigned short flags() const;`
- `unsigned short trackerVersion() const;`
- `unsigned short fileFormatVersion() const;`
- `unsigned char globalVolume() const;`
- `unsigned char masterVolume() const;`
- `unsigned char tempo() const;`
- `unsigned char bpmSpeed() const;`
- `void setChannels(int channels);`
- `void setLengthInPatterns(unsigned short lengthInPatterns);`
- `void setStereo(bool stereo);`
- `void setSampleCount(unsigned short sampleCount);`
- `void setPatternCount(unsigned short patternCount);`
- `void setFlags(unsigned short flags);`
- `void setTrackerVersion(unsigned short trackerVersion);`
- `void setFileFormatVersion(unsigned short fileFormatVersion);`
- `void setGlobalVolume(unsigned char globalVolume);`
- `void setMasterVolume(unsigned char masterVolume);`
- `void setTempo(unsigned char tempo);`
- `void setBpmSpeed(unsigned char bpmSpeed);`

**Binding decision:** `TagSession.s3mAudioProperties` exposes every format-specific getter, including `stereo()`, raw flags/versions, counters, and byte-sized volume/tempo/speed values. `channels()` remains in the common audio-properties snapshot. The setters are not exposed because `S3M::File::save()` does not serialize technical-property changes.

### `xm/xmfile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, AudioProperties::ReadStyle propertiesStyle = AudioProperties::Average);`
- `File(IOStream *stream, bool readProperties = true, AudioProperties::ReadStyle propertiesStyle = AudioProperties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `Mod::Tag *tag() const override;`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `XM::Properties *audioProperties() const override;`
- `bool save() override;`

### `xm/xmproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(AudioProperties::ReadStyle propertiesStyle);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int channels() const override;`
- `unsigned short lengthInPatterns() const;`
- `unsigned short version() const;`
- `unsigned short restartPosition() const;`
- `unsigned short patternCount() const;`
- `unsigned short instrumentCount() const;`
- `unsigned int sampleCount() const;`
- `unsigned short flags() const;`
- `unsigned short tempo() const;`
- `unsigned short bpmSpeed() const;`
- `void setChannels(int channels);`
- `void setLengthInPatterns(unsigned short lengthInPatterns);`
- `void setVersion(unsigned short version);`
- `void setRestartPosition(unsigned short restartPosition);`
- `void setPatternCount(unsigned short patternCount);`
- `void setInstrumentCount(unsigned short instrumentCount);`
- `void setSampleCount(unsigned int sampleCount);`
- `void setFlags(unsigned short flags);`
- `void setTempo(unsigned short tempo);`
- `void setBpmSpeed(unsigned short bpmSpeed);`

**Binding decision:** `TagSession.xmAudioProperties` exposes every format-specific getter. The unsigned 32-bit aggregate `sampleCount()` is widened to Kotlin `Long`; all unsigned 16-bit values remain non-negative `Int` values. `channels()` remains in the common audio-properties snapshot. The setters are not exposed because `XM::File::save()` does not serialize technical-property changes.

### `dsf/dsffile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, AudioProperties::ReadStyle propertiesStyle = AudioProperties::Average, ID3v2::FrameFactory *frameFactory = nullptr);`
- `File(IOStream *stream, bool readProperties = true, AudioProperties::ReadStyle propertiesStyle = AudioProperties::Average, ID3v2::FrameFactory *frameFactory = nullptr);`
- `~File() override;`
- `ID3v2::Tag *tag() const override;`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `bool save(ID3v2::Version version);`
- `static bool isSupported(IOStream *stream);`

### `dsf/dsfproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(const ByteVector &data, ReadStyle style);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int formatVersion() const;`
- `int formatID() const;`
- `int channelType() const;`
- `int bitsPerSample() const;`
- `long long sampleCount() const;`
- `int blockSizePerChannel() const;`

### `dsdiff/dsdifffile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average, ID3v2::FrameFactory *frameFactory = nullptr);`
- `File(IOStream *stream, bool readProperties = true, Properties::ReadStyle propertiesStyle = Properties::Average, ID3v2::FrameFactory *frameFactory = nullptr);`
- `~File() override;`
- `Tag *tag() const override;`
- `ID3v2::Tag *ID3v2Tag(bool create = false) const;`
- `DSDIFF::DIIN::Tag *DIINTag(bool create = false) const;`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &properties) override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `bool save(int tags, StripTags strip = StripOthers, ID3v2::Version version = ID3v2::v4);`
- `void strip(int tags = AllTags);`
- `bool hasID3v2Tag() const;`
- `bool hasDIINTag() const;`
- `static bool isSupported(IOStream *stream);`

**`enum TagTypes` — `WRAPPER`.** Values: `NoTags = 0x0000`, `DIIN = 0x0001`, `ID3v2 = 0x0002`, `AllTags = 0xffff`. Map the two supported concrete families to `AudioTagType.DIIN` and `AudioTagType.ID3V2`; retain the native bit flags internally for TagLib save/strip calls rather than exposing raw masks.

**`enum Endianness` — `EXCLUDE`.** Values: `BigEndian`, `LittleEndian`. Endianness is parsed and maintained internally by `DSDIFF::File`; no public Kotlin API needs to expose this file-serialization detail.

### `dsdiff/dsdiffproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(unsigned int sampleRate, unsigned short channels, unsigned long long samplesCount, int bitrate, ReadStyle style);`
- `~Properties() override;`
- `int lengthInSeconds() const override;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int bitsPerSample() const;`
- `long long sampleCount() const;`

### `dsdiff/dsdiffdiintag.h`

**`Tag` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Tag();`
- `~Tag() override;`
- `String title() const override;`
- `String artist() const override;`
- `String album() const override;`
- `String comment() const override;`
- `String genre() const override;`
- `unsigned int year() const override;`
- `unsigned int track() const override;`
- `void setTitle(const String &title) override;`
- `void setArtist(const String &artist) override;`
- `void setAlbum(const String &album) override;`
- `void setComment(const String &comment) override;`
- `void setGenre(const String &genre) override;`
- `void setYear(unsigned int year) override;`
- `void setTrack(unsigned int track) override;`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap &) override;`

### `shorten/shortenfile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `File(FileName file, bool readProperties = true, AudioProperties::ReadStyle propertiesStyle = AudioProperties::Average);`
- `File(IOStream *stream, bool readProperties = true, AudioProperties::ReadStyle propertiesStyle = AudioProperties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `Tag *tag() const override;`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `static bool isSupported(IOStream *stream);`

### `shorten/shortenproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Properties(const PropertyValues *values, ReadStyle style = Average);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int shortenVersion() const;`
- `int fileType() const;`
- `int bitsPerSample() const;`
- `unsigned long sampleFrames() const;`

### `shorten/shortentag.h`

**`Tag` — `WRAPPER` (read-only stub snapshot only).** The binding exposes the non-null object through `SHORTEN_TAG` snapshots to make the upstream empty representation explicit. Its values are always empty/zero, its setters are no-ops, and no mutation API is exposed for Shorten. Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Tag();`
- `~Tag() override;`
- `Tag(const Tag &) = delete;`
- `Tag &operator=(const Tag &) = delete;`
- `String title() const override;`
- `String artist() const override;`
- `String album() const override;`
- `String comment() const override;`
- `String genre() const override;`
- `unsigned int year() const override;`
- `unsigned int track() const override;`
- `void setTitle(const String &title) override;`
- `void setArtist(const String &artist) override;`
- `void setAlbum(const String &album) override;`
- `void setComment(const String &comment) override;`
- `void setGenre(const String &genre) override;`
- `void setYear(unsigned int year) override;`
- `void setTrack(unsigned int track) override;`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap &) override;`

### `matroska/matroskaattachedfile.h`

**`AttachedFile` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `using UID = unsigned long long;`
- `AttachedFile(const ByteVector &data, const String &fileName, const String &mediaType, UID uid = 0, const String &description = String());`
- `AttachedFile(const AttachedFile &other);`
- `AttachedFile(AttachedFile &&other) noexcept;`
- `~AttachedFile();`
- `AttachedFile &operator=(const AttachedFile &other);`
- `AttachedFile &operator=(AttachedFile &&other) noexcept;`
- `void swap(AttachedFile &other) noexcept;`
- `const String &fileName() const;`
- `const String &description() const;`
- `const String &mediaType() const;`
- `const ByteVector &data() const;`
- `UID uid() const;`

### `matroska/matroskaattachments.h`

**`Attachments` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `using AttachedFileList = List<AttachedFile>;`
- `Attachments();`
- `virtual ~Attachments();`
- `void addAttachedFile(const AttachedFile &file);`
- `void removeAttachedFile(unsigned long long uid);`
- `void clear();`
- `const AttachedFileList &attachedFileList() const;`

### `matroska/matroskachapter.h`

**`Chapter` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `using UID = unsigned long long;`
- `using Time = unsigned long long;`
- `Chapter(Time timeStart, Time timeEnd, const List<Display> &displayList, UID uid, bool hidden = false);`
- `Chapter(const Chapter &other);`
- `Chapter(Chapter &&other) noexcept;`
- `~Chapter();`
- `Chapter &operator=(const Chapter &other);`
- `Chapter &operator=(Chapter &&other) noexcept;`
- `void swap(Chapter &other) noexcept;`
- `UID uid() const;`
- `Time timeStart() const;`
- `Time timeEnd() const;`
- `bool isHidden() const;`
- `const List<Display> &displayList() const;`

**`Display` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Display(const String &string, const String &language);`
- `Display(const Display &other);`
- `Display(Display &&other) noexcept;`
- `~Display();`
- `Display &operator=(const Display &other);`
- `Display &operator=(Display &&other) noexcept;`
- `void swap(Display &other) noexcept;`
- `const String &string() const;`
- `const String &language() const;`

### `matroska/matroskachapteredition.h`

**`ChapterEdition` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `using UID = unsigned long long;`
- `ChapterEdition(const List<Chapter> &chapterList, bool isDefault, bool isOrdered = false, UID uid = 0);`
- `ChapterEdition(const ChapterEdition &other);`
- `ChapterEdition(ChapterEdition &&other) noexcept;`
- `~ChapterEdition();`
- `ChapterEdition &operator=(const ChapterEdition &other);`
- `ChapterEdition &operator=(ChapterEdition &&other) noexcept;`
- `void swap(ChapterEdition &other) noexcept;`
- `UID uid() const;`
- `bool isDefault() const;`
- `bool isOrdered() const;`
- `const List<Chapter> &chapterList() const;`

### `matroska/matroskachapters.h`

**`Chapters` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `using ChapterEditionList = List<ChapterEdition>;`
- `Chapters();`
- `virtual ~Chapters();`
- `void addChapterEdition(const ChapterEdition &edition);`
- `void removeChapterEdition(unsigned long long uid);`
- `void clear();`
- `const ChapterEditionList &chapterEditionList() const;`

### `matroska/matroskaelement.h`

**`Element` — `INTERNAL`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `using ID = unsigned int;`
- `explicit Element(ID id);`
- `virtual ~Element();`
- `offset_t size() const;`
- `offset_t offset() const;`
- `ID id() const;`
- `void setOffset(offset_t offset);`
- `void adjustOffset(offset_t delta);`
- `void setSize(offset_t size);`
- `void setID(ID id);`
- `virtual bool render();`
- `void setNeedsRender(bool needsRender);`
- `bool needsRender() const;`
- `void setData(const ByteVector &data);`
- `const ByteVector &data() const;`
- `virtual void write(TagLib::File &file);`
- `void clearSizeListeners();`
- `void addSizeListener(Element *element);`
- `void addSizeListeners(const List<Element *> &elements);`
- `bool emitSizeChanged(offset_t delta);`
- `virtual bool sizeChanged(Element &caller, offset_t delta);`
- `void setWriteStyle(WriteStyle style);`
- `WriteStyle writeStyle() const;`
- `void setIsLastElement(bool isLast);`
- `void setAppendOffset(offset_t appendOffset);`
- `bool wasMoved() const;`
- `void setIsTrailingInSegment(bool isTrailing);`
- `bool isTrailingInSegment() const;`

### `matroska/matroskafile.h`

**`File` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `explicit File(FileName file, bool readProperties = true, Properties::ReadStyle readStyle = Properties::Average);`
- `explicit File(IOStream *stream, bool readProperties = true, Properties::ReadStyle readStyle = Properties::Average);`
- `~File() override;`
- `File(const File &) = delete;`
- `File &operator=(const File &) = delete;`
- `TagLib::Tag *tag() const override;`
- `Tag *tag(bool create) const;`
- `PropertyMap properties() const override;`
- `void removeUnsupportedProperties(const StringList &properties) override;`
- `PropertyMap setProperties(const PropertyMap &) override;`
- `StringList complexPropertyKeys() const override;`
- `List<VariantMap> complexProperties(const String &key) const override;`
- `bool setComplexProperties(const String &key, const List<VariantMap> &value) override;`
- `Properties *audioProperties() const override;`
- `bool save() override;`
- `bool save(WriteStyle style);`
- `Attachments *attachments(bool create = false) const;`
- `Chapters *chapters(bool create = false) const;`
- `static bool isSupported(IOStream *stream);`

### `matroska/matroskaproperties.h`

**`Properties` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `explicit Properties(File *file, ReadStyle style = Average);`
- `~Properties() override;`
- `Properties(const Properties &) = delete;`
- `Properties &operator=(const Properties &) = delete;`
- `int lengthInMilliseconds() const override;`
- `int bitrate() const override;`
- `int sampleRate() const override;`
- `int channels() const override;`
- `int bitsPerSample() const;`
- `String docType() const;`
- `int docTypeVersion() const;`
- `String codecName() const;`
- `String title() const;`

### `matroska/matroskasimpletag.h`

**`SimpleTag` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `SimpleTag(const String &name, const String &value, TargetTypeValue targetTypeValue = None, const String &language = String(), bool defaultLanguage = true, unsigned long long trackUid = 0);`
- `SimpleTag(const String& name, const String& value, TargetTypeValue targetTypeValue, const String& language, bool defaultLanguage, unsigned long long trackUid, unsigned long long editionUid, unsigned long long chapterUid = 0, unsigned long long attachmentUid = 0);`
- `SimpleTag(const String &name, const ByteVector &value, TargetTypeValue targetTypeValue = None, const String &language = String(), bool defaultLanguage = true, unsigned long long trackUid = 0);`
- `SimpleTag(const String& name, const ByteVector& value, TargetTypeValue targetTypeValue, const String& language, bool defaultLanguage, unsigned long long trackUid, unsigned long long editionUid, unsigned long long chapterUid = 0, unsigned long long attachmentUid = 0);`
- `SimpleTag(const SimpleTag &other);`
- `SimpleTag(SimpleTag &&other) noexcept;`
- `~SimpleTag();`
- `SimpleTag &operator=(const SimpleTag &other);`
- `SimpleTag &operator=(SimpleTag &&other) noexcept;`
- `void swap(SimpleTag &other) noexcept;`
- `const String &name() const;`
- `TargetTypeValue targetTypeValue() const;`
- `const String &language() const;`
- `bool defaultLanguageFlag() const;`
- `unsigned long long trackUid() const;`
- `unsigned long long editionUid() const;`
- `unsigned long long chapterUid() const;`
- `unsigned long long attachmentUid() const;`
- `ValueType type() const;`
- `String toString() const;`
- `ByteVector toByteVector() const;`

**`enum TargetTypeValue` — `EXPOSE`.** Values: `None = 0`, `Shot = 10`, `Subtrack = 20`, `Track = 30`, `Part = 40`, `Album = 50`, `Edition = 60`, `Collection = 70`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

**`enum ValueType` — `EXPOSE`.** Values: `StringType = 0`, `BinaryType = 1`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.

### `matroska/matroskatag.h`

**`Tag` — `WRAPPER`.** Class-level decision applies to the public members listed below; overloads are retained as separate declarations.

- `Tag();`
- `~Tag() override;`
- `String title() const override;`
- `String artist() const override;`
- `String album() const override;`
- `String comment() const override;`
- `String genre() const override;`
- `unsigned int year() const override;`
- `unsigned int track() const override;`
- `void setTitle(const String &s) override;`
- `void setArtist(const String &s) override;`
- `void setAlbum(const String &s) override;`
- `void setComment(const String &s) override;`
- `void setGenre(const String &s) override;`
- `void setYear(unsigned int i) override;`
- `void setTrack(unsigned int i) override;`
- `bool isEmpty() const override;`
- `PropertyMap properties() const override;`
- `PropertyMap setProperties(const PropertyMap &propertyMap) override;`
- `void removeUnsupportedProperties(const StringList &properties) override;`
- `StringList complexPropertyKeys() const override;`
- `List<VariantMap> complexProperties(const String &key) const override;`
- `bool setComplexProperties(const String &key, const List<VariantMap> &value) override;`
- `void addSimpleTag(const SimpleTag &tag);`
- `void addSimpleTags(const SimpleTagsList &simpleTags);`
- `void insertSimpleTag(unsigned int index, const SimpleTag &tag);`
- `void removeSimpleTag(unsigned int index);`
- `void removeSimpleTag(const String &name, SimpleTag::TargetTypeValue targetTypeValue, unsigned long long trackUid = 0);`
- `void removeSimpleTag(const String &name, SimpleTag::TargetTypeValue targetTypeValue, unsigned long long trackUid, unsigned long long editionUid, unsigned long long chapterUid = 0, unsigned long long attachmentUid = 0);`
- `void clearSimpleTags();`
- `const SimpleTagsList &simpleTagsList() const;`

### `matroska/matroskawritestyle.h`

**`enum WriteStyle` — `EXPOSE`.** Values: `Compact`, `DoNotShrink`, `AvoidInsert`. Map through Kotlin enums/value models; preserve unknown numeric/string values where forward compatibility requires it.


### 4.3 Namespace-level exported functions and operators

Public non-member functions/operators declared by installed headers are listed separately because they are not members of a class. Exported template instantiations in `tvariant.h` are implementation/linkage declarations for `Variant::value<T>()`, not independent application operations.

| Header | Public symbol | Decision |
|---|---|---|
| `taglib_export.h` | `TAGLIB_EXPORT`, `TAGLIB_MSVC_SUPPRESS_WARNING_NEEDS_TO_HAVE_DLL_INTERFACE` | `INTERNAL` (compile/link visibility macros) |
| `toolkit/taglib.h` | `TAGLIB_MAJOR_VERSION`, `TAGLIB_MINOR_VERSION`, `TAGLIB_PATCH_VERSION`, `TAGLIB_CONSTRUCT_BITSET`, `TAGLIB_DEPRECATED`, `TagLib::offset_t` | Version constants may map to a safe version value; remaining macros/type alias stay `INTERNAL` |
| `toolkit/tbytevectorlist.h` | `operator<<(std::ostream &, const TagLib::ByteVectorList &)` | `INTERNAL` (stream formatting) |
| `toolkit/tpicturetype.h` | `DECLARE_PICTURE_TYPE_ENUM(name)` macro; `Utils::pictureTypeToString(int)`, `pictureTypeFromString(const String &)`, `pictureTypeFromUInt(unsigned int)` | `WRAPPER` (typed picture-category conversion) |
| `toolkit/tdebuglistener.h` | `setDebugListener(DebugListener *)` | `INTERNAL` (global callback/lifetime API) |
| `toolkit/tstring.h` | `operator+` overloads for `String`/`const char *`; `operator<<(std::ostream &, const String &)` | `WRAPPER` for concatenation; `INTERNAL` for stream formatting |
| `toolkit/tstringlist.h` | `operator<<(std::ostream &, const StringList &)` | `INTERNAL` (stream formatting) |
| `toolkit/tbytevector.h` | `operator<<(std::ostream &, const ByteVector &)` | `INTERNAL` (stream formatting) |
| `toolkit/tvariant.h` | `operator<<(std::ostream &, const Variant &)` | `INTERNAL` (stream formatting) |
| `toolkit/tversionnumber.h` | `VersionNumber`, `runtimeVersion()` | `WRAPPER` as immutable Kotlin `VersionNumber`; `TagLib.version()` exposes the runtime value without exposing native objects |
| `mpeg/id3v2/id3v2synchdata.h` | `ID3v2::SynchData::toUInt`, `fromUInt`, `decode` | `INTERNAL` (ID3v2 binary encoding primitive) |
| `mpeg/id3v1/id3v1genres.h` | `ID3v1::genreList`, `genreMap`, `genre`, `genreIndex` | `EXPOSE` as a safe genre lookup utility |

## 5. Upstream implementation and limitations

### 5.1 Build inclusion is not parser admission

The Android CMake configuration enables all ten format-family gates listed in Section 2. TagLib therefore compiles the corresponding source groups, including Matroska, DSDIFF and tracker modules. The native `createParser()` dispatch admits all 22 roadmap format families. DSDIFF and tracker module parsers are constructed only after bounded signature/structure probes. Phase 4.15.2 connects DSDIFF metadata, ID3v2-backed artwork, specific properties and read-only chunk traversal; phase 4.15.3 connects the shared tracker `Mod::Tag` metadata surface.

| TagLib format enum | Native parser class |
|---|---|
| `DSDIFF` | `DSDIFF::File` (validated FRM8/DSD form header and declared root size) |
| `DSF` | `DSF::File` |
| `MPC` | `MPC::File` |
| `TRUEAUDIO` | `TrueAudio::File` |
| `OGG_SPEEX` | `Ogg::Speex::File` |
| `OGG_OPUS` | `Ogg::Opus::File` |
| `OGG_VORBIS` | `Ogg::Vorbis::File` |
| `OGG_FLAC` | `Ogg::FLAC::File` |
| `SHORTEN` | `Shorten::File` |
| `WAVPACK` | `WavPack::File` |
| `FLAC` | `FLAC::File` |
| `MP4` | `MP4::File` |
| `APE` | `APE::File` |
| `ASF` | `ASF::File` |
| `WAV` | `RIFF::WAV::File` |
| `AIFF` | `RIFF::AIFF::File` |
| `IT` | `IT::File` (bounded `IMPM` header and offset-table probe) |
| `S3M` | `S3M::File` (bounded `SCRM` header and pointer-table probe) |
| `XM` | `XM::File` (bounded Extended Module/stripped-XM header probe) |
| `MOD` | `Mod::File` (explicit 31-sample tracker marker and pattern-layout probe) |
| `MPEG` | `MPEG::File` |

Current parser dispatch count: **22**. Matroska is admitted through `Matroska::File::isSupported()` with a session-selected read style; phases 4.16.2–4.16.5 expose common PropertyMap/flat SimpleTag access, direct chapter editions/chapters/displays, metadata-only attachment snapshots, bounded selected-payload reads, guarded attachment mutations, read-only image-artwork extraction, per-track properties, CuePoints, SeekHead entries, and bounded Segment EBML structural/scalar snapshots with conservative write eligibility. MOD detection intentionally excludes markerless 15-sample NoiseTracker variants because TagLib's fallback accepts arbitrary unknown markers as that layout.

### 5.2 Confirmed upstream implementation caveats

- **Shorten:** `Shorten::File::save()` is an explicit stub. Its implementation logs “Saving not supported” and returns `false`; `Shorten::Tag` documents that tags are not supported. The binding exposes only an empty read-only `SHORTEN_TAG` family snapshot (`presentInSource = false`) plus detached Shorten technical properties. The stub is not a functional metadata API, and no write capability may be advertised.
- **Ogg FLAC:** `Ogg::FLAC::File::save()` is implemented, but if the rendered comment block exceeds the 24-bit metadata-block size it removes all pictures and retries. If it remains too large, it returns `false`. This is a material data-loss risk and must be handled by the existing preflight/guarded write contract; it must not be represented as unrestricted save support.
- **Matroska:** `WITH_MATROSKA` is enabled and parser admission uses `Matroska::File::isSupported()` with `FAST` as the bounded default read style. `Matroska::Properties` exposes document type/version, a first-recognized-audio CodecID, Segment title, bit depth, and common audio measurements. Phase 4.16.2 exposes the common PropertyMap and flat direct-child SimpleTag list; phase 4.16.3 exposes direct chapter editions, chapters, and displays; phase 4.16.4 adds metadata-only attachment enumeration, bounded extraction of one selected payload, guarded attachment create/replace/remove operations, and read-only artwork extraction for image MIME attachments. Phase 4.16.5 adds detached TrackEntry properties, CuePoint/CueTrackPositions, SeekHead entry offsets, and a bounded Segment EBML structural snapshot with decoded unsigned, floating-point, and string scalar values. Track/cue/SeekHead/EBML operations are read-only; no live EBML object or binary payload bytes cross JNI. The implementation uses a repository-owned fail-closed TagLib 2.3.2 configure-time patch because implementation details are not installed public APIs. Attachment metadata enumeration and selected reads use the separate attachment patch because the public `File::attachments()` accessor eagerly loads every deferred payload. The parser does not recursively expose nested SimpleTags or ChapterAtom trees, and the respective renderers reconstruct those blocks from limited public models. Existing Tags, Chapters, and Attachments blocks—including empty structural elements—remain read-only for mutation; files with other complex elements or incomplete FAST scans are also ineligible. The Segment EBML snapshot is bounded to 50,000 descriptors and depth 64, reports an incomplete flag when the source scan or descriptor traversal is incomplete, and is additionally checked against session container/text/metadata limits. `Matroska::File::save()` loads deferred attachment data, so unchanged copies use a byte-identical save checkpoint and guarded changed copies serialize only for eligible sources without pre-existing complex elements.
- **DSDIFF:** DSDIFF source is included by `WITH_DSF` and is admitted through a bounded FRM8/DSD form-header probe plus exact declared-root-size validation. DIIN title/artist, embedded ID3v2, tag-family strip, versioned ID3v2 save, specific properties, and bounded read-only root/child chunk traversal are connected in phase 4.15.2. Generic chunk mutators remain private upstream and are not reimplemented.
- **Tracker modules:** MOD, IT, S3M and XM source groups are included by `WITH_MOD` and are now admitted through format-specific bounded probes because these parsers do not provide one shared `isSupported(IOStream*)` API. MOD uses an explicit 31-sample marker whitelist and rejects the permissive markerless 15-sample fallback. Tracker tag/property structures remain later-phase work.
- **Format-specific APIs:** a parser being admitted and generic `Tag`/`PropertyMap` operations working does not establish full access to every frame, item, block, atom, chunk, chapter, attachment or format-specific property.

### 5.3 Implementation evidence model

For each symbol, the evidence should be read in this order: (1) public declaration in the installed header; (2) matching implementation source in the CMake `tag_LIB_SRCS` groups or header-only definition; (3) conditional compilation gate; (4) current native bridge call sites; (5) current Kotlin public contract. A declaration without a matching implementation is not marked as a working capability. A `.cpp` file existing on disk is not enough unless it is included by the source groups under the effective gate.

## 6. Current TagLib-Android binding coverage

### 6.1 Current public Kotlin surface

The current Kotlin public surface is centered on `TagLib` (runtime and binding version queries, plus generic content-detected opening from `File`, filesystem path, supported Android `Uri`, and duplicated caller-owned `ParcelFileDescriptor` sources), `TagSession` (including detached I/O/resource metrics), structured native diagnostics on `TagLibException`, `AudioTag`, `AudioProperties`, `AudioFormatInfo`, `Artwork` models (including the validated `ArtworkInput` and `ArtworkFormatDetails` models, plus common picture mutation methods), ID3v1-specific `Id3v1TagInfo` and `Id3v1Genres`, Monkey's Audio `ApeFileInfo` and `ApeAudioProperties`, ASF `AsfAudioProperties`, WAVE `WavAudioProperties`, `DsdiffAudioProperties`, `DsdiffChunkInfo`, `DsdiffChunkSnapshot`, `MatroskaAudioProperties`, `MatroskaSimpleTag`, `MatroskaChapterDisplay`, `MatroskaChapter`, `MatroskaChapterEdition`, `MatroskaAttachment`, `MatroskaAttachmentInput`, `MatroskaTrack`, `MatroskaCuePoint`, `MatroskaCueTrackPosition`, `MatroskaSeekHeadEntry`, `MatroskaEbmlSnapshot`, `MatroskaEbmlElement`, `MatroskaEbmlElementKind`, `MatroskaReadStyle`, `MatroskaWriteStyle`, tracker `ModAudioProperties`, `ItAudioProperties`, `S3mAudioProperties`, and `XmAudioProperties` snapshots, `TagWriteResult`, `TagPublicationResult`, `OpenOptions`, resource budgets (including independent attachment count, per-payload and aggregate-byte ceilings alongside artwork MIME and description limits), exceptions and `PublishMode`. It provides a generic metadata contract for the existing admitted formats, completed ID3v1 and ID3v2 operations, typed APE/MP4 item surfaces, WAV RIFF INFO and BEXT/iXML operations, Monkey's Audio file/property snapshots, AIFF/WAVE/DSF/MPC/TrueAudio/WavPack/Shorten/DSDIFF/Matroska-specific technical-property snapshots, flat Matroska SimpleTag reads and guarded mutations, Matroska chapter-edition/chapter/display snapshots and guarded chapter replacement, metadata-only Matroska attachment enumeration, selected attachment payload reads, guarded attachment mutations, read-only image-attachment artwork, detached per-track properties, cue positions, SeekHead entries and bounded structural EBML snapshots, DSDIFF DIIN/ID3v2 family operations and bounded read-only chunk inspection, and common `AudioProperties` for tracker formats. MOD, IT, S3M and XM now expose their limited shared tracker tag map and TagLib-backed common save operations; format-specific MOD/IT/S3M/XM property snapshots are now exposed; pattern, instrument, sample, and effect structures remain unavailable. Shorten continues to expose its empty read-only tag stub. Tracker COMMENT is a newline-delimited projection of instrument/sample names (and IT message text), not an independent free-form comment.

Current public Kotlin top-level files audited: `MatroskaAttachment.kt`, `MatroskaAttachmentInput.kt`, `MatroskaTrack.kt`, `MatroskaCuePoint.kt`, `MatroskaSeekHeadEntry.kt`, `MatroskaEbmlSnapshot.kt`, `Artwork.kt`, `ArtworkInput.kt`, `ArtworkFormatDetails.kt`, `AudioFormatInfo.kt`, `AudioProperties.kt`, `AudioTag.kt`, `ApeItem.kt`, `ApeItemValue.kt`, `ApeTagInfo.kt`, `ApeFileInfo.kt`, `ApeAudioProperties.kt`, `AsfAudioProperties.kt`, `AiffAudioProperties.kt`, `WavAudioProperties.kt`, `DsfAudioProperties.kt`, `DsdiffAudioProperties.kt`, `DsdiffChunkInfo.kt`, `DsdiffChunkSnapshot.kt`, `MpcAudioProperties.kt`, `TtaAudioProperties.kt`, `WavPackAudioProperties.kt`, `ShortenAudioProperties.kt`, `MatroskaAudioProperties.kt`, `MatroskaOptions.kt`, `MatroskaChapterDisplay.kt`, `MatroskaChapter.kt`, `MatroskaChapterEdition.kt`, `WavInfoField.kt`, `WavBroadcastInfo.kt`, `Id3v1TagInfo.kt`, `Id3v1Genres.kt`, `OpenOptions.kt`, `PublishMode.kt`, `ResourceBudgets.kt`, `TagLib.kt`, `TagLibException.kt`, `TagPublicationResult.kt`, `TagSession.kt`, `TagWriteResult.kt`, `VersionNumber.kt`, `TagLibDiagnostic.kt`, `TagSessionMetrics.kt`.

`TagSession.artworkFormatDetails()` returns the immutable `ArtworkFormatDetails`
for the active native storage representation, including represented metadata
fields, mutation availability, picture-count constraints where known, and
format limitations. It is a format-level descriptor rather than a per-image
payload validation result.

### 6.2 Current JNI operations

`NativeBridge.java` declares these native operations:

- `nativeGetBackendVersion`
- `nativeLockFile`
- `nativeUnlockFile`
- `nativeOpen`
- `nativeGetAudioProperties`
- `nativeGetFormatInfo`
- `nativeGetTagSnapshot`
- `nativeGetId3v1TagInfo`
- `nativeSetId3v1GenreNumber`
- `nativeGetId3v1Genres`
- `nativeGetApeItems`
- `nativeGetApeItem`
- `nativeGetApeTagInfo`
- `nativeGetApeFileInfo`
- `nativeGetApeAudioProperties`
- `nativeGetAsfAudioProperties`
- `nativeGetAiffAudioProperties`
- `nativeGetWavAudioProperties`
- `nativeGetDsdiffAudioProperties`
- `nativeGetDsdiffChunkSnapshot`
- `nativeReadDsdiffChunkData`
- `nativeGetDsfAudioProperties`
- `nativeGetMpcAudioProperties`
- `nativeGetTtaAudioProperties`
- `nativeGetWavPackAudioProperties`
- `nativeGetShortenAudioProperties`
- `nativeGetMatroskaAudioProperties`
- `nativeGetMatroskaAttachments`
- `nativeReadMatroskaAttachment`
- `nativeGetMatroskaTracks`
- `nativeGetMatroskaCuePoints`
- `nativeGetMatroskaSeekHeadEntries`
- `nativeGetMatroskaEbmlSnapshot`
- `nativeAddMatroskaAttachment`
- `nativeReplaceMatroskaAttachment`
- `nativeRemoveMatroskaAttachment`
- `nativeRemoveAllMatroskaAttachments`
- `nativeGetWavInfoFields`
- `nativeGetWavInfoField`
- `nativeSetWavInfoField`
- `nativeRemoveWavInfoField`
- `nativeSetApeItem`
- `nativeRemoveApeItem`
- `nativeGetAsfAttributes`
- `nativeGetAsfAttributesForName`
- `nativeHasAsfAttribute`
- `nativeSetAsfAttribute`
- `nativeSetAsfAttributes`
- `nativeAddAsfAttribute`
- `nativeRemoveAsfAttribute`
- `nativeGetIoMetrics`
- `nativeGetArtworkInfo`
- `nativeGetArtwork`
- `nativeGetComplexPropertyKeys`
- `nativeGetComplexProperties`
- `nativeSetComplexProperties`
- `nativeGetTagComplexPropertyKeys`
- `nativeGetTagComplexProperties`
- `nativeSetTagComplexProperties`
- `nativeSetProperties`
- `nativeRemoveUnsupportedProperties`
- `nativeSave`
- `nativePublish`
- `nativePublishContentUri`
- `nativeClose`

The bridge currently transports session open/close, common and format-specific audio properties, format information, common tag snapshots (including the intrinsic `TRACKER_METADATA` family for MOD/IT/S3M/XM), ID3v1 details and raw genre operations, the TagLib ID3v1 genre table, APE item/footer and Monkey's Audio file/property operations, typed ASF attribute reads/mutations, typed WAV RIFF INFO and BEXT/iXML reads/mutations, bounded WAV RIFF chunk snapshots and indexed payload reads, WAVE-specific format-ID/bit-depth/sample-frame properties, AIFF-specific audio properties plus ID3v2 presence/strip behavior, DSDIFF-specific audio properties and bounded root/child chunk snapshots/payload reads, and MPC, TrueAudio, WavPack, and Shorten-specific audio properties, I/O metrics, artwork metadata/bytes, common and tag-scoped complex-property reads/writes, common property mutation, unsupported-property removal, save, local publication, and content URI publication. Typed JNI operations are also present for Matroska flat SimpleTags (`nativeGetMatroskaSimpleTags`, `nativeAddMatroskaSimpleTag`, `nativeReplaceMatroskaSimpleTag`, `nativeRemoveMatroskaSimpleTag`, `nativeRemoveAllMatroskaSimpleTags`), direct chapter edition/chapter/display snapshots and whole-collection replacement (`nativeGetMatroskaChapterEditions`, `nativeSetMatroskaChapterEditions`), and metadata-only attachment enumeration, selected-payload reads, and guarded attachment create/replace/remove (`nativeGetMatroskaAttachments`, `nativeReadMatroskaAttachment`, `nativeAddMatroskaAttachment`, `nativeReplaceMatroskaAttachment`, `nativeRemoveMatroskaAttachment`, `nativeRemoveAllMatroskaAttachments`), ID3v2 frames, MP4 items, MP4 Nero/QuickTime chapters, bounded MP4 atom snapshots and leaf-payload reads (`nativeGetMp4Atoms`, `nativeGetMp4AtomPayload`), MP4-specific audio properties (`nativeGetMp4AudioProperties`), live MP4 tag presence (`nativeHasMp4Tag`), and selected FLAC metadata operations. APE item/footer DTO transport is available for MPEG, APE, MPC, and WavPack. Typed JNI operations are available for WAV RIFF INFO and BEXT/iXML metadata, read-only RIFF chunk traversal for WAV, and read-only DSDIFF chunk traversal plus indexed payload reads. Generic DSDIFF chunk mutation, Matroska nested SimpleTag and nested ChapterAtom hierarchies, Segment/Info internals, chapter track/segment/process references, binary EBML payload access and EBML mutation, and tracker pattern/instrument/sample structures remain unavailable. Detached read-only track, CuePoint, SeekHead, and bounded EBML structural/scalar snapshots are now available through the 4.16.5 inspection operations.

### 6.3 Existing upstream symbols used by the native bridge

- `TagLib::File` / `TagLib::Tag` common property operations: `properties()`, `setProperties()`, `removeUnsupportedProperties()`, `audioProperties()` and `save()`.
- `TagLib::AudioProperties` common duration/bitrate/sample-rate/channel interface.
- `TagLib::PropertyMap`, `String`, `StringList`, `Variant`, `ByteVector`, `ByteVectorList`, `VariantMap` and recursive `List`/`Map` values for detached common metadata and normalized complex properties; Kotlin receives strings, immutable collections, defensive byte-array copies, and the sealed `ComplexValue` hierarchy.
- `TagLib::VersionNumber` and `TagLib::runtimeVersion()` for the detached TagLib runtime-version snapshot exposed by `TagLib.version()`.
- `APE::Tag::itemListMap()`, `setItem()`, `removeItem()`, `footer()`, `checkKey()`, and `APE::Item` typed accessors for values, raw non-text data, item types, and read-only flags.
- `APE::File::hasAPETag()`, `hasID3v1Tag()`, `APETag()`, `ID3v1Tag()`, `setProperties()`, `strip()`, `save()`, and `APE::Properties` measurements for Monkey's Audio-only format-specific snapshots.
- `ASF::File::audioProperties()` and `ASF::Properties` for ASF-specific bit depth, codec family/name/description, and encryption state, detached from the parser object.
- `MPC::File::audioProperties()` and `MPC::Properties` for stream version, frame/sample counts, and signed Q8.8 track/album gain and peak measurements.
- `TrueAudio::File::audioProperties()`, `ID3v1Tag()`, `ID3v2Tag()`, `hasID3v1Tag()`, `hasID3v2Tag()`, `strip()`, and default `save()`, together with `TrueAudio::Properties::ttaVersion()`, `bitsPerSample()`, and `sampleFrames()`.
- `Shorten::File::audioProperties()`, `tag()`, `properties()`, and `save()`, together with `Shorten::Properties::shortenVersion()`, `fileType()`, `bitsPerSample()`, and `sampleFrames()`. `Shorten::Tag::properties()` always returns an empty map and its setters are no-ops; `Shorten::File::save()` always returns false.
- `RIFF::AIFF::File::tag()`, `hasID3v2Tag()`, `audioProperties()`, `save()`, and `save(ID3v2::Version)`, together with `RIFF::AIFF::Properties::bitsPerSample()`, `sampleFrames()`, `isAiffC()`, `compressionType()`, and `compressionName()`. AIFF ID3v2 removal is implemented through `ID3v2::Tag::frameList()` and `removeFrame()` followed by the AIFF save operation.
- `DSDIFF::File::ID3v2Tag()`, `DIINTag()`, `hasID3v2Tag()`, `hasDIINTag()`, `save()`, `save(TagTypes, StripTags, ID3v2::Version)`, and `strip(TagTypes)` for distinct ID3v2/DIIN families; `DSDIFF::Properties::bitsPerSample()` and `sampleCount()` for specific audio properties; `DIIN::Tag::title()`, `artist()`, `properties()`, and `setProperties()` for its two supported text fields.
- `RIFF::WAV::File::InfoTag()` and `RIFF::Info::Tag::fieldListMap()`, `fieldText()`, `setFieldText()`, and `removeField()` for typed four-byte INFO fields independent of ID3v2.
- `RIFF::WAV::File::BEXTData()`, `setBEXTData()`, `iXMLData()`, `setiXMLData()`, `hasBEXTData()`, and `hasiXMLData()` for raw BEXT bytes, TagLib-decoded iXML UTF-8 text, and chunk presence.
- Protected `RIFF::File::chunkCount()`, `chunkName()`, `chunkOffset()`, `chunkDataSize64()`, `chunkPadding()`, and `chunkData()` are exposed through the project's WAV-only `InspectableWavFile` read adapter. `chunkOffset()` is the payload start. `chunkData()` changes the stream read position and is wrapped with position restoration; it returns a `ByteVector` and therefore cannot transport the complete payload of an oversized RF64/BW64 chunk.
- `ASF::Tag::attributeListMap()`, `contains()`, `attribute()`, `setAttribute()`, `addAttribute()`, `removeItem()`, and `complexProperties("PICTURE")`, together with the typed `ASF::Attribute` accessors and `ASF::Picture` conversion API.
- `ID3v1::Tag::genreNumber()`, `setGenreNumber()`, `track()`, `genreList()`, and the default Latin-1 representation for the typed ID3v1 details and raw genre operations.
- Parser implementations for the 21 admitted format families in Section 5.1, including the project MP4 ItemFactory, WAV RIFF-inspection adapter, and bounded DSDIFF/tracker admission probes.
- Selected `dynamic_cast` checks for MPEG, FLAC, APE, WAV, AIFF, DSF, DSDIFF, TrueAudio, WavPack, MPC, MOD, IT, S3M and XM in format/capability reporting.
- FLAC-specific preservation preflight and metadata inspection, including Xiph comments, FLAC pictures, BEXT and iXML payloads.
- Format-specific artwork adapters for ID3v2 APIC, FLAC picture blocks, Xiph comment pictures, ASF WM/Picture attributes, and MP4 covr cover art. MPEG artwork is explicitly scoped to ID3v2 so ID3v1 and APE tag families are not modified. Other formats continue to use normalized `PICTURE` complex properties where available.

### 6.4 Current implementation status summary

| Capability area | TagLib 2.3.2 | Current Android binding |
|---|---|---|
| Common properties and multi-value maps | Implemented through `Tag`, `File` and `PropertyMap` | Generic read/write/remove-unsupported wrapper implemented |
| Common audio properties | Implemented through `AudioProperties` and per-format `Properties` | Detached common snapshot implemented (duration, bitrate, sample rate, channels) |
| Toolkit value types | Public `String`, `StringList`, `ByteVector`, `ByteVectorList`, `Variant`, `VariantMap`, `List`, `Map`, `VersionNumber`, picture-type and version constants | Mapped to Kotlin `String`, immutable `List`/`Map`, defensively copied `ByteArray` values, recursive `ComplexValue` snapshots, the existing `PictureType` enum, and `toolkit.VersionNumber`; `TagLib.version()` reads `TagLib::runtimeVersion()` through a scalar JNI value, while `TagLib.bindingVersion()` reports the build-configured binding version. No live TagLib toolkit object or generic collection crosses JNI. |
| Utilities and diagnostics | `VersionNumber`, `DebugListener`, native toolkit and parser failures, stream/resource instrumentation | Public TagLib runtime and binding versions, optional structured diagnostics on JNI-originated `TagLibException`s, and detached per-session I/O/resource metrics are exposed. `DebugListener` remains excluded because TagLib stores one process-global unsynchronized raw listener pointer that cannot be scoped to a session or safely bound to Android callback lifetimes. |
| Artwork | Multiple typed implementations plus normalized complex-property interface | Detached common snapshots, format-level representation details, and format-specific mutation dispatch for ID3v2 APIC plus verified FLAC/Xiph/ASF/MP4 handlers; MP4 additionally exposes `Mp4CoverArt` with native format and byte-preserving `covr` operations |
| ID3v1 and ID3v2 | Public tag/frame APIs and source implementations | ID3v1 version/details, Latin-1-safe field writes, raw genre byte, canonical genre table, and selective strip are exposed for six admitted parser families; ID3v2 typed frame API remains unexposed |
| APE items | Public typed item APIs and source implementations | Typed text/binary/locator/reserved snapshots, lookup, read-only-aware mutation, footer information, and bounded JNI transport for MPEG, APE, MPC, and WavPack |
| ASF attributes and technical properties | Public typed attribute/property APIs and source implementations | Typed snapshots, exact-name lookup, multivalue replacement/append/removal, seven recognized attribute kinds, language/stream selectors, parsed picture values, and ASF-specific audio properties (bit depth, codec classification/name/description, encryption) exposed through Kotlin/JNI; unknown attribute type codes remain an upstream parser limitation |
| MPC technical properties | Public `MPC::Properties` API | Detached stream version, total/sample frame counts, and signed Q8.8 track/album ReplayGain values exposed through Kotlin/JNI; generic APEv2/ID3v1 tag operations remain shared |
| WAV RIFF INFO fields | Public `RIFF::Info::Tag` field-map and mutation APIs | Typed enumeration/exact-ID lookup/create/replace/removal with four-byte ASCII validation and metadata/container budgets; duplicate IDs collapse in TagLib's map and values use the default UTF-8 handler |
| WAV BEXT/iXML metadata | Public `RIFF::WAV::File` raw BEXT/iXML accessors and presence flags | Raw BEXT bytes, complete iXML UTF-8 text, presence snapshots, and complete-payload replacement/removal with pending-state tracking and bounded JNI transport; no structured BEXT/XML parser |
| WAV RIFF chunks | Protected `RIFF::File` chunk enumeration, offset, size, padding, identifier and payload readers | WAV-only subclass adapter exposes ordered detached top-level chunk metadata and bounded indexed payload reads. Generic `setChunkData()` / `removeChunk()` remain unavailable because they are protected and immediately rewrite the stream. |
| FLAC blocks / pictures | Public typed metadata-block and picture APIs | Generic artwork read/write through normalized PICTURE properties; no full typed metadata-block API |
| Ogg/Xiph comments | Public Xiph comment APIs | Common properties; no complete typed comment API |
| MP4 items, atoms, cover art, chapters, properties and STEM | Public typed APIs and source implementations | Typed MP4 item snapshots/mutations, raw opaque STEM bytes, dedicated ordered `covr` cover-art reads/mutations, independent Nero/QuickTime chapter snapshots/mutations, bounded read-only atom hierarchy/payload inspection, MP4-specific audio properties, live `hasMP4Tag()`, and guarded MP4 metadata stripping; generic atom mutation and structured STEM interpretation remain unexposed |
| RIFF/WAV/AIFF structures | Public file/tag/properties APIs and protected RIFF chunk readers | WAV parser plus detached `WavAudioProperties` (format ID, bit depth, sample frames), INFO and BEXT/iXML payload access, ordered top-level WAV chunk snapshots and bounded indexed payload reads; AIFF exposes ID3v2, source presence, versioned save, selective strip, and AIFF-specific properties, while AIFF chunk traversal and generic chunk mutation remain unavailable |
| DSF | Public file/properties API and source implementation | Parser admitted; common metadata, ID3v2 creation/frame mutation/versioned save/selective strip, and detached DSF-specific properties exposed; source tag-presence remains ambiguous for empty physical tags |
| DSDIFF | Public file/properties/DIIN tag API and source implementation | DIIN/ID3v2 family snapshots, presence, creation, family-scoped writes and selective strip; ID3v2 frames/versioned save; DSDIFF-specific properties; ID3v2-backed artwork; bounded read-only root/child chunk snapshots and payload reads. Generic chunk mutation remains unavailable because upstream helpers are private |
| MPC, WavPack, Shorten | Public parser/properties APIs and source implementations | MPC/WavPack expose their format-specific technical properties together with existing APEv2/ID3v1 details and mutation where their accessors exist; WavPack delegates parallel-tag saving to TagLib; Shorten exposes detached technical properties and an empty read-only tag stub while all writes remain unavailable upstream |
| TrueAudio tags and technical properties | Public `TrueAudio::File` and `TrueAudio::Properties` APIs | Physical ID3v1/ID3v2 presence, generic creation/mutation/selective strip/default save are reused; detached TTA version and complete version-1 technical fields are exposed through Kotlin/JNI; explicit versioned save remains unsupported |
| Matroska / EBML | Public `Matroska::File`, `Matroska::Properties`, `Matroska::Tag`, `Matroska::SimpleTag`, `Matroska::Chapters`, `Matroska::ChapterEdition`, `Matroska::Chapter`, `Matroska::Attachments`, `Matroska::AttachedFile`, and `Matroska::WriteStyle` APIs plus bounded project-owned accessors for deferred payloads and inspection snapshots | Parser admitted with configurable read style; detached document/codec/Segment-title/bit-depth properties; flat direct-child SimpleTag and common PropertyMap APIs; direct chapter snapshots; metadata-only attachment metadata and selected-payload reads; guarded attachment create/replace/remove; image attachments mapped to read-only generic artwork; detached per-track properties, CuePoints/CueTrackPositions, SeekHead positions, and bounded Segment EBML structural/scalar snapshots. All 4.16.5 inspection is read-only. Mutations require complete writable scans and no pre-existing Tags, Chapters, Attachments or other complex elements, including empty structural blocks; no nested SimpleTag/ChapterAtom hierarchy, raw TimestampScale getter, chapter references/processes, live EBML objects, or binary EBML payload extraction |
| MOD / IT / S3M / XM | Public parser/tag/properties APIs and source implementations | Bounded parser admission; shared `TRACKER_METADATA` snapshots and common title/comment writes through the concrete `File::save()` implementations; derived tracker name is read-only except XM; artwork, multivalue, create, and strip are unavailable; format-specific scalar property snapshots are exposed in 4.15.4; pattern, instrument, sample, and effect structures remain unavailable |
| Low-level toolkit I/O | Public C++ toolkit interfaces | Internal checked descriptor stream is used; no public TagLib stream API |

## 7. Exposure decisions and Android safety contract

### 7.1 Default mapping

- Common metadata and audio-property abstractions: `WRAPPER` into stable Kotlin interfaces and immutable snapshots.
- Format-specific `File`, `Tag`, `Properties`, frame, item, block, chapter, attachment and attribute objects: `WRAPPER`; expose typed Kotlin models/operations only after each format phase defines its validation, mutation semantics, and preservation guarantees.
- Pure enum/value concepts: `EXPOSE` through Kotlin enums or immutable values. Unknown upstream values must remain representable where data preservation or forward compatibility requires it.
- Toolkit containers and string/binary primitives: `WRAPPER` where they carry user metadata; map `String`/`StringList` to Kotlin `String`/immutable `List<String>`, `ByteVector`/`ByteVectorList` to defensively copied `ByteArray` values, and `Variant`/`VariantMap`/`List`/`Map` to recursive `ComplexValue`/immutable Kotlin collections. Do not expose live native objects.
- Toolkit version and picture categories: expose `VersionNumber` as an immutable packed-value wrapper and `PictureType` as the existing Kotlin enum; retain unrecognized picture-category text in `ArtworkInfo.nativeType`. TagLib version macros are represented by the runtime version value rather than exported as raw preprocessor constants.
- File streams, `FileRef` resolvers, low-level parser headers, atom/element machinery and debug listeners: `INTERNAL`. TagLib 2.3.2 `DebugListener` is process-global, unsynchronized, and caller-owned; it cannot be exposed as an opt-in session listener without cross-session callback leakage, race hazards, or a callback outliving a Kotlin/Android owner.
- `Shorten::Tag`: `WRAPPER` only as a detached empty `SHORTEN_TAG` stub snapshot. Its no-op setters are not surfaced, source presence remains false, and no Shorten write capability may be advertised.
- `Matroska::File`, `Matroska::Properties`, `Matroska::Tag`, `Matroska::SimpleTag`, `Matroska::Chapters`, `Matroska::ChapterEdition`, `Matroska::Chapter`, `Matroska::Attachments`, and `Matroska::AttachedFile`: `WRAPPER` through parser/session, detached technical properties, common PropertyMap projection, flat direct-child SimpleTag snapshots, direct chapter edition/chapter/display snapshots, metadata-only attachment snapshots, bounded reads of one selected attachment payload, detached TrackEntry/CuePoint/SeekHead snapshots, and bounded read-only Segment EBML descriptor snapshots. Attachment create/replace/remove is allowed only for complete writable sources with no pre-existing Tags, Chapters, or Attachments elements—including empty elements—or other reported complex elements. TagLib does not preserve nested/unknown Tags children, unmodeled ChapterAtom children/references, or arbitrary source Attachment EBML children when rebuilding those blocks. Image MIME attachments participate in read-only generic artwork extraction; generic artwork mutation remains unavailable. Track/cue/SeekHead/EBML inspection is read-only; no binary EBML payloads or live EBML objects cross JNI. Segment/Info internals, raw TimestampScale, chapter references/processes, nested chapter atoms, and full typed safe EBML editing remain outside the current public contract.

### 7.2 Required boundary for every future wrapper

1. Kotlin remains the public API; Java `NativeBridge` remains the internal JNI declaration/DTO boundary; C++ owns TagLib objects and operations.
2. No C++ pointer, reference, iterator, stream, TagLib object, or borrowed buffer crosses JNI as a live object. Return detached snapshots and copy byte arrays.
3. Every operation that touches a live TagLib parser or tag runs under the existing native session lifecycle and serialization. Do not create independent native ownership paths outside `NativeSession` without an approved architecture change.
4. Mutation occurs on the private Working Copy. `save()` and `publish()` remain separate. A wrapper must not bypass the session failure/poisoning state, resource budgets, or publication checks.
5. Format capability reporting must reflect the concrete parser and operation actually available for the current session. A Kotlin enum or compiled upstream class is not evidence of parser admission or write support.
6. All input strings, counts, offsets, byte lengths, indices, and nested structures need explicit validation and applicable resource budgets before JNI allocation or TagLib mutation.
7. Unknown metadata must be preserved or explicitly reported as unhandled; it must not be silently discarded by a typed wrapper.

### 7.3 Member-level exceptions

- `AudioProperties::length()` is deprecated upstream. New Kotlin API should use millisecond/second duration accessors and avoid adding a deprecated parallel contract.
- `ByteVector::data()`, `String::toCString()`, pointer-returning `tag()`, `audioProperties()`, `file()`, `IOStream` and all reference-returning collection accessors must be converted into owned snapshots; never expose their pointer/reference semantics.
- `Shorten::File::save()` must not be mapped to a successful write capability; the implementation always returns false with “Saving not supported”.
- `Ogg::FLAC::File::save()` needs the existing preflight/guarded behavior because upstream can remove pictures when the comment block exceeds the representable size.
- Format-specific mutators that return unhandled data or boolean failure must preserve those outcomes in Kotlin result types; do not convert partial writes into unconditional success.

## 8. Traceability into the roadmap

| Inventory family | Primary follow-up phase | Required scope |
|---|---|---|
| Core Tag, File, PropertyMap, toolkit value models and file operations | 4.7 | Safe common typed operations, property mapping, snapshots and session-bound wrappers |
| Artwork and picture structures | 4.8 | Typed artwork read/write paths and format-specific preservation |
| MPEG, ID3v1, ID3v2 and all public frame classes | 4.9 | Typed frame access, frame mutation, unknown-frame preservation, ID3 variants |
| FLAC, Ogg, Xiph, Vorbis, Opus, Speex and Ogg FLAC | 4.10 | Comments, blocks, pictures, stream variants and documented Ogg FLAC limitations |
| MP4 items, atoms, cover art, chapters and stems | 4.11 | Typed metadata, atoms/items, chapter lists and safe mutation |
| APE and ASF | 4.12 | APE items and ASF attributes/pictures |
| RIFF, WAV, AIFF, INFO, BEXT and iXML | 4.13 | WAV INFO, raw BEXT/iXML payload APIs, read-only WAV RIFF chunk inspection, and AIFF ID3v2/properties/selective strip; AIFF INFO/BEXT/iXML-specific access and AIFF chunk traversal remain unavailable because TagLib 2.3.2 has no suitable public API |
| DSF, MPC, TrueAudio, WavPack and Shorten | 4.14 | Format-specific tags/properties, bounded admission and write limitations |
| DSDIFF and Tracker modules | 4.15.1–4.15.4 | Bounded parser admission in 4.15.1; DSDIFF tags/properties/read-only chunks in 4.15.2; common `Mod::Tag` metadata and save semantics in 4.15.3; MOD/IT/S3M/XM format-specific scalar property snapshots in 4.15.4; structured pattern/instrument/sample/effect data remains unavailable |
| Matroska and public Matroska structures | 4.16 | Bounded parser admission, tags, chapters, attachments, tracks and EBML-backed data |
| AudioProperties and shared toolkit operations | 4.17.1–4.17.4 | Complete technical properties, safe toolkit value mappings, runtime and binding versions, structured native diagnostics, and detached session I/O/resource metrics; retain the process-global DebugListener as an explicit safety exclusion |
| Cross-family integration and documentation | 4.18 | Capability truthfulness, API consistency and public documentation |
| Full adversarial/regression verification | 4.19 | Former 4.5.8 write regression plus exhaustive format/JNI/resource/publication validation |

## 9. Audit limitations and verification status

- This is a source-level inventory against the supplied TagLib 2.3.2 archive and repository snapshot, not a runtime conformance test.
- Header declarations are extracted from `tag_HDRS`; CMake gates and `tag_LIB_SRCS` are used to distinguish public installation from private implementation and to record source inclusion.
- A source file being compiled does not prove every branch is reachable or every format structure is correctly handled on real media. Runtime behavior and malformed-input behavior remain subject to the later test campaign.
- The public member catalogue lists declarations present in the headers, including overloads and aliases. Inline implementation details and behavior are not inferred solely from a declaration; source inspection is required for each implementation phase.
- The current Android binding coverage is established from the current Kotlin files, Java JNI declarations and native bridge call sites. No unreferenced TagLib class is marked as already exposed merely because it is compiled.
- No Android build, host test suite, fuzz campaign or device test was run as part of this source-level audit update.

## 10. Completion criteria for phase 4.6.1

- All `tag_HDRS` entries, including generated `taglib_config.h`, are accounted for.
- `tag_PRIVATE_HDRS` is kept separate from the installed public API.
- Every listed public class/struct and enum has an exposure decision or an explicit reason for internal/excluded handling.
- Public member declarations and overloads are catalogued without claiming implementation from declaration alone.
- CMake build gates, compiled source groups, current parser admission and current Kotlin/JNI coverage are distinguished.
- Known Shorten and Ogg FLAC limitations are recorded.
- Follow-up phases are traceable to the relevant API families.
- `docs/architecture/FILES.md` registers this inventory and reflects the current phase status relevant to the roadmap.


## Phase 4.9.2 — ID3v2 tag structure

- `Id3v2TagInfo` exposes the parsed major/revision version, TagLib-supported header indicators, extended-header size when available, declared and complete tag sizes, derived padding when internally consistent, and frame identifiers in parsed order.
- `TagSession.id3v2TagInfo()` returns `null` when the current source has no ID3v2 tag. The frame identifier list is detached and immutable; duplicate identifiers and their order are preserved.
- `Id3v2WriteVersion` and `TagSession.save(version)` request ID3v2.3 or ID3v2.4 serialization. TagLib 2.3.2 exposes versioned save overloads for MPEG, WAV, AIFF and DSF. Other admitted formats reject the overload rather than ignore the requested version.
- The existing `save()` overload remains unchanged and delegates to each format's default TagLib save operation.
- Save preflight rejects tags declaring unsynchronisation, extended headers or footers because TagLib 2.3.2's ID3v2 renderer does not preserve those structures. It also rejects non-four-byte frame identifiers and frames marked with tag-alter-preservation because the renderer discards them. TagLib writes revision zero when rendering the header. The native save path also rejects a rendered ID3v2 body larger than the 28-bit synchsafe maximum before it can be synchronized or published.
- ID3v2.4 to ID3v2.3 conversion is not guaranteed to preserve every frame: TagLib's downgrade implementation may discard frames unsupported by ID3v2.3.


## Phase 4.9.4 — Typed ID3v2 frame models

- Kotlin semantic models and binary codecs cover the public TagLib 2.3.2 ID3v2 frame families: text identification/user text, URL/user URL, comments, unsynchronized and synchronized lyrics, attached pictures, unique identifiers, popularimeters, private frames, general encapsulated objects, ownership, relative volume, event timing, chapters, table of contents, and podcast frames.
- Unrecognized frame IDs and malformed known frame payloads remain available as `Id3v2TypedFrame.Opaque` with their complete TagLib-rendered representation.
- `TagSession.id3v2TypedFrames()` decodes TagLib-rendered frame representations using the active tag's ID3v2.3 or ID3v2.4 version. Frame order and duplicates remain those of the generic frame snapshot API.
- `addId3v2TypedFrame()` and `replaceId3v2TypedFrame()` encode semantic models and delegate to the phase 4.9.3 native mutation path. Encoded frames use zero frame flags; they do not preserve flags from a replaced frame.
- `CHAP` and `CTOC` expose embedded frames recursively with explicit nesting and item budgets. Malformed nested structures fall back to an opaque frame rather than being partially reconstructed.
- Opaque frame models and binary-bearing typed models retain defensive copies. Text and binary payloads are bounded by the session metadata/text budgets; APIC additionally uses configured artwork count, byte, MIME and description limits.
- The Kotlin codec handles ID3v2.3 big-endian frame sizes and ID3v2.4 synchsafe frame sizes, and enforces the version-specific text encoding sets. It does not promise source-byte identity, unsynchronisation preservation, or retention of frame flags when encoding a new typed frame.


## Phase 4.13.4 — AIFF

- `AiffAudioProperties` exposes `bitsPerSample`, the unsigned `sampleFrames` count widened to Kotlin `Long`, `isAiffC`, the raw four-byte `compressionType` when present, and the TagLib-decoded `compressionName`. The byte array is defensively copied on construction and on access. A standard AIFF stream reports an empty compression identifier/name; unavailable or non-positive bit depth is represented as null, while a zero sample-frame count is preserved.
- `TagSession.aiffAudioProperties` returns the TagLib AIFF-specific snapshot for AIFF sessions and null for other formats or when the parser has no properties object. Common duration/bitrate/sample-rate/channel values remain available through `audioProperties`.
- AIFF ID3v2 source presence uses `AIFF::File::hasID3v2Tag()`. Generic ID3v2 frame enumeration and binary mutation reuse the existing TagLib ID3v2 adapter. `TagSession.save(Id3v2WriteVersion)` reuses the already-connected `AIFF::File::save(ID3v2::Version)` route.
- `TagSession.stripTag(AudioTagType.ID3V2)` snapshots the frame pointers into a non-owning STL vector, removes every frame using `ID3v2::Tag::removeFrame()`, and lets `AIFF::File::save()` remove the ID3 chunks. The source-presence report remains an opening-time snapshot.
- TagLib's AIFF save path removes both `ID3 ` and `id3 ` chunk spellings and writes at most one rendered `ID3 ` chunk when the tag is non-empty. Other RIFF chunks are left to the upstream RIFF implementation; no byte-for-byte whole-file preservation promise is made.
- TagLib 2.3.2 provides no AIFF INFO, BEXT, or iXML accessor and no dedicated AIFF strip API. Those WAV-specific APIs are not fabricated for AIFF. AIFF chunk enumeration and generic chunk mutation remain unexposed because the RIFF chunk methods are protected and mutation methods rewrite the stream.
- `AIFF_AUDIO_PROPERTIES_READ` and `DSF_AUDIO_PROPERTIES_READ` are advertised at both the format and session capability layers, including read-only sessions for each format. Existing ID3v2 capability reporting and versioned-save behavior are reused rather than duplicated.


## Phase 4.14.1 — DSF

- `DsfAudioProperties` exposes the six fields provided by `DSF::Properties`: `formatVersion`, `formatId`, `channelType`, `bitsPerSample`, `sampleCount`, and `blockSizePerChannel`. Negative signed accessor results map to null in Kotlin; zero is preserved. `sampleCount` is transported as JNI `jlong` from TagLib's signed `long long` accessor. Channel-type codes retain TagLib's values and are not substituted for the common audio channel count.
- `TagSession.dsfAudioProperties` returns the detached snapshot for DSF sessions and null for non-DSF sessions or when the properties object is unavailable. `DSF_AUDIO_PROPERTIES_READ` is advertised at both format and session levels, including read-only sessions.
- Existing ID3v2 frame enumeration, binary mutation, and `save(Id3v2WriteVersion)` continue to use the DSF accessor and `DSF::File::save(ID3v2::Version)` overload. `createTag(AudioTagType.ID3V2)` marks a deliberately created empty in-memory tag so shared ID3v2 frame creation can add its first frame even when the source DSF metadata offset is zero.
- `stripTag(AudioTagType.ID3V2)` copies the current frame pointer sequence, removes each frame with `ID3v2::Tag::removeFrame()`, and lets the existing DSF save path remove the metadata block when the source was known to contain parsed frames. Empty-tag save preflight does not apply source-only ID3 header preservation checks when the complete tag is intentionally removed. When no source ID3v2 frames were detected, empty-tag saves are skipped to avoid truncating undeclared trailing bytes.
- TagLib 2.3.2 always constructs an ID3v2 tag object for DSF, even when `metadataOffset` is zero. It has no public `hasID3v2Tag()` or dedicated strip API. Source-family reporting therefore uses a non-empty parsed frame list; an empty physical ID3v2 block cannot be distinguished from absence through the public API.
- When the DSF tag is empty and the source had parsed ID3v2 frames, `DSF::File::save()` sets the metadata offset to zero, updates the declared file size, and truncates at the prior metadata offset. When no source frames were detected, the binding skips the empty-tag save because TagLib would truncate at the declared file size even without metadata; this preserves undeclared trailing bytes in that no-op case. TagLib's parser allows such trailing bytes, so whole-file byte-exact preservation after a real metadata rewrite is not promised. The implementation does not inspect or edit DSD audio data or expose generic DSF/DSDIFF chunks.
- No TagLib source, toolchain version, or dependency pin is changed.

## Phase 4.14.2 — Musepack (MPC)

- `MpcAudioProperties` exposes `mpcVersion`, `totalFrames`, `sampleFrames`, and the track/album gain and peak values from `MPC::Properties`. Unsigned frame counts are widened to `Long`; an unrepresentable sample-frame count maps to null. The SV8 parser leaves `totalFrames` at zero because TagLib does not provide that count in its current API.
- ReplayGain measurements retain TagLib's signed Q8.8 units (1/256 dB). Zero values are preserved because TagLib does not provide a separate presence indicator for each measurement.
- `TagSession.mpcAudioProperties` is available for MPC sessions. `MPC_AUDIO_PROPERTIES_READ` is present at format and session levels, including read-only sessions. Common duration, bitrate, sample rate and channels continue to use `audioProperties`.
- Existing generic tag operations expose the two parallel metadata families, `APE_V2` and `ID3V1`: source presence through `formatInfo`, `hasTag()` and `tagSnapshots()`; creation through `createTag()`; APE item operations through the typed APE API; and selective removal through `stripTag()`.
- `MPC::File::setProperties()` and `MPC::File::save()` remain the only common-property serialization path. TagLib updates an existing ID3v1 tag and APEv2 independently and adjusts the ID3v1 location when the APE block changes size. No custom parallel-tag serializer is added.
- TagLib documents ID3v2 as invalid for MPC and skips it during parser setup. The binding does not advertise ID3v2 for this format.

## Phase 4.14.3 — TrueAudio (TTA)

- `TtaAudioProperties` exposes `ttaVersion`, `bitsPerSample`, and `sampleFrames` from `TrueAudio::Properties`. The unsigned sample-frame value is widened to Kotlin `Long`; version-1 measurements are exposed only when TagLib parsed a complete header, and a zero sample-frame count is preserved for that parsed header.
- TagLib 2.3.2 reads the version digit from the stream header but only parses bit depth and sample frames for a complete version-1 header. The binding requires positive parsed channel count and sample rate before exposing those fields, while preserving a zero sample-frame count when the header is complete. Other positive version digits remain available through `ttaVersion`; the remaining TTA-specific fields are null. Common duration, bitrate, sample rate, and channels remain available from `TagSession.audioProperties`.
- `TagSession.ttaAudioProperties` returns a detached TTA snapshot for TrueAudio sessions and null for other formats or when the parser has no properties object. `TTA_AUDIO_PROPERTIES_READ` is advertised at format and session levels, including read-only sessions.
- Existing generic ID3v1/ID3v2 operations are reused: `availableTagTypes`, `presentTagTypes`, `strippableTagTypes`, `hasTag`, `tagSnapshots`, `createTag`, common/family-scoped property mutation, ID3v1 genre operations, ID3v2 frame snapshots/mutation, and selective `stripTag` all already dispatch through `TrueAudio::File` accessors. `TrueAudio::File::hasID3v1Tag()` and `hasID3v2Tag()` report physical source presence.
- Default save delegates to `TrueAudio::File::save()`, which updates or removes ID3v2 and ID3v1 independently. TagLib 2.3.2 has no `save(ID3v2::Version)` overload for TrueAudio; the explicit `save(Id3v2WriteVersion)` API is rejected for this format. No custom TTA tag serializer or stream-header writer is introduced.
- The binding does not expose TTA2 technical fields, TTA header mutation, or typed ID3v2 frame subclasses/semantic editing.

## Phase 4.14.4 — WavPack

- `WavPackAudioProperties` exposes the raw WavPack stream version, positive bit depth, lossless and DSD flags, and the unsigned `sampleFrames()` count widened to `Long`. A zero sample-frame count is preserved; TagLib can return zero when its final-index fallback cannot recover an unknown count. A false `isLossless` value does not distinguish hybrid encoding from other lossy modes.
- The native adapter publishes the snapshot only when the version is within TagLib 2.3.2's accepted range (`0x402` through `0x410`) and the parsed channel count is positive. TagLib assigns the raw version before validating that range, so checking for a positive value alone would be insufficient. Common duration, bitrate, sample rate, and channel count remain available through `audioProperties`.
- `WAVPACK_AUDIO_PROPERTIES_READ` is advertised at format and session levels, including read-only sessions.
- Existing `ID3V1` and `APE_V2` tag presence, creation, APE item operations, common/family-scoped mutation, and selective stripping are reused. TagLib's `WavPack::File::save()` writes the two metadata families separately and adjusts the ID3v1 offset when the APE block is inserted, resized, or removed.
- No WavPack block traversal, custom tag serializer, hybrid-mode discriminator, or DSD rate-shifter API is added.


## Phase 4.14.5 — Shorten

- `ShortenAudioProperties` exposes the parsed bitstream version (`shortenVersion`), raw file-type code (`fileType`), embedded-header bit depth (`bitsPerSample`), and unsigned `sampleFrames()` value widened to Kotlin `Long`. The version is accepted only in TagLib's supported range 1–3. Unknown file-type codes are retained as the raw integer returned by TagLib. An unsigned sample-frame value larger than JNI's signed `jlong` range maps to null; zero is preserved. Common duration, bitrate, sample rate, and channels remain available through `TagSession.audioProperties`.
- `TagSession.shortenAudioProperties` returns the detached snapshot for Shorten sessions and null for other formats or when TagLib has no properties object. `SHORTEN_AUDIO_PROPERTIES_READ` is advertised at both format and session levels, including read-only sessions.
- `availableTagTypes()` exposes `SHORTEN_TAG` because `Shorten::File::tag()` returns a non-null `Shorten::Tag` object. `tagSnapshots()` therefore returns an empty snapshot with `presentInSource = false`. The source `presentTagTypes` and `strippableTagTypes` remain empty: the upstream tag is a stub, not a persisted metadata family.
- The common `PropertyMap` read is empty. TagLib's stub getters return empty strings/zero, setters do nothing, `properties()` returns an empty map, and `setProperties()` returns all supplied values as unhandled. The public binding does not expose a writable Shorten tag surface.
- `hasWritableTagSession()` excludes Shorten so the non-null stub cannot cause `COMMON_TAG_WRITE` to appear at the session layer. Format capabilities also omit `COMMON_TAG_WRITE`. Common/family-scoped property mutation, unsupported-property removal, tag creation, strip, and save remain rejected; `Shorten::File::save()` always returns false.
- No custom Shorten metadata format, writer, strip implementation, parser, or TagLib source modification is introduced.


## Phase 4.15.2 — DSDIFF metadata and chunk inspection

- `DsdiffAudioProperties` exposes the public `DSDIFF::Properties::bitsPerSample()` and `sampleCount()` measurements. Invalid/non-positive bit depth and negative sample counts map to null; zero sample count is preserved. Common duration, bitrate, sample rate, and channel count remain in `AudioProperties`.
- `AudioTagType.DIIN` identifies the concrete DIIN metadata family. DSDIFF source presence is read through `DSDIFF::File::hasDIINTag()` and `hasID3v2Tag()`. Existing tag-family snapshots, creation, family-scoped `PropertyMap` mutation, generic ID3v2 structural/frame operations, and selective strip are routed through `DIINTag()`, `ID3v2Tag()`, and `strip(TagTypes)`.
- `DIIN::Tag` supports only `TITLE` and `ARTIST`. Its remaining standard getters return empty/zero values and unsupported setters do nothing. Its `setProperties()` accepts one value for each supported key; additional values and unsupported properties are returned as unhandled. `DSDIFF::File::setProperties()` writes the common property map to its ID3v2 tag, while explicit family-scoped writes can address DIIN. DIIN does not store artwork.
- Embedded artwork operations are intentionally scoped to the ID3v2 `APIC` frames. Existing ID3v2 frame operations are reused rather than creating a separate DSDIFF frame implementation. The explicit versioned save path uses `DSDIFF::File::save(DSDIFF::File::AllTags, TagLib::File::StripOthers, ID3v2::Version)` for ID3v2.3/2.4.
- `DsdiffChunkSnapshot` is a detached depth-first view of root chunks and immediate children in `PROP`, `DIIN`, and `DST`. `PROP`'s `SND ` marker is structural and is not represented as a child. `DsdiffChunkInfo` carries a snapshot-relative index, nullable parent index, four-character identifier, payload offset/size, observed padding, parser-known flag, and root-container flag. Unknown chunk IDs remain visible and their payloads are readable as opaque bytes.
- `TagSession.readDsdiffChunkData(index)` rescans the current chunk layout, then reads one payload. The operation is bounded by the session scan budget, `maxContainerDepth`, `maxContainerItemsPerLevel`, `maxTotalContainerItems`, `maxMetadataBytes`, `maxSingleReadBytes`, TagLib `ByteVector` size, and JNI array size. Snapshot indexes are Working-Copy-relative and must be refreshed after metadata mutations that can rewrite the chunk layout.
- TagLib 2.3.2 keeps `removeRootChunk`, `removeChildChunk`, `setRootChunkData`, and `setChildChunkData` private. The Android API therefore exposes read-only generic chunk traversal and payload reads; no arbitrary chunk creation, replacement, or removal is implemented. Family-level DIIN/ID3v2 stripping remains public through `DSDIFF::File::strip()`.
- TagLib's save implementation updates its own root/child structures and can consolidate duplicate ID3v2 chunks. No byte-exact whole-file preservation promise is made after a metadata rewrite.
- `DSDIFF_AUDIO_PROPERTIES_READ` and `CONTAINER_CHUNKS_READ` are advertised at format and session levels. Common metadata and embedded-picture operations follow the existing writable-Working-Copy capability rules. No generic container create/write/remove capability is advertised.


## Phase 4.16.1 — Matroska parser, file, and audio properties

- `AudioFormat.MATROSKA` and `MATROSKA_AUDIO_PROPERTIES_READ` are connected to the native `Format::MATROSKA` parser route. `Matroska::File::isSupported(IOStream*)` is used before construction; the format MIME is `application/x-matroska`.
- `OpenOptions.matroskaReadStyle` captures TagLib's `AudioProperties::ReadStyle`. `FAST` is the default because TagLib bounds its initial scan to 512 KiB; `AVERAGE` scans the Segment for properties and `ACCURATE` additionally validates SeekHead/Cues positions. The existing checked stream scan and single-read budgets remain active.
- `MatroskaAudioProperties` exposes detached `docType`, `docTypeVersion`, `codecName`, `segmentTitle`, and `bitsPerSample` fields from the public `Matroska::Properties` interface. Common duration, bitrate, sample rate, and channels remain available through `TagSession.audioProperties`. Empty strings and unavailable/non-positive numeric values map to null in Kotlin.
- `codecName()` is TagLib's CodecID string for the first audio track whose properties it recognizes; `bitsPerSample()` is the corresponding aggregate properties value. These are not a complete track list and are not exposed as per-track records.
- TagLib 2.3.2 keeps the `Segment`, `Info`, `TimestampScale`, and `Tracks` implementation structures behind private state. Its public `Matroska::File` API does not expose Segment/Info objects, a raw timestamp-scale getter, or track enumeration. No custom EBML parser or direct stream inspection is added in this phase.
- `MatroskaReadStyle` and `MatroskaWriteStyle` are public Kotlin enums. Phase 4.16.2 makes the selected `WriteStyle` effective only for a guarded changed copy. Unchanged copies retain a byte-preserving no-op save.
- Phase 4.16.2 adds `MatroskaSimpleTag` as a detached flat direct-child text/binary snapshot with target/language/default and raw UID metadata, plus add/replace/indexed-remove/clear methods. Common PropertyMap reads are enabled. Common/SimpleTag writes are advertised only for writable sources without a pre-existing Tags block or reported complex elements. TagLib's parser does not recursively expose nested SimpleTags and its renderer reconstructs Tags from the flat list, so existing Tags blocks are never modified.
- Phase 4.16.3 adds `MatroskaChapterEdition`, `MatroskaChapter`, and `MatroskaChapterDisplay`, together with ordered edition/chapter/display snapshots and guarded whole-collection replacement/removal. `CHAPTERS_READ` is available on Matroska sessions; `CHAPTERS_WRITE`, `CHAPTERS_CREATE`, and `CHAPTERS_REMOVE` are available only when the same no-pre-existing-unknown-complex-data gate is satisfied. TagLib's public chapter model does not represent nested ChapterAtom elements, chapter-track/segment references, or chapter processes, so sources with pre-existing Chapters remain read-only for mutation.
- Phase 4.16.4 exposes Matroska Attachments through metadata-only snapshots and bounded single-payload reads. Image MIME attachments are available through the read-only generic artwork adapter, while generic artwork mutation remains disabled. Existing Attachments elements remain read-only for attachment mutation because TagLib cannot guarantee preservation of arbitrary source children. Phase 4.16.5 adds read-only per-track, CuePoint, SeekHead, and bounded Segment EBML snapshots; it does not expose binary payloads or mutable EBML objects.


## Phase 4.16.3 — Matroska Chapters

- `MatroskaChapterEdition`, `MatroskaChapter`, and `MatroskaChapterDisplay` provide immutable detached snapshots of TagLib 2.3.2's direct chapter representation. `TagSession.matroskaChapterEditions()` preserves edition, chapter, and display order; `setMatroskaChapterEditions()` replaces the complete collection in the Working Copy and an empty list clears it.
- Chapter and edition UIDs preserve their raw unsigned 64-bit bit patterns through JNI and Kotlin `Long`. Start/end times remain nanoseconds. A zero end time maps to null; values outside Kotlin's non-negative signed `Long` range are rejected rather than truncated.
- `CHAPTERS_READ` is advertised for Matroska sessions. `CHAPTERS_WRITE`, `CHAPTERS_CREATE`, and `CHAPTERS_REMOVE` are added only when the session passes the complete-scan, no-pre-existing-Tags/complex-elements, writable-Working-Copy gate. This gate prevents TagLib's serializer from rewriting source Chapters that may contain unsupported nested ChapterAtom children or references and prevents eager loading of deferred attachment bytes.
- TagLib exposes direct Chapter editions/chapters/display strings but not nested ChapterAtom trees, ChapterTrack, ChapterSegmentUID, ChapterProcess, or arbitrary unknown EBML children. The binding does not claim recursive or lossless chapter-tree coverage.


## Phase 4.16.4 — Matroska Attachments

- `TagSession.matroskaAttachments()` returns ordered detached metadata for each `AttachedFile`: filename, MIME type, description, raw unsigned 64-bit UID bit pattern, and payload byte size. The snapshot never transports attachment bytes.
- `TagSession.readMatroskaAttachment(index)` reads only the selected payload. A configure-time, fail-closed patch to the pinned TagLib 2.3.2 Matroska `File` implementation exposes metadata from the deferred attachment records and reads one binary range while restoring the parser stream position. The public `File::attachments()` accessor is not used for metadata enumeration or extraction because it eagerly loads every deferred payload.
- `MatroskaAttachmentInput` defensively owns its input bytes. `addMatroskaAttachment`, `replaceMatroskaAttachment`, `removeMatroskaAttachment`, and `removeAllMatroskaAttachments` use TagLib's public `Attachments`/`AttachedFile` APIs only when the source passed the complete-scan, writable-Working-Copy gate and has no pre-existing Tags, Chapters, or Attachments structural elements—including empty elements—or other complex elements. Source attachments remain readable but are not rewritten, because the pinned serializer cannot preserve all unmodeled EBML children safely.
- Dedicated resource budgets constrain per-attachment bytes, attachment count, aggregate payload bytes, metadata text, and single JNI reads. Image MIME attachments are also visible through `TagSession.artwork()`/`getArtwork()`; artwork reads map `PictureType.OTHER` and no dimensions because those fields are not represented by Matroska Attachments. Generic `ArtworkInput` mutation remains disabled; use `MatroskaAttachmentInput` for image and non-image attachments.
- Attachment payloads are copied only for one requested extraction or explicit mutation input. Saving a changed eligible copy invokes TagLib serialization with session-created in-memory attachments; unchanged copies keep the byte-preserving no-op save path.


## Phase 4.16.5 — Matroska Tracks, Cues, SeekHead, and EBML inspection

- `TagSession.matroskaTracks()` returns ordered detached TrackEntry snapshots. `MatroskaTrack` exposes track number/UID/type, codec ID/name/language, enabled/default/forced flags, default duration, codec delay, seek pre-roll, audio frequencies/channels/bit depth, and video pixel/display dimensions and display unit where represented by the parser.
- `TagSession.matroskaCuePoints()` returns ordered CuePoint snapshots and their CueTrackPositions. Cue timestamps and durations remain in Segment ticks; the binding does not convert them to nanoseconds because the raw Segment `TimestampScale` is not part of the exposed public API. Cluster and relative positions remain byte offsets relative to Segment data. Optional block number, duration, codec-state position and reference times remain nullable/ordered.
- `TagSession.matroskaSeekHeadEntries()` returns the target element ID, Segment-relative byte position, and an optional checked absolute file offset. A failed/overflowing absolute-offset calculation remains null; the relative position is preserved.
- Unsigned EBML integers and UIDs are transported as their raw 64-bit bit patterns through JNI into Kotlin `Long`. When bit 63 is set, the Kotlin value is negative; callers must treat those fields as raw unsigned bit patterns rather than ordinary non-negative signed quantities.
- `TagSession.matroskaEbmlSnapshot()` returns a detached depth-first descriptor list for recognized Segment elements. Each descriptor records ID, absolute file offset, header/data/total sizes, depth, parent ID, payload kind, ID/size VINT widths, unknown-size state, and optional decoded unsigned/floating/string scalar. `payloadBytesExposed` is always false: binary and deferred-binary payloads are not copied into the snapshot, and no native EBML object escapes the session.
- The EBML descriptor traversal is capped at 50,000 elements and depth 64. Session container/text/metadata budgets are also checked before Kotlin exposure. `isComplete` is false when the source scan or bounded descriptor traversal is incomplete; consumers must not interpret a partial snapshot as the complete Segment tree.
- `MATROSKA_TRACKS_READ`, `MATROSKA_CUES_READ`, `MATROSKA_SEEK_HEAD_READ`, and `MATROSKA_EBML_ELEMENTS_READ` are read-only capabilities, advertised for Matroska. No track, cue, SeekHead, or generic EBML mutation API is introduced. These are detached inspection views built from a fail-closed, configure-time patch to TagLib 2.3.2 private parser implementation; the installed public headers do not expose these structures.
- Phase 4.16.6 completes bounded EBML payload inspection, but does not add arbitrary EBML editing or guarantee lossless rewriting of unknown or unparsed elements.


## Phase 4.16.6 — Matroska EBML safety

- `MatroskaEbmlElement` now records EBML ID/size VINT widths, unknown-size state, file-range metadata, and whether its binary payload is eligible for explicit bounded reading. `MatroskaEbmlPayload` provides detached typed views for Master, unsigned integer, floating-point, text, binary/deferred-binary, Void, and opaque elements. Unsigned scalar values preserve their raw 64-bit pattern.
- `TagSession.readMatroskaEbmlBinaryElement(index)` reads only a selected BinaryElement or DeferredBinaryElement identified by the current EBML snapshot. Matroska attached-file data remains on the dedicated attachment API. Payload bytes are not retained by structural snapshots and are returned only through this separate call.
- `ResourceLimits` adds independent per-element and cumulative EBML binary-read budgets. SAFE_DEFAULTS uses a 4 MiB per-element and 16 MiB per-session ceiling; RELAXED uses 32 MiB and 64 MiB. The per-element limit cannot exceed `maxSingleReadBytes`, and native code enforces a 32 MiB absolute element cap and 64 MiB cumulative cap.
- The configure-time TagLib 2.3.2 safety patch validates truncated/oversized VINTs, element header/data ranges, integer/float widths, eager binary and text allocations, unknown-sized element types, nested Master ranges, malformed children, total-size overflow, Segment scan ranges, and SeekHead offsets. Unknown-size values are accepted only for recognized MasterElement types.
- EBML descriptors are checked for valid VINT widths, exact header/data/total-size relationships, depth, per-depth node count, total node count, and source-file bounds before JNI/Kotlin exposure. The traversal is capped at 50,000 nodes and depth 64 by the TagLib-side snapshot patch; caller-configured container budgets may be stricter.
- Binary payload reads restore the parser stream position and count against cumulative session bytes. `MkAttachedFileData` (`0x465C`) is excluded from the generic EBML reader to avoid bypassing attachment-specific count and byte budgets.
- Void and unknown element types remain detached opaque descriptors. Their source ranges are not rewritten, and the public API exposes no arbitrary EBML mutation operation. Existing TagLib-controlled metadata mutations remain gated to safe Working Copies; the binding does not claim lossless rewriting of unknown or unparsed EBML elements.
- `MATROSKA_EBML_ELEMENTS_READ` and `MATROSKA_EBML_BINARY_READ` are read-only capabilities. No raw native `Element`, `MasterElement`, or stream pointer escapes the native session.

## Phase 4.17.1 — Complete common AudioProperties

- `AudioProperties` retains its existing nullable `durationMillis`, `durationSeconds`, `bitrateKbps`, `sampleRateHz`, and `channels` properties and adds the explicit `lengthInMilliseconds` and `lengthInSeconds` names corresponding to TagLib's non-deprecated getters. The seconds view uses the same whole-second truncation as TagLib 2.3.2, including the TrueAudio and DSDIFF overrides.
- The deprecated `AudioProperties::length()` alias is deliberately not mirrored. The common snapshot remains detached and does not imply that measurements are recomputed after tag edits.
- Unknown values use a negative JNI sentinel only when a concrete TagLib format does not implement the corresponding getter: MOD duration; IT/S3M/XM duration, bitrate, and sample rate. The Kotlin boundary maps negative values to null and preserves zero from implemented getters. Some concrete getters also use zero when a measurement is not populated, so TagLib cannot always distinguish an unknown result from a genuine zero; the binding does not invent a distinction the upstream API does not provide.
- `OpenOptions.audioPropertiesReadStyle` selects TagLib `Fast`, `Average`, or `Accurate` for stream parser constructors that accept the common `AudioProperties::ReadStyle`. The default remains `Average`, matching the previous constructor defaults. Several TagLib 2.3.2 stream implementations explicitly ignore the parameter; the option is a request, not an accuracy guarantee.
- Matroska keeps its existing independent `matroskaReadStyle`, because it also controls bounded Segment scanning and mutation eligibility. The generic style is stored with the session and reused when reopening a saved Working Copy for validation.
- Format-specific data such as sample width/count, codec details, version/layer, and channel mode remain in the pre-existing detached per-format models and their `TagSession` accessors. They are not fabricated or flattened into `AudioProperties`; their model audit remains the separate 4.17.2 scope.


## Phase 4.17.5 — FileRef and generic detection

- `TagLib.open(File)`, `TagLib.open(String)`, and `TagLib.open(Context, Uri)` are the Android generic open/detection operation. They resolve sources through `FileSourceResolver`, then use the binding-owned native parser dispatcher; `TagSession.formatInfo` reports the content-detected format. The dispatcher checks bounded content signatures and validates the selected parser rather than trusting an extension.
- `TagLib.open(ParcelFileDescriptor)` adds descriptor-backed source support. `FileSourceResolver.duplicate()` duplicates the caller's descriptor before the session is created. The caller retains ownership of the original; `TagSession` owns and closes the duplicate. The native `CheckedFdIOStream` uses positional I/O and enforces the existing source-size, scan, and single-read budgets.
- A descriptor-backed session is read-only because it has no `Context`, destination identity, or publication target. The native backend requires a regular, seekable file. Pipes, sockets, non-seekable streams, `InputStream`, and offset-based `AssetFileDescriptor` views are not exposed.
- `FileRef` is not surfaced as a live Kotlin object: `TagSession` provides its generic metadata and audio-property role while preserving native object lifetimes inside the session. The pointer-returning `FileRef::tag()`, `file()`, and `audioProperties()` APIs are not transported through JNI.
- `FileTypeResolver` and `StreamTypeResolver` remain internal. Their TagLib 2.3.2 registry is process-global, unsynchronized, and stores caller-owned resolver pointers without taking ownership. The binding does not expose a registration API or install Android callbacks into that global registry.
- No native filesystem-path opening API, user `InputStream` API, TagLib global resolver registration, Java/JNI contract change, or TagLib source patch is introduced.
