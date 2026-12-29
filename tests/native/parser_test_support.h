#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace taglib_android::testing {

enum class ParserFormat {
    Id3,
    Flac,
    OggVorbis,
    Ogg = OggVorbis,
    OggFlac,
    OggOpus,
    OggSpeex,
    Mp4,
    Ape,
    Asf,
    Wav,
    Aiff,
    Dsf,
    Dsdiff,
    Mpc,
    Shorten,
    TrueAudio,
    WavPack,
    Matroska,
    Mod,
    It,
    S3m,
    Xm
};

struct FaultParseResult final {
    bool parserValid = false;
    bool parserException = false;
    bool injectedErrorObserved = false;
    uint64_t bytesRead = 0;
    uint64_t readCalls = 0;
    // readBlock() calls that still had real stream data available
    // (position_ < size) when they were made, as opposed to calls the
    // parser issued after it had already seeked past the stream's actual
    // end. Only the former can possibly observe an injected fault; a
    // short/truncated input can make a format seek past its real EOF
    // before reading anything (e.g. Mod::File::read() seeks to byte 1080
    // to read its tracker-ID signature before reading the title at byte
    // 0), and readBlock() at that point legitimately returns empty due
    // to real EOF, not the injected fault.
    uint64_t inRangeReadCalls = 0;
};

struct ParseResult final {
    bool parserValid = false;
    bool ioError = false;
    int ioErrorNumber = 0;
    std::string resourceLimitName;
    uint64_t containerItems = 0;
    uint64_t maxContainerDepth = 0;
    uint64_t decompressionOperations = 0;
    bool resourceLimitExceeded = false;
    bool parserException = false;
    uint64_t bytesRead = 0;
    uint64_t readCalls = 0;
    uint64_t seekCalls = 0;
};

ParseResult parseBytes(
        ParserFormat format,
        const uint8_t *data,
        size_t size,
        uint64_t maxScanBytes = 8U * 1024U * 1024U,
        unsigned int maxContainerItems = 16384U,
        uint64_t maxCompressionRatio = 64U,
        unsigned int maxContainerDepth = 32U,
        unsigned int maxContainerItemsPerLevel = 4096U);

FaultParseResult parseWithInjectedFault(
        ParserFormat format,
        const uint8_t *data,
        size_t size,
        size_t maxReadChunk,
        size_t failAfterBytes);

bool runStreamBudgetRegression();

} // namespace taglib_android::testing
