#include "native_bridge_internal.h"

#include "formats/wav/inspectable_wav_file.h"

namespace taglib_android::internal {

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
    }
    throw NativeFailure(kNativeUnknown, "format", "Unknown native format.");
}

std::unique_ptr<TagLib::File> createParser(
        taglib_android::CheckedFdIOStream *stream,
        Format *detectedFormat
) {
#define TRY_PARSER(formatValue, parserType) \
    do { \
        stream->seek(0, TagLib::IOStream::Beginning); \
        if (stream->hasError()) break; \
        const bool supported = parserType::isSupported(stream); \
        if (stream->hasError()) break; \
        if (supported) { \
            stream->seek(0, TagLib::IOStream::Beginning); \
            if (stream->hasError()) break; \
            *detectedFormat = formatValue; \
            return std::make_unique<parserType>(stream, true); \
        } \
    } while (false)

    // Check formats with leading ID3v2 headers and specific container markers
    // before MPEG's broader frame-sync scan.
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
    if (!stream->hasError() && TagLib::MP4::File::isSupported(stream)) {
        stream->seek(0, TagLib::IOStream::Beginning);
        if (!stream->hasError()) {
            *detectedFormat = Format::MP4;
            return std::make_unique<TagLib::MP4::File>(
                    stream, true, TagLib::MP4::Properties::Average,
                    &Mp4ItemFactory::instance());
        }
    }
    TRY_PARSER(Format::APE, TagLib::APE::File);
    TRY_PARSER(Format::ASF, TagLib::ASF::File);
    stream->seek(0, TagLib::IOStream::Beginning);
    if (!stream->hasError() && TagLib::RIFF::WAV::File::isSupported(stream)) {
        stream->seek(0, TagLib::IOStream::Beginning);
        if (!stream->hasError()) {
            *detectedFormat = Format::WAV;
            return std::make_unique<InspectableWavFile>(stream);
        }
    }
    TRY_PARSER(Format::AIFF, TagLib::RIFF::AIFF::File);
    TRY_PARSER(Format::MPEG, TagLib::MPEG::File);

#undef TRY_PARSER

    if (stream->hasError()) {
        throwStreamFailure("open", *stream);
    }

    return nullptr;
}

} // namespace taglib_android::internal
