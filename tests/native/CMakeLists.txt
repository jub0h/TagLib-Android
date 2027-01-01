cmake_minimum_required(VERSION 3.22.1)

project(taglib_android_native_tests LANGUAGES C CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(TAGLIB_ANDROID_ENABLE_SANITIZERS "Build native tests and fuzz targets with ASan and UBSan" OFF)
option(TAGLIB_ANDROID_BUILD_FUZZERS "Build libFuzzer parser and API-sequence targets (Clang only)" OFF)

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

# Consume the same TagLib revision, format configuration and eight fail-closed
# source patches as the Android production target.
include("${CMAKE_CURRENT_LIST_DIR}/../../lib/src/main/cpp/taglib_android_upstream.cmake")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/taglib-test-data-dir.txt"
        "${taglib_SOURCE_DIR}/tests/data\n")

# The shared helper disables TagLib's BUILD_TESTING option. Enable this
# top-level project's CTest registration independently and on every configure.
enable_testing()

find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_library(taglib_android_test_support STATIC
        "${CMAKE_CURRENT_LIST_DIR}/../../lib/src/main/cpp/common/checked_fd_io_stream.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/parser_test_support.cpp")
target_include_directories(taglib_android_test_support PUBLIC
        "${CMAKE_CURRENT_LIST_DIR}"
        "${CMAKE_CURRENT_LIST_DIR}/../../lib/src/main/cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../../lib/src/main/cpp/common"
        ${TAGLIB_ANDROID_TAGLIB_INCLUDE_DIRECTORIES})
target_compile_options(taglib_android_test_support PRIVATE -Wall -Wextra -Werror=return-type -fexceptions)
target_link_libraries(taglib_android_test_support PUBLIC tag)

add_executable(taglib_android_regression regression_main.cpp)
target_link_libraries(taglib_android_regression PRIVATE taglib_android_test_support)
target_compile_options(taglib_android_regression PRIVATE -Wall -Wextra -Werror=return-type)

set(GENERATED_CORPUS_DIR "${CMAKE_CURRENT_BINARY_DIR}/corpus")
add_test(NAME generate_adversarial_corpus
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/generate_corpus.py"
        "${GENERATED_CORPUS_DIR}" "${taglib_SOURCE_DIR}/tests/data")
set_tests_properties(generate_adversarial_corpus PROPERTIES FIXTURES_SETUP adversarial_corpus)
add_test(NAME native_adversarial_regression
        COMMAND taglib_android_regression "${GENERATED_CORPUS_DIR}")
set_tests_properties(native_adversarial_regression PROPERTIES FIXTURES_REQUIRED adversarial_corpus TIMEOUT 180)

add_executable(taglib_android_format_matrix format_matrix_main.cpp)
target_include_directories(taglib_android_format_matrix PRIVATE
        ${TAGLIB_ANDROID_TAGLIB_INCLUDE_DIRECTORIES})
target_link_libraries(taglib_android_format_matrix PRIVATE tag)
target_compile_options(taglib_android_format_matrix PRIVATE -Wall -Wextra -Werror=return-type)

add_test(NAME native_format_matrix
        COMMAND taglib_android_format_matrix
        "${taglib_SOURCE_DIR}/tests/data"
        "${CMAKE_CURRENT_BINARY_DIR}/format-matrix")
set_tests_properties(native_format_matrix PROPERTIES TIMEOUT 120)

add_executable(taglib_android_complex_structures complex_structures_main.cpp)
target_include_directories(taglib_android_complex_structures PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/../../lib/src/main/cpp"
        ${TAGLIB_ANDROID_TAGLIB_INCLUDE_DIRECTORIES})
target_link_libraries(taglib_android_complex_structures PRIVATE tag)
target_compile_options(taglib_android_complex_structures PRIVATE
        -Wall -Wextra -Werror=return-type)

add_test(NAME native_complex_structures
        COMMAND taglib_android_complex_structures
        "${taglib_SOURCE_DIR}/tests/data"
        "${CMAKE_CURRENT_BINARY_DIR}/complex-structures")
set_tests_properties(native_complex_structures PROPERTIES TIMEOUT 180)

if(TAGLIB_ANDROID_BUILD_FUZZERS)
    function(add_taglib_fuzzer target_name source_file)
        add_executable(${target_name} ${source_file})
        target_link_options(${target_name} PRIVATE -fsanitize=fuzzer)
        target_link_libraries(${target_name} PRIVATE taglib_android_test_support)
    endfunction()

    function(add_taglib_parser_fuzzer target_suffix format_macro)
        set(target_name "taglib_${target_suffix}_fuzzer")
        add_taglib_fuzzer(${target_name} fuzz/parser_fuzzer.cpp)
        target_compile_definitions(${target_name} PRIVATE "TAGLIB_FUZZ_FORMAT_${format_macro}=1")
    endfunction()

    # Keep parser campaigns separate so each family receives its own corpus
    # and reproducible seed/configuration record.
    add_taglib_parser_fuzzer(id3 id3)
    add_taglib_parser_fuzzer(flac flac)
    add_taglib_parser_fuzzer(ogg ogg)
    add_taglib_parser_fuzzer(ogg_flac oggflac)
    add_taglib_parser_fuzzer(ogg_opus oggopus)
    add_taglib_parser_fuzzer(ogg_speex oggspeex)
    add_taglib_parser_fuzzer(mp4 mp4)
    add_taglib_parser_fuzzer(ape ape)
    add_taglib_parser_fuzzer(asf asf)
    add_taglib_parser_fuzzer(wav wav)
    add_taglib_parser_fuzzer(aiff aiff)
    add_taglib_parser_fuzzer(dsdiff dsdiff)
    add_taglib_parser_fuzzer(matroska matroska)

    add_taglib_fuzzer(taglib_stream_fault_fuzzer fuzz/stream_fault_fuzzer.cpp)
    add_taglib_fuzzer(taglib_api_sequence_fuzzer fuzz/api_sequence_fuzzer.cpp)
endif()
