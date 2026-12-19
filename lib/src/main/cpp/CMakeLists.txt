cmake_minimum_required(VERSION 3.22.1)

project(taglib_android_native LANGUAGES C CXX)

include(FetchContent)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Android uses 64-bit file offsets on both supported ABIs.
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
        GIT_TAG v2.3.2
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
)

FetchContent_MakeAvailable(taglib)

add_library(
        taglib_android
        SHARED
        checked_fd_io_stream.cpp
        native_bridge.cpp
)

target_include_directories(
        taglib_android
        PRIVATE
        "${taglib_SOURCE_DIR}/taglib"
        "${taglib_SOURCE_DIR}/taglib/toolkit"
)

target_compile_features(taglib_android PRIVATE cxx_std_17)

target_compile_options(
        taglib_android
        PRIVATE
        -Wall
        -Wextra
        -Werror=return-type
)

target_link_libraries(
        taglib_android
        PRIVATE
        tag
)

set_target_properties(
        taglib_android
        PROPERTIES
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN YES
)
