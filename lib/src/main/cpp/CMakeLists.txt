cmake_minimum_required(VERSION 3.22.1)

project(taglib_android_native LANGUAGES C CXX)

include(FetchContent)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Android uses 64-bit file offsets across all supported ABIs.
add_compile_definitions(_FILE_OFFSET_BITS=64)

# Build TagLib as a static dependency inside the Android JNI shared library.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_BINDINGS OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)

# Keep the format families enabled by the project architecture.
set(WITH_APE ON CACHE BOOL "" FORCE)
set(WITH_ASF ON CACHE BOOL "" FORCE)
set(WITH_DSF ON CACHE BOOL "" FORCE)
set(WITH_MATROSKA ON CACHE BOOL "" FORCE)
set(WITH_MOD ON CACHE BOOL "" FORCE)
set(WITH_MP4 ON CACHE BOOL "" FORCE)
set(WITH_RIFF ON CACHE BOOL "" FORCE)
set(WITH_SHORTEN ON CACHE BOOL "" FORCE)
set(WITH_TRUEAUDIO ON CACHE BOOL "" FORCE)
set(WITH_VORBIS ON CACHE BOOL "" FORCE)
set(WITH_ZLIB ON CACHE BOOL "" FORCE)

FetchContent_Declare(
        taglib
        GIT_REPOSITORY https://github.com/taglib/taglib.git
        GIT_TAG deadc2990767dfbda0701e0ab35fdeea653db08f
        GIT_PROGRESS TRUE
)

FetchContent_MakeAvailable(taglib)

# Apply the narrow ID3v2 decompression hardening patch against the pinned
# TagLib 2.3.2 source. The patch script fails closed if upstream code differs.
include("${CMAKE_CURRENT_LIST_DIR}/apply_taglib_compression_patch.cmake")

# Apply the session-scoped container structure budget patches against the same
# pinned TagLib 2.3.2 source. The script fails closed if upstream code differs.
include("${CMAKE_CURRENT_LIST_DIR}/apply_taglib_container_patch.cmake")

# Apply the Ogg page traversal budget patch against the same pinned TagLib
# 2.3.2 source. The script fails closed if upstream code differs.
include("${CMAKE_CURRENT_LIST_DIR}/apply_taglib_scan_patch.cmake")

# Add metadata-only enumeration and bounded single-attachment reads to the pinned Matroska parser.
include("${CMAKE_CURRENT_LIST_DIR}/apply_taglib_matroska_attachment_patch.cmake")

# Add bounded, detached Matroska track/cue/SeekHead/EBML inspection snapshots.
include("${CMAKE_CURRENT_LIST_DIR}/apply_taglib_matroska_inspection_patch.cmake")

# Harden the pinned EBML parser and add separately budgeted single-binary reads.
include("${CMAKE_CURRENT_LIST_DIR}/apply_taglib_matroska_ebml_safety_patch.cmake")

# Compile the session-scoped decompression budget into TagLib so its ID3v2
# frame parser can enforce limits before allocating expanded frame data.
target_sources(
        tag
        PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/common/taglib_android_compression_budget.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/common/taglib_android_container_budget.cpp"
)
target_include_directories(
        tag
        PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}"
        "${CMAKE_CURRENT_LIST_DIR}/common"
)

add_library(
        taglib_android
        SHARED
        common/checked_fd_io_stream.cpp
        common/jni_helpers.cpp
        common/native_failure.cpp
        native_bridge.cpp
        session/native_session.cpp
        session/parser_factory.cpp
        session/session_handle.cpp
        transport/complex_property.cpp
        transport/complex_property_input.cpp
        transport/jni_dto_builders.cpp
        operations/complex_property_operations.cpp
        operations/read_operations.cpp
        operations/save_operations.cpp
        operations/tag_operations.cpp
        operations/write_operations.cpp
        operations/publish_operations.cpp
        operations/ape_item_operations.cpp
        operations/ape_file_operations.cpp
        operations/asf_attribute_operations.cpp
        operations/asf_properties_operations.cpp
        operations/aiff_properties_operations.cpp
        operations/wav_properties_operations.cpp
        operations/dsdiff_properties_operations.cpp
        operations/dsdiff_chunk_operations.cpp
        operations/dsf_properties_operations.cpp
        operations/mpc_properties_operations.cpp
        operations/tta_properties_operations.cpp
        operations/wavpack_properties_operations.cpp
        operations/shorten_properties_operations.cpp
        operations/tracker_properties_operations.cpp
        operations/matroska_properties_operations.cpp
        operations/matroska_tag_operations.cpp
        operations/matroska_chapter_operations.cpp
        operations/matroska_attachment_operations.cpp
        operations/matroska_inspection_operations.cpp
        operations/wav_info_operations.cpp
        operations/wav_broadcast_operations.cpp
        operations/riff_chunk_operations.cpp
        operations/mp4_item_operations.cpp
        operations/mp4_chapter_operations.cpp
        operations/mp4_atom_operations.cpp
        operations/mp4_properties_operations.cpp
        formats/ape/ape_items.cpp
        formats/asf/asf_attributes.cpp
        formats/wav/wav_info_fields.cpp
        formats/mp4/mp4_item_factory.cpp
        formats/mp4/mp4_items.cpp
        formats/mp4/mp4_chapters.cpp
        formats/mp4/mp4_atoms.cpp
        formats/id3/id3v1.cpp
        formats/id3/id3v2_tag.cpp
        formats/id3/id3v2_frames.cpp
        formats/flac/flac_file.cpp
        formats/ogg/ogg_codecs.cpp
        formats/ogg/ogg_pages.cpp
        formats/mpeg/mpeg_file.cpp
        formats/tag_registry.cpp
        jni/backend_jni.cpp
        jni/session_jni.cpp
        jni/audio_properties_jni.cpp
        jni/ogg_flac_jni.cpp
        jni/tag_jni.cpp
        jni/id3_jni.cpp
        jni/artwork_jni.cpp
        jni/property_jni.cpp
        jni/publish_jni.cpp
        jni/flac_picture_jni.cpp
        jni/ape_items_jni.cpp
        jni/ape_file_jni.cpp
        jni/asf_attributes_jni.cpp
        jni/asf_properties_jni.cpp
        jni/aiff_properties_jni.cpp
        jni/wav_properties_jni.cpp
        jni/dsdiff_properties_jni.cpp
        jni/dsdiff_chunk_jni.cpp
        jni/dsf_properties_jni.cpp
        jni/mpc_properties_jni.cpp
        jni/tta_properties_jni.cpp
        jni/wavpack_properties_jni.cpp
        jni/shorten_properties_jni.cpp
        jni/tracker_properties_jni.cpp
        jni/matroska_properties_jni.cpp
        jni/matroska_tags_jni.cpp
        jni/matroska_chapters_jni.cpp
        jni/matroska_attachments_jni.cpp
        jni/matroska_inspection_jni.cpp
        jni/wav_info_jni.cpp
        jni/wav_broadcast_jni.cpp
        jni/riff_chunk_jni.cpp
        jni/mp4_items_jni.cpp
        jni/mp4_chapters_jni.cpp
        jni/mp4_atoms_jni.cpp
        jni/mp4_properties_jni.cpp
)

# TagLib headers include sibling headers by short names (for example
# "oggfile.h" and "id3v2.h"), so expose its source header directories to
# this target without modifying the upstream source tree.
file(GLOB_RECURSE TAGLIB_INCLUDE_ENTRIES LIST_DIRECTORIES true
        "${taglib_SOURCE_DIR}/taglib/*")
set(TAGLIB_INCLUDE_DIRECTORIES
        "${taglib_SOURCE_DIR}/taglib"
        "${taglib_SOURCE_DIR}/taglib/toolkit"
        "${taglib_BINARY_DIR}"
        "${taglib_BINARY_DIR}/taglib"
)
foreach(TAGLIB_INCLUDE_ENTRY IN LISTS TAGLIB_INCLUDE_ENTRIES)
    if(IS_DIRECTORY "${TAGLIB_INCLUDE_ENTRY}")
        list(APPEND TAGLIB_INCLUDE_DIRECTORIES "${TAGLIB_INCLUDE_ENTRY}")
    endif()
endforeach()

target_include_directories(
        taglib_android
        PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}"
        "${CMAKE_CURRENT_LIST_DIR}/common"
        ${TAGLIB_INCLUDE_DIRECTORIES}
)

target_compile_features(taglib_android PRIVATE cxx_std_17)

target_compile_options(
        taglib_android
        PRIVATE
        -fexceptions
        -Wall
        -Wextra
        -Werror=return-type
)

target_compile_options(tag PRIVATE -fexceptions)

target_link_libraries(
        taglib_android
        PRIVATE
        tag
)

# Force ELF PT_LOAD alignment for every supported Android ABI.
# 64-bit ABIs must support 16 KiB page-size devices; 32-bit ABIs remain 4 KiB.
if(ANDROID_ABI STREQUAL "arm64-v8a" OR ANDROID_ABI STREQUAL "x86_64")
    set(TAGLIB_ANDROID_MAX_PAGE_SIZE 16384)
elseif(ANDROID_ABI STREQUAL "armeabi-v7a" OR ANDROID_ABI STREQUAL "x86")
    set(TAGLIB_ANDROID_MAX_PAGE_SIZE 4096)
else()
    message(FATAL_ERROR "Unsupported Android ABI: ${ANDROID_ABI}")
endif()

target_link_options(
        taglib_android
        PRIVATE
        "-Wl,-z,max-page-size=${TAGLIB_ANDROID_MAX_PAGE_SIZE}"
)

set_target_properties(
        taglib_android
        PROPERTIES
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN YES
)
