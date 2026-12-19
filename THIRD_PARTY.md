# Third-Party Components

## TagLib

- **Component:** TagLib
- **Version:** 2.3.2
- **Official repository:** https://github.com/taglib/taglib
- **Pinned source revision:** `v2.3.2`
- **License options declared upstream:** Mozilla Public License 1.1 (MPL-1.1) or GNU Lesser General Public License 2.1 (LGPL-2.1-only).
- **License selected by this project:** MPL-1.1.
- **Integration:** CMake retrieves the unmodified upstream `v2.3.2` source and builds it as a static dependency of the `taglib_android` JNI shared library.
- **Modifications to upstream TagLib:** None are made by this integration.
- **License text:** The upstream source archive contains `COPYING.MPL`.
- **Source availability:** The exact upstream source revision is available at https://github.com/taglib/taglib/tree/v2.3.2. Binary distributions must include a conspicuous notice identifying TagLib, its MPL-1.1 licensing, and the source location.

TagLib is not covered by this project's Apache-2.0 `LICENSE`. The Apache-2.0 license applies to the project's own code only. Recipients must retain the rights and notices applicable to TagLib under MPL-1.1.

Before publishing binary artifacts, verify that the release package and its accompanying documentation expose the TagLib notice and source location required for the executable distribution.
