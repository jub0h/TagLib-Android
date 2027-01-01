#include "parser_test_support.h"

#include <cstddef>
#include <cstdint>
#include <limits>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 2U) {
        return 0;
    }

    using taglib_android::testing::ParserFormat;
    const ParserFormat formats[] = {
            ParserFormat::Id3,
            ParserFormat::Flac,
            ParserFormat::OggVorbis,
            ParserFormat::OggFlac,
            ParserFormat::OggOpus,
            ParserFormat::OggSpeex,
            ParserFormat::Mp4,
            ParserFormat::Ape,
            ParserFormat::Asf,
            ParserFormat::Wav,
            ParserFormat::Aiff,
            ParserFormat::Dsdiff,
            ParserFormat::Matroska
    };
    constexpr size_t formatCount = sizeof(formats) / sizeof(formats[0]);
    const ParserFormat format = formats[data[0] % formatCount];
    const size_t maxReadChunk = 1U + (data[1] % 64U);
    const size_t failAfterBytes = (data[0] & 0x80U) != 0U
            ? 0U : std::numeric_limits<size_t>::max();

    (void) taglib_android::testing::parseWithInjectedFault(
            format, data + 2U, size - 2U, maxReadChunk, failAfterBytes);
    return 0;
}
