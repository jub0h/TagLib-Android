cmake_minimum_required(VERSION 3.22.1)

project(taglib_android_native_tests LANGUAGES C CXX)

include(FetchContent)
include(CTest)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(TAGLIB_ANDROID_ENABLE_SANITIZERS "Build native regression tests with ASan and UBSan" OFF)
option(TAGLIB_ANDROID_BUILD_FUZZERS "Build libFuzzer parser targets (Clang only)" OFF)

if(TAGLIB_ANDROID_ENABLE_SANITIZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        message(FATAL_ERROR "ASan/UBSan require Clang or GCC")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

if(TAGLIB_ANDROID_BUILD_FUZZERS AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "libFuzzer targets require Clang")
endif()

if(TAGLIB_ANDROID_BUILD_FUZZERS)
    add_compile_options(-fsanitize=fuzzer-no-link -fno-omit-frame-pointer)
endif()

add_compile_definitions(_FILE_OFFSET_BITS=64)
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
        GIT_TAG v2.3.2
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(taglib)

include("${CMAKE_CURRENT_LIST_DIR}/../../lib/src/main/cpp/apply_taglib_compression_patch.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../lib/src/main/cpp/apply_taglib_container_patch.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../lib/src/main/cpp/apply_taglib_scan_patch.cmake")

target_sources(tag PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/../../lib/src/main/cpp/taglib_android_compression_budget.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../lib/src/main/cpp/taglib_android_container_budget.cpp")
target_include_directories(tag PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../lib/src/main/cpp")
target_compile_options(tag PRIVATE -fexceptions)

file(GLOB_RECURSE TAGLIB_INCLUDE_ENTRIES LIST_DIRECTORIES true "${taglib_SOURCE_DIR}/taglib/*")
set(TAGLIB_INCLUDE_DIRECTORIES
        "${taglib_SOURCE_DIR}/taglib"
        "${taglib_SOURCE_DIR}/taglib/toolkit"
        "${taglib_BINARY_DIR}"
        "${taglib_BINARY_DIR}/taglib")
foreach(TAGLIB_INCLUDE_ENTRY IN LISTS TAGLIB_INCLUDE_ENTRIES)
    if(IS_DIRECTORY "${TAGLIB_INCLUDE_ENTRY}")
        list(APPEND TAGLIB_INCLUDE_DIRECTORIES "${TAGLIB_INCLUDE_ENTRY}")
    endif()
endforeach()

add_library(taglib_android_test_support STATIC
        "${CMAKE_CURRENT_LIST_DIR}/../../lib/src/main/cpp/checked_fd_io_stream.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/parser_test_support.cpp")
target_include_directories(taglib_android_test_support PUBLIC
        "${CMAKE_CURRENT_LIST_DIR}"
        "${CMAKE_CURRENT_LIST_DIR}/../../lib/src/main/cpp"
        ${TAGLIB_INCLUDE_DIRECTORIES})
target_compile_options(taglib_android_test_support PRIVATE -Wall -Wextra -Werror=return-type -fexceptions)
target_link_libraries(taglib_android_test_support PUBLIC tag)

find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_executable(taglib_android_regression regression_main.cpp)
target_link_libraries(taglib_android_regression PRIVATE taglib_android_test_support)
target_compile_options(taglib_android_regression PRIVATE -Wall -Wextra -Werror=return-type)

set(GENERATED_CORPUS_DIR "${CMAKE_CURRENT_BINARY_DIR}/corpus")
add_test(NAME generate_adversarial_corpus
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/generate_corpus.py" "${GENERATED_CORPUS_DIR}")
set_tests_properties(generate_adversarial_corpus PROPERTIES FIXTURES_SETUP adversarial_corpus)
add_test(NAME native_adversarial_regression
        COMMAND taglib_android_regression "${GENERATED_CORPUS_DIR}")
set_tests_properties(native_adversarial_regression PROPERTIES FIXTURES_REQUIRED adversarial_corpus TIMEOUT 30)

if(TAGLIB_ANDROID_BUILD_FUZZERS)
    foreach(FUZZ_FORMAT IN ITEMS id3 flac ogg mp4 ape)
        add_executable(taglib_${FUZZ_FORMAT}_fuzzer fuzz/parser_fuzzer.cpp)
        target_compile_definitions(taglib_${FUZZ_FORMAT}_fuzzer PRIVATE TAGLIB_FUZZ_FORMAT_${FUZZ_FORMAT}=1)
        target_compile_options(taglib_${FUZZ_FORMAT}_fuzzer PRIVATE -fsanitize=fuzzer -fno-omit-frame-pointer)
        target_link_options(taglib_${FUZZ_FORMAT}_fuzzer PRIVATE -fsanitize=fuzzer)
        target_link_libraries(taglib_${FUZZ_FORMAT}_fuzzer PRIVATE taglib_android_test_support)
    endforeach()
    add_executable(taglib_stream_fault_fuzzer fuzz/stream_fault_fuzzer.cpp)
    target_compile_options(taglib_stream_fault_fuzzer PRIVATE -fsanitize=fuzzer -fno-omit-frame-pointer)
    target_link_options(taglib_stream_fault_fuzzer PRIVATE -fsanitize=fuzzer)
    target_link_libraries(taglib_stream_fault_fuzzer PRIVATE taglib_android_test_support)
endif()
