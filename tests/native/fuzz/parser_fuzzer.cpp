#include "parser_test_support.h"

#include <cstddef>
#include <cstdint>

#if defined(TAGLIB_FUZZ_FORMAT_id3)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::Id3;
#elif defined(TAGLIB_FUZZ_FORMAT_flac)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::Flac;
#elif defined(TAGLIB_FUZZ_FORMAT_ogg)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::Ogg;
#elif defined(TAGLIB_FUZZ_FORMAT_mp4)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::Mp4;
#elif defined(TAGLIB_FUZZ_FORMAT_ape)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::Ape;
#else
#error "A parser format must be selected for each fuzz target"
#endif

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void) taglib_android::testing::parseBytes(kFormat, data, size, 4U * 1024U * 1024U);
    return 0;
}
