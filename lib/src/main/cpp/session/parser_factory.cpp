#include "native_bridge_internal.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <string>

#include "audioproperties.h"
#include "formats/wav/inspectable_wav_file.h"
#include "dsdiff/dsdifffile.h"
#include "mod/modfile.h"
#include "it/itfile.h"
#include "s3m/s3mfile.h"
#include "xm/xmfile.h"
#include "matroska/matroskafile.h"

namespace taglib_android::internal {
namespace {

bool streamFailed(const taglib_android::CheckedFdIOStream *stream) {
    return stream == nullptr || stream->hasError() || stream->resourceLimitExceeded();
}

bool readBytesAt(
        taglib_android::CheckedFdIOStream *stream,
        TagLib::offset_t offset,
        size_t size,
        TagLib::ByteVector *result
) {
    if (stream == nullptr || result == nullptr || offset < 0
            || size > static_cast<size_t>(std::numeric_limits<unsigned int>::max())) {
        return false;
    }

    const TagLib::offset_t sourceLength = stream->length();
    if (streamFailed(stream) || sourceLength < 0 || offset > sourceLength
            || static_cast<uint64_t>(size)
                    > static_cast<uint64_t>(sourceLength - offset)) {
        return false;
    }

    stream->seek(offset, TagLib::IOStream::Beginning);
    if (streamFailed(stream)) return false;

    *result = stream->readBlock(static_cast<unsigned int>(size));
    return !streamFailed(stream) && result->size() == size;
}

unsigned char byteAt(const TagLib::ByteVector &bytes, size_t offset) {
    return static_cast<unsigned char>(bytes[static_cast<unsigned int>(offset)]);
}

uint16_t readU16LE(const TagLib::ByteVector &bytes, size_t offset) {
    return static_cast<uint16_t>(byteAt(bytes, offset))
            | static_cast<uint16_t>(static_cast<uint16_t>(byteAt(bytes, offset + 1U)) << 8U);
}

uint32_t readU32LE(const TagLib::ByteVector &bytes, size_t offset) {
    return static_cast<uint32_t>(byteAt(bytes, offset))
            | (static_cast<uint32_t>(byteAt(bytes, offset + 1U)) << 8U)
            | (static_cast<uint32_t>(byteAt(bytes, offset + 2U)) << 16U)
            | (static_cast<uint32_t>(byteAt(bytes, offset + 3U)) << 24U);
}

uint64_t readU64BE(const TagLib::ByteVector &bytes, size_t offset) {
    uint64_t value = 0U;
    for (size_t i = 0U; i < 8U; ++i) {
        value = (value << 8U) | static_cast<uint64_t>(byteAt(bytes, offset + i));
    }
    return value;
}

bool supportsDsdiff(taglib_android::CheckedFdIOStream *stream) {
    if (stream == nullptr || stream->length() < 28) return false;

    TagLib::ByteVector header;
    if (!readBytesAt(stream, 0, 16, &header)) return false;
    if (header.mid(0, 4) != "FRM8" || header.mid(12, 4) != "DSD ") return false;

    const uint64_t sourceLength = static_cast<uint64_t>(stream->length());
    const uint64_t formSize = readU64BE(header, 4);
    return formSize >= 16U && formSize == sourceLength - 12U;
}

bool supportsIt(taglib_android::CheckedFdIOStream *stream) {
    if (stream == nullptr || stream->length() < 192) return false;

    TagLib::ByteVector header;
    if (!readBytesAt(stream, 0, 192, &header) || header.mid(0, 4) != "IMPM") {
        return false;
    }

    const uint64_t orderLength = readU16LE(header, 32);
    const uint64_t instrumentCount = readU16LE(header, 34);
    const uint64_t sampleCount = readU16LE(header, 36);
    const uint64_t patternCount = readU16LE(header, 38);
    const uint64_t offsetTableBytes = 4U * (instrumentCount + sampleCount + patternCount);
    const uint64_t tableEnd = 192U + orderLength + offsetTableBytes;
    return tableEnd <= static_cast<uint64_t>(stream->length());
}

bool supportsS3m(taglib_android::CheckedFdIOStream *stream) {
    if (stream == nullptr || stream->length() < 96) return false;

    TagLib::ByteVector header;
    if (!readBytesAt(stream, 0, 96, &header)
            || byteAt(header, 28) != 0x1aU
            || byteAt(header, 29) != 0x10U
            || header.mid(44, 4) != "SCRM") {
        return false;
    }

    const uint64_t orderLength = readU16LE(header, 32);
    const uint64_t sampleCount = readU16LE(header, 34);
    const uint64_t patternCount = readU16LE(header, 36);
    const uint64_t pointerBytes = 2U * (sampleCount + patternCount);
    const uint64_t tableEnd = 96U + orderLength + pointerBytes;
    return tableEnd <= static_cast<uint64_t>(stream->length());
}

bool supportsXm(taglib_android::CheckedFdIOStream *stream) {
    if (stream == nullptr || stream->length() < 64) return false;

    TagLib::ByteVector header;
    if (!readBytesAt(stream, 0, 64, &header)) return false;

    const std::string magic(header.data(), 17U);
    if (magic != "Extended Module: " && magic != std::string(17U, '\0')) return false;
    const unsigned char escape = byteAt(header, 37);
    if (escape != 0x1aU && escape != 0x00U) return false;

    const uint64_t headerSize = readU32LE(header, 60);
    const uint64_t sourceLength = static_cast<uint64_t>(stream->length());
    return headerSize >= 4U && headerSize <= sourceLength - 60U;
}

bool supportsMod(taglib_android::CheckedFdIOStream *stream) {
    constexpr TagLib::offset_t kModHeaderSize = 1084;
    constexpr size_t kModTrailerOffset = 950U;
    constexpr size_t kModTrailerSize = 134U;
    if (stream == nullptr || stream->length() < kModHeaderSize) return false;

    TagLib::ByteVector trailer;
    if (!readBytesAt(stream, static_cast<TagLib::offset_t>(kModTrailerOffset),
                     kModTrailerSize, &trailer)) {
        return false;
    }

    const unsigned int songLength = byteAt(trailer, 0);
    if (songLength == 0U || songLength > 128U) return false;

    const std::string marker(trailer.data() + 130U, 4U);
    unsigned int channels = 0U;
    if (marker == "M.K." || marker == "M!K!" || marker == "M&K!" || marker == "N.T.") {
        channels = 4U;
    } else if (marker == "CD81" || marker == "OKTA") {
        channels = 8U;
    } else if (marker.compare(0, 3, "FLT") == 0
            || marker.compare(0, 3, "TDZ") == 0) {
        if (marker[3] < '1' || marker[3] > '9') return false;
        channels = static_cast<unsigned int>(marker[3] - '0');
    } else if (marker.compare(1, 3, "CHN") == 0) {
        if (marker[0] < '1' || marker[0] > '9') return false;
        channels = static_cast<unsigned int>(marker[0] - '0');
    } else if (marker.compare(2, 2, "CH") == 0
            || marker.compare(2, 2, "CN") == 0) {
        if (marker[0] < '0' || marker[0] > '9'
                || marker[1] < '0' || marker[1] > '9') return false;
        channels = static_cast<unsigned int>((marker[0] - '0') * 10 + marker[1] - '0');
        if (channels == 0U) return false;
    } else {
        // Do not admit marker-less 15-sample NoiseTracker variants. TagLib's
        // MOD parser otherwise falls back to that layout for every unknown ID.
        return false;
    }

    unsigned int maximumPattern = 0U;
    for (unsigned int i = 0U; i < songLength; ++i) {
        const unsigned int pattern = byteAt(trailer, 2U + i);
        if (pattern > 127U) return false;
        maximumPattern = std::max(maximumPattern, pattern);
    }

    const uint64_t bytesPerPattern = 64U * static_cast<uint64_t>(channels) * 4U;
    const uint64_t patternCount = static_cast<uint64_t>(maximumPattern) + 1U;
    const uint64_t requiredLength = 1084U + patternCount * bytesPerPattern;
    return requiredLength <= static_cast<uint64_t>(stream->length());
}

} // namespace

FormatDescription describeFormat(Format format) {
    switch (format) {
        case Format::MPEG: return {format, "MPEG", "audio/mpeg"};
        case Format::FLAC: return {format, "FLAC", "audio/flac"};
        case Format::OGG_OPUS: return {format, "OGG_OPUS", "audio/ogg"};
        case Format::OGG_VORBIS: return {format, "OGG_VORBIS", "audio/ogg"};
        case Format::OGG_FLAC: return {format, "OGG_FLAC", "audio/ogg"};
        case Format::MP4: return {format, "MP4", "audio/mp4"};
        case Format::APE: return {format, "APE", "audio/x-ape"};
        case Format::ASF: return {format, "ASF", "audio/x-ms-wma"};
        case Format::WAV: return {format, "WAV", "audio/wav"};
        case Format::AIFF: return {format, "AIFF", "audio/aiff"};
        case Format::DSF: return {format, "DSF", "audio/x-dsf"};
        case Format::MPC: return {format, "MPC", "audio/x-musepack"};
        case Format::OGG_SPEEX: return {format, "OGG_SPEEX", "audio/speex"};
        case Format::SHORTEN: return {format, "SHORTEN", "audio/x-shorten"};
        case Format::TRUEAUDIO: return {format, "TRUEAUDIO", "audio/x-tta"};
        case Format::WAVPACK: return {format, "WAVPACK", "audio/x-wavpack"};
        case Format::DSDIFF: return {format, "DSDIFF", "audio/x-dsdiff"};
        case Format::MOD: return {format, "MOD", "audio/x-mod"};
        case Format::IT: return {format, "IT", "audio/x-it"};
        case Format::S3M: return {format, "S3M", "audio/x-s3m"};
        case Format::XM: return {format, "XM", "audio/x-xm"};
        case Format::MATROSKA: return {format, "MATROSKA", "application/x-matroska"};
    }
    throw NativeFailure(kNativeUnknown, "format", "Unknown native format.");
}

std::unique_ptr<TagLib::File> createParser(
        taglib_android::CheckedFdIOStream *stream,
        Format *detectedFormat,
        int matroskaReadStyle,
        int audioPropertiesReadStyle
) {
#define STREAM_FAILED() (stream->hasError() || stream->resourceLimitExceeded())
#define TRY_PARSER(formatValue, parserType) \
    do { \
        stream->seek(0, TagLib::IOStream::Beginning); \
        if (STREAM_FAILED()) break; \
        const bool supported = parserType::isSupported(stream); \
        if (STREAM_FAILED()) break; \
        if (supported) { \
            stream->seek(0, TagLib::IOStream::Beginning); \
            if (STREAM_FAILED()) break; \
            auto parser = std::make_unique<parserType>(stream, true, \
                    static_cast<TagLib::AudioProperties::ReadStyle>(audioPropertiesReadStyle)); \
            if (STREAM_FAILED()) throwStreamFailure("open", *stream); \
            *detectedFormat = formatValue; \
            return parser; \
        } \
    } while (false)
#define TRY_PROBED_PARSER(formatValue, parserType, probeFunction) \
    do { \
        const bool supported = probeFunction(stream); \
        if (STREAM_FAILED()) break; \
        if (supported) { \
            stream->seek(0, TagLib::IOStream::Beginning); \
            if (STREAM_FAILED()) break; \
            auto parser = std::make_unique<parserType>(stream, true, \
                    static_cast<TagLib::AudioProperties::ReadStyle>(audioPropertiesReadStyle)); \
            if (STREAM_FAILED()) throwStreamFailure("open", *stream); \
            *detectedFormat = formatValue; \
            return parser; \
        } \
    } while (false)

    // Matroska is checked before audio-only formats because it is a general
    // EBML container and its signature is unambiguous.
    if (matroskaReadStyle < 0 || matroskaReadStyle > 2) {
        throw NativeFailure(kInvalidArgument, "open",
                "The Matroska read style is outside the supported range.");
    }
    if (audioPropertiesReadStyle < 0 || audioPropertiesReadStyle > 2) {
        throw NativeFailure(kInvalidArgument, "open",
                "The audio-properties read style is outside the supported range.");
    }
    stream->seek(0, TagLib::IOStream::Beginning);
    if (!STREAM_FAILED() && TagLib::Matroska::File::isSupported(stream)) {
        stream->seek(0, TagLib::IOStream::Beginning);
        if (STREAM_FAILED()) throwStreamFailure("open", *stream);
        const auto readStyle = static_cast<TagLib::AudioProperties::ReadStyle>(
                matroskaReadStyle);
        auto parser = std::make_unique<TagLib::Matroska::File>(stream, true, readStyle);
        if (STREAM_FAILED()) throwStreamFailure("open", *stream);
        *detectedFormat = Format::MATROSKA;
        return parser;
    }

    // Strong container and format markers are checked before broader parsers.
    TRY_PROBED_PARSER(Format::DSDIFF, TagLib::DSDIFF::File, supportsDsdiff);
    TRY_PARSER(Format::DSF, TagLib::DSF::File);
    TRY_PARSER(Format::MPC, TagLib::MPC::File);
    TRY_PARSER(Format::TRUEAUDIO, TagLib::TrueAudio::File);
    TRY_PARSER(Format::OGG_SPEEX, TagLib::Ogg::Speex::File);
    TRY_PARSER(Format::OGG_OPUS, TagLib::Ogg::Opus::File);
    TRY_PARSER(Format::OGG_VORBIS, TagLib::Ogg::Vorbis::File);
    TRY_PARSER(Format::OGG_FLAC, TagLib::Ogg::FLAC::File);
    TRY_PARSER(Format::SHORTEN, TagLib::Shorten::File);
    TRY_PARSER(Format::WAVPACK, TagLib::WavPack::File);
    TRY_PARSER(Format::FLAC, TagLib::FLAC::File);
    stream->seek(0, TagLib::IOStream::Beginning);
    if (!STREAM_FAILED() && TagLib::MP4::File::isSupported(stream)) {
        stream->seek(0, TagLib::IOStream::Beginning);
        if (!STREAM_FAILED()) {
            auto parser = std::make_unique<TagLib::MP4::File>(
                    stream, true,
                    static_cast<TagLib::MP4::Properties::ReadStyle>(audioPropertiesReadStyle),
                    &Mp4ItemFactory::instance());
            if (STREAM_FAILED()) throwStreamFailure("open", *stream);
            *detectedFormat = Format::MP4;
            return parser;
        }
    }
    TRY_PARSER(Format::APE, TagLib::APE::File);
    TRY_PARSER(Format::ASF, TagLib::ASF::File);
    stream->seek(0, TagLib::IOStream::Beginning);
    if (!STREAM_FAILED() && TagLib::RIFF::WAV::File::isSupported(stream)) {
        stream->seek(0, TagLib::IOStream::Beginning);
        if (!STREAM_FAILED()) {
            auto parser = std::make_unique<InspectableWavFile>(
                    stream, static_cast<TagLib::AudioProperties::ReadStyle>(
                            audioPropertiesReadStyle));
            if (STREAM_FAILED()) throwStreamFailure("open", *stream);
            *detectedFormat = Format::WAV;
            return parser;
        }
    }
    TRY_PARSER(Format::AIFF, TagLib::RIFF::AIFF::File);

    // Tracker parsers do not provide a common isSupported() entry point.
    // Probe exact signatures and the fixed tables before constructing them.
    TRY_PROBED_PARSER(Format::IT, TagLib::IT::File, supportsIt);
    TRY_PROBED_PARSER(Format::S3M, TagLib::S3M::File, supportsS3m);
    TRY_PROBED_PARSER(Format::XM, TagLib::XM::File, supportsXm);

    // MOD has the weakest and most collision-prone signature. Admit only
    // known 31-sample markers and check its order list/pattern data before
    // MPEG's broad frame-sync scan.
    TRY_PROBED_PARSER(Format::MOD, TagLib::Mod::File, supportsMod);
    TRY_PARSER(Format::MPEG, TagLib::MPEG::File);

#undef TRY_PROBED_PARSER
#undef TRY_PARSER
#undef STREAM_FAILED

    if (streamFailed(stream)) {
        throwStreamFailure("open", *stream);
    }

    return nullptr;
}

} // namespace taglib_android::internal
