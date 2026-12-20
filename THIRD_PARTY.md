# Third-Party Components

## TagLib

- **Component:** TagLib
- **Version:** 2.3.2
- **Official repository:** https://github.com/taglib/taglib
- **Pinned source revision:** `v2.3.2`
- **License options declared upstream:** Mozilla Public License 1.1 (MPL-1.1) or GNU Lesser General Public License 2.1 (LGPL-2.1-only).
- **License selected by this project:** MPL-1.1.
- **Integration:** CMake retrieves the upstream `v2.3.2` source and builds it as a static dependency of the `taglib_android` JNI shared library.
- **Modifications to upstream TagLib:** This integration applies three narrow, fail-closed source patches to the pinned TagLib 2.3.2 tree at build time: (1) bounded ID3v2 compressed-frame decompression (`taglib/mpeg/id3v2/id3v2frame.cpp`), (2) session-scoped container structure budgets (`taglib/mp4/mp4atom.cpp`, `taglib/flac/flacfile.cpp`, `taglib/riff/rifffile.cpp`, `taglib/asf/asffile.cpp`, `taglib/mpeg/id3v2/id3v2tag.cpp`, `taglib/ape/apetag.cpp`, `taglib/ogg/xiphcomment.cpp`), and (3) the Ogg indexed-page traversal budget (`taglib/ogg/oggfile.cpp`). The complete before/after source blocks are published in this repository under `lib/src/main/cpp/apply_taglib_compression_patch.cmake`, `lib/src/main/cpp/apply_taglib_container_patch.cmake`, and `lib/src/main/cpp/apply_taglib_scan_patch.cmake`, so the modified TagLib files are reconstructible and made available under MPL 1.1 as required.
- **License text:** The upstream source archive contains `COPYING.MPL`.
- **Source availability:** The exact upstream source revision is available at https://github.com/taglib/taglib/tree/v2.3.2. Binary distributions must include a conspicuous notice identifying TagLib, its MPL-1.1 licensing, and the source location.

TagLib is not covered by this project's Apache-2.0 `LICENSE`. The Apache-2.0 license applies to the project's own code only. Recipients must retain the rights and notices applicable to TagLib under MPL-1.1.

Before publishing binary artifacts, verify that the release package and its accompanying documentation expose the TagLib notice and source location required for the executable distribution.
