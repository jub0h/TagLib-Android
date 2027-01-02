# Third-Party Components

## TagLib

- **Component:** TagLib
- **Version:** 2.3.2
- **Official repository:** https://github.com/taglib/taglib
- **Pinned source revision:** `deadc2990767dfbda0701e0ab35fdeea653db08f` (`v2.3.2`)
- **License options declared upstream:** Mozilla Public License 1.1 (MPL-1.1) or GNU Lesser General Public License 2.1 (LGPL-2.1-only).
- **License selected by this project:** MPL-1.1.
- **Integration:** CMake retrieves the pinned upstream source and builds it as a static dependency of the `taglib_android` JNI shared library.

### Upstream modifications

The production build applies eight narrow, fail-closed source patches to the pinned TagLib tree. Each patch validates its expected source context and stops configuration if the upstream source does not match. The patch definitions are kept in this repository so the modifications can be reconstructed and reviewed.

1. **ID3v2 decompression budget** (`apply_taglib_compression_patch.cmake`): bounds decompression of compressed ID3v2 frames in `taglib/mpeg/id3v2/id3v2frame.cpp`.
2. **Short-file ID3v1 guard** (`apply_taglib_tagutils_patch.cmake`): guards TagLib's backward seek in `taglib/tagutils.cpp` for short inputs.
3. **Container traversal budget** (`apply_taglib_container_patch.cmake`): bounds container/item traversal in `taglib/ape/apetag.cpp`, `taglib/asf/asffile.cpp`, `taglib/flac/flacfile.cpp`, `taglib/mp4/mp4atom.cpp`, `taglib/mpeg/id3v2/id3v2tag.cpp`, `taglib/ogg/xiphcomment.cpp`, and `taglib/riff/rifffile.cpp`.
4. **Ogg page traversal budget** (`apply_taglib_scan_patch.cmake`): bounds indexed-page traversal in `taglib/ogg/oggfile.cpp`.
5. **Matroska attachment inspection bounds** (`apply_taglib_matroska_attachment_patch.cmake`): bounds attachment inspection in `taglib/matroska/matroskafile.cpp` and `taglib/matroska/matroskafile.h`.
6. **Matroska structure inspection** (`apply_taglib_matroska_inspection_patch.cmake`): adds bounded track/cue/SeekHead/EBML inspection support in `taglib/matroska/ebml/ebmlelement.cpp`, `taglib/matroska/ebml/ebmlelement.h`, `taglib/matroska/ebml/ebmlmksegment.cpp`, `taglib/matroska/ebml/ebmlmksegment.h`, `taglib/matroska/matroskafile.cpp`, and `taglib/matroska/matroskafile.h`.
7. **Matroska EBML safety and binary-read budgeting** (`apply_taglib_matroska_ebml_safety_patch.cmake`): hardens EBML element parsing and separately budgets binary reads in `taglib/matroska/ebml/ebmlbinaryelement.cpp`, `ebmldeferredbinaryelement.cpp`, `ebmlelement.cpp`, `ebmlelement.h`, `ebmlfloatelement.cpp`, `ebmlmasterelement.cpp`, `ebmlmksegment.cpp`, `ebmlstringelement.cpp`, `ebmluintelement.cpp`, `ebmlutils.cpp`, `taglib/matroska/matroskafile.cpp`, and `taglib/matroska/matroskafile.h`.
8. **PropertyMap empty-value preservation** (`apply_taglib_propertymap_preservation_patch.cmake`): changes `PropertyMap::removeEmpty()` behavior in `taglib/toolkit/tpropertymap.cpp` so unsupported metadata entries are not silently discarded by the binding's preservation flow.

The exact upstream source revision and the same ordered patch set are shared by the Android production build and native host test build through `lib/src/main/cpp/taglib_android_upstream.cmake`. The patch source files are the authoritative record of the source transformations.

### Binary distribution notices

The Android AAR includes both `assets/third_party/taglib-notice.txt` and the complete upstream `COPYING.MPL` text at `assets/third_party/COPYING.MPL`. The release AAR verifier fails if either file is absent or if the notice no longer identifies the pinned TagLib version, source, and MPL-1.1 license.

TagLib is not covered by this project's Apache-2.0 `LICENSE`. Apache-2.0 applies to TagLib-Android's own code only. Recipients must retain the notices and rights applicable to TagLib under MPL-1.1.
