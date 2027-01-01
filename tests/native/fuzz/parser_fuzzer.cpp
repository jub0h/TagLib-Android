#include "parser_test_support.h"

#include <cstddef>
#include <cstdint>

#if defined(TAGLIB_FUZZ_FORMAT_id3)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::Id3;
#elif defined(TAGLIB_FUZZ_FORMAT_flac)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::Flac;
#elif defined(TAGLIB_FUZZ_FORMAT_ogg)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::OggVorbis;
#elif defined(TAGLIB_FUZZ_FORMAT_oggflac)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::OggFlac;
#elif defined(TAGLIB_FUZZ_FORMAT_oggopus)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::OggOpus;
#elif defined(TAGLIB_FUZZ_FORMAT_oggspeex)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::OggSpeex;
#elif defined(TAGLIB_FUZZ_FORMAT_mp4)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::Mp4;
#elif defined(TAGLIB_FUZZ_FORMAT_ape)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::Ape;
#elif defined(TAGLIB_FUZZ_FORMAT_asf)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::Asf;
#elif defined(TAGLIB_FUZZ_FORMAT_wav)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::Wav;
#elif defined(TAGLIB_FUZZ_FORMAT_aiff)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::Aiff;
#elif defined(TAGLIB_FUZZ_FORMAT_dsdiff)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::Dsdiff;
#elif defined(TAGLIB_FUZZ_FORMAT_matroska)
static constexpr auto kFormat = taglib_android::testing::ParserFormat::Matroska;
#else
#error "A parser format must be selected for each fuzz target"
#endif

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    (void) taglib_android::testing::parseBytes(kFormat, data, size, 4U * 1024U * 1024U);
    return 0;
}
