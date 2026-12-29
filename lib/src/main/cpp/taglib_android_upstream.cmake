# Shared TagLib 2.3.2 configuration for production and native test builds.
# Keep the source revision, format options, and fail-closed patches in one place.

include(FetchContent)

set(TAGLIB_ANDROID_TAGLIB_SOURCE_REVISION
        "deadc2990767dfbda0701e0ab35fdeea653db08f")

message(STATUS "Using TagLib source revision ${TAGLIB_ANDROID_TAGLIB_SOURCE_REVISION}")

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_BINDINGS OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)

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
        GIT_TAG "${TAGLIB_ANDROID_TAGLIB_SOURCE_REVISION}"
        GIT_PROGRESS TRUE
)

FetchContent_MakeAvailable(taglib)

# These patches are intentionally applied in the same order as the Android
# production build. Each patch verifies its expected upstream source and fails
# closed when the pinned TagLib source no longer matches.
include("${CMAKE_CURRENT_LIST_DIR}/apply_taglib_compression_patch.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/apply_taglib_tagutils_patch.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/apply_taglib_container_patch.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/apply_taglib_scan_patch.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/apply_taglib_matroska_attachment_patch.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/apply_taglib_matroska_inspection_patch.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/apply_taglib_matroska_ebml_safety_patch.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/apply_taglib_propertymap_preservation_patch.cmake")

# Compile the same session-scoped budgets into TagLib for both build graphs.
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
target_compile_options(tag PRIVATE -fexceptions)

# Export one canonical include-directory list to the production JNI target and
# the host parser test support target.
file(GLOB_RECURSE TAGLIB_ANDROID_TAGLIB_INCLUDE_ENTRIES LIST_DIRECTORIES true
        "${taglib_SOURCE_DIR}/taglib/*")
set(TAGLIB_ANDROID_TAGLIB_INCLUDE_DIRECTORIES
        "${taglib_SOURCE_DIR}/taglib"
        "${taglib_SOURCE_DIR}/taglib/toolkit"
        "${taglib_BINARY_DIR}"
        "${taglib_BINARY_DIR}/taglib"
)
foreach(TAGLIB_ANDROID_TAGLIB_INCLUDE_ENTRY IN LISTS TAGLIB_ANDROID_TAGLIB_INCLUDE_ENTRIES)
    if(IS_DIRECTORY "${TAGLIB_ANDROID_TAGLIB_INCLUDE_ENTRY}")
        list(APPEND TAGLIB_ANDROID_TAGLIB_INCLUDE_DIRECTORIES
                "${TAGLIB_ANDROID_TAGLIB_INCLUDE_ENTRY}")
    endif()
endforeach()
list(REMOVE_DUPLICATES TAGLIB_ANDROID_TAGLIB_INCLUDE_DIRECTORIES)
