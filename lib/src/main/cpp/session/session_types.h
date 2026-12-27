#pragma once

namespace taglib_android::internal {

enum class Format {
    MPEG,
    FLAC,
    OGG_OPUS,
    OGG_VORBIS,
    OGG_FLAC,
    MP4,
    APE,
    ASF,
    WAV,
    AIFF,
    DSF,
    MPC,
    OGG_SPEEX,
    SHORTEN,
    TRUEAUDIO,
    WAVPACK,
    DSDIFF,
    MOD,
    IT,
    S3M,
    XM,
    MATROSKA
};

struct FormatDescription {
    Format format;
    const char *name;
    const char *mimeType;
};

FormatDescription describeFormat(Format format);

} // namespace taglib_android::internal
