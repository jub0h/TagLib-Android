#include <cstddef>
#include <filesystem>
#include <iostream>
#include <limits>
#include <string>
#include <system_error>

#include "audioproperties.h"
#include "fileref.h"
#include "tag.h"
#include "tpropertymap.h"
#include "id3v1tag.h"
#include "id3v2tag.h"
#include "tbytevectorstream.h"
#include "tfilestream.h"
#include "mpegfile.h"
#include "flacfile.h"
#include "oggflacfile.h"
#include "vorbisfile.h"
#include "opusfile.h"
#include "speexfile.h"
#include "mp4file.h"
#include "apefile.h"
#include "asffile.h"
#include "wavfile.h"
#include "aifffile.h"
#include "dsffile.h"
#include "dsdifffile.h"
#include "mpcfile.h"
#include "trueaudiofile.h"
#include "wavpackfile.h"
#include "shortenfile.h"
#include "matroskafile.h"
#include "modfile.h"
#include "itfile.h"
#include "s3mfile.h"
#include "xmfile.h"

namespace {

enum class Format {
    Mpeg,
    Flac,
    OggFlac,
    OggVorbis,
    Opus,
    Speex,
    Mp4,
    Ape,
    Asf,
    Wav,
    Aiff,
    Dsf,
    Dsdiff,
    Mpc,
    TrueAudio,
    WavPack,
    Shorten,
    Matroska,
    Mod,
    It,
    S3m,
    Xm
};

struct Fixture final {
    const char *fileName;
    Format format;
    bool extensionOnly;
    bool roundTrip;
    bool expectEmptyTitle;
};

constexpr const char *kRoundTripTitle = "TL-Android-4192";

const Fixture kFixtures[] = {
        {"ape-id3v1.mp3", Format::Mpeg, false, false, false},
        {"ape-id3v2.mp3", Format::Mpeg, false, false, false},
        {"ape.mp3", Format::Mpeg, false, false, false},
        {"lame_cbr.mp3", Format::Mpeg, false, true, false},
        {"no-tags.flac", Format::Flac, false, true, true},
        {"empty_flac.oga", Format::OggFlac, false, true, true},
        {"empty.ogg", Format::OggVorbis, false, true, true},
        {"correctness_gain_silent_output.opus", Format::Opus, false, true, false},
        {"empty.spx", Format::Speex, false, true, true},
        {"no-tags.m4a", Format::Mp4, false, true, true},
        {"mac-399.ape", Format::Ape, false, false, false},
        {"mac-399-tagged.ape", Format::Ape, false, true, false},
        {"silence-1.wma", Format::Asf, false, true, false},
        {"empty.wav", Format::Wav, false, true, true},
        {"empty.aiff", Format::Aiff, false, true, true},
        {"empty10ms.dsf", Format::Dsf, false, true, true},
        {"empty10ms.dff", Format::Dsdiff, false, true, true},
        {"sv8_header.mpc", Format::Mpc, false, false, false},
        {"click.mpc", Format::Mpc, false, true, false},
        {"tagged.tta", Format::TrueAudio, false, true, false},
        {"tagged.wv", Format::WavPack, false, true, false},
        {"2sec-silence.shn", Format::Shorten, false, true, false},
        {"no-tags.mka", Format::Matroska, false, true, true},
        {"test.mod", Format::Mod, true, true, false},
        {"test.it", Format::It, true, true, false},
        {"test.s3m", Format::S3m, true, true, false},
        {"test.xm", Format::Xm, true, true, false},
};

bool matchesFormat(TagLib::File *file, Format format)
{
    if(file == nullptr) {
        return false;
    }

    switch(format) {
    case Format::Mpeg: return dynamic_cast<TagLib::MPEG::File *>(file) != nullptr;
    case Format::Flac: return dynamic_cast<TagLib::FLAC::File *>(file) != nullptr;
    case Format::OggFlac: return dynamic_cast<TagLib::Ogg::FLAC::File *>(file) != nullptr;
    case Format::OggVorbis: return dynamic_cast<TagLib::Ogg::Vorbis::File *>(file) != nullptr;
    case Format::Opus: return dynamic_cast<TagLib::Ogg::Opus::File *>(file) != nullptr;
    case Format::Speex: return dynamic_cast<TagLib::Ogg::Speex::File *>(file) != nullptr;
    case Format::Mp4: return dynamic_cast<TagLib::MP4::File *>(file) != nullptr;
    case Format::Ape: return dynamic_cast<TagLib::APE::File *>(file) != nullptr;
    case Format::Asf: return dynamic_cast<TagLib::ASF::File *>(file) != nullptr;
    case Format::Wav: return dynamic_cast<TagLib::RIFF::WAV::File *>(file) != nullptr;
    case Format::Aiff: return dynamic_cast<TagLib::RIFF::AIFF::File *>(file) != nullptr;
    case Format::Dsf: return dynamic_cast<TagLib::DSF::File *>(file) != nullptr;
    case Format::Dsdiff: return dynamic_cast<TagLib::DSDIFF::File *>(file) != nullptr;
    case Format::Mpc: return dynamic_cast<TagLib::MPC::File *>(file) != nullptr;
    case Format::TrueAudio: return dynamic_cast<TagLib::TrueAudio::File *>(file) != nullptr;
    case Format::WavPack: return dynamic_cast<TagLib::WavPack::File *>(file) != nullptr;
    case Format::Shorten: return dynamic_cast<TagLib::Shorten::File *>(file) != nullptr;
    case Format::Matroska: return dynamic_cast<TagLib::Matroska::File *>(file) != nullptr;
    case Format::Mod: return dynamic_cast<TagLib::Mod::File *>(file) != nullptr;
    case Format::It: return dynamic_cast<TagLib::IT::File *>(file) != nullptr;
    case Format::S3m: return dynamic_cast<TagLib::S3M::File *>(file) != nullptr;
    case Format::Xm: return dynamic_cast<TagLib::XM::File *>(file) != nullptr;
    }
    return false;
}

bool readBytes(const std::filesystem::path &path, TagLib::ByteVector *bytes)
{
    TagLib::FileStream input(path.string().c_str());
    if(!input.isOpen() || input.length() < 0
            || static_cast<unsigned long long>(input.length())
                    > static_cast<unsigned long long>(std::numeric_limits<unsigned int>::max())) {
        return false;
    }

    *bytes = input.readBlock(static_cast<unsigned int>(input.length()));
    return bytes->size() == static_cast<unsigned int>(input.length());
}

bool fail(const std::string &fixture, const std::string &reason)
{
    std::cerr << fixture << ": " << reason << '\n';
    return false;
}

bool validateFixture(const std::filesystem::path &fixtureRoot, const Fixture &fixture)
{
    const auto path = fixtureRoot / fixture.fileName;
    TagLib::ByteVector bytes;
    if(!readBytes(path, &bytes)) {
        return fail(fixture.fileName, "unable to read upstream fixture");
    }

    if(fixture.extensionOnly) {
        {
            TagLib::ByteVectorStream stream(bytes);
            TagLib::FileRef contentRef(&stream, true, TagLib::AudioProperties::Fast);
            if(!contentRef.isNull()) {
                return fail(fixture.fileName,
                            "tracker module was unexpectedly detected without its extension");
            }
        }

        TagLib::FileRef pathRef(path.string().c_str(), true, TagLib::AudioProperties::Fast);
        if(pathRef.isNull() || !matchesFormat(pathRef.file(), fixture.format)) {
            return fail(fixture.fileName,
                        "extension-based tracker module detection did not select the expected parser");
        }
        if(pathRef.tag() == nullptr || pathRef.audioProperties() == nullptr) {
            return fail(fixture.fileName,
                        "tracker module did not expose generic tag and audio properties");
        }
        const TagLib::PropertyMap properties = pathRef.properties();
        (void) properties.unsupportedData();
        if(fixture.expectEmptyTitle && !pathRef.tag()->title().isEmpty()) {
            return fail(fixture.fileName, "expected an empty title on an untagged fixture");
        }
        return true;
    }

    TagLib::ByteVectorStream stream(bytes);
    TagLib::FileRef ref(&stream, true, TagLib::AudioProperties::Fast);
    if(ref.isNull()) {
        return fail(fixture.fileName, "content-based FileRef detection rejected a valid fixture");
    }
    if(!matchesFormat(ref.file(), fixture.format)) {
        return fail(fixture.fileName, "content-based detection selected the wrong format parser");
    }
    if(ref.tag() == nullptr || ref.audioProperties() == nullptr) {
        return fail(fixture.fileName, "valid fixture did not expose generic tag and audio properties");
    }

    // Exercise the generic metadata and technical-properties read paths for every format.
    (void) ref.tag()->title();
    (void) ref.tag()->artist();
    (void) ref.tag()->album();
    (void) ref.tag()->comment();
    (void) ref.tag()->year();
    (void) ref.tag()->track();

    TagLib::AudioProperties *audio = ref.audioProperties();
    (void) audio->lengthInMilliseconds();
    (void) audio->bitrate();
    (void) audio->channels();
    (void) audio->sampleRate();

    const TagLib::PropertyMap properties = ref.properties();
    (void) properties.unsupportedData();
    if(fixture.expectEmptyTitle && !ref.tag()->title().isEmpty()) {
        return fail(fixture.fileName, "expected an empty title on an untagged fixture");
    }
    return true;
}

bool roundTripFixture(const std::filesystem::path &fixtureRoot,
                      const std::filesystem::path &temporaryRoot,
                      const Fixture &fixture)
{
    if(!fixture.roundTrip) {
        return true;
    }

    const auto source = fixtureRoot / fixture.fileName;
    const auto destination = temporaryRoot / fixture.fileName;
    std::error_code error;
    std::filesystem::copy_file(source, destination,
                               std::filesystem::copy_options::overwrite_existing, error);
    if(error) {
        return fail(fixture.fileName, "unable to create an isolated writable fixture copy");
    }

    TagLib::ByteVector originalBytes;
    if(!readBytes(destination, &originalBytes)) {
        return fail(fixture.fileName, "unable to read the writable fixture copy");
    }

    {
        TagLib::FileRef ref(destination.string().c_str(), true, TagLib::AudioProperties::Fast);
        if(ref.isNull() || !matchesFormat(ref.file(), fixture.format) || ref.tag() == nullptr) {
            return fail(fixture.fileName, "writable copy did not reopen with the expected parser");
        }
        if(fixture.format == Format::OggFlac) {
            const auto *oggFlac = dynamic_cast<TagLib::Ogg::FLAC::File *>(ref.file());
            if(oggFlac == nullptr || !oggFlac->hasXiphComment()) {
                return fail(fixture.fileName,
                            "Ogg FLAC writer requires an existing Vorbis-comment metadata block");
            }
        }

        ref.tag()->setTitle(TagLib::String(kRoundTripTitle));
        const bool saved = ref.save();
        if(fixture.format == Format::Shorten) {
            if(saved) {
                return fail(fixture.fileName, "Shorten unexpectedly reported writer support");
            }
        }
        else if(!saved) {
            return fail(fixture.fileName, "format writer rejected a supported title update");
        }
    }

    if(fixture.format == Format::Shorten) {
        TagLib::ByteVector afterSave;
        if(!readBytes(destination, &afterSave) || afterSave != originalBytes) {
            return fail(fixture.fileName, "unsupported Shorten save modified the original fixture copy");
        }
        return true;
    }

    TagLib::FileRef reopened(destination.string().c_str(), true, TagLib::AudioProperties::Fast);
    if(reopened.isNull() || !matchesFormat(reopened.file(), fixture.format)
            || reopened.tag() == nullptr
            || reopened.tag()->title() != TagLib::String(kRoundTripTitle)) {
        return fail(fixture.fileName, "saved title did not survive format-specific reopen");
    }
    return true;
}

bool validateMpegTagCombinations(const std::filesystem::path &fixtureRoot,
                                 const std::filesystem::path &temporaryRoot)
{
    struct Expected final {
        const char *fileName;
        bool id3v1;
        bool id3v2;
        bool ape;
    };
    const Expected expected[] = {
            {"ape-id3v1.mp3", true, false, true},
            {"ape-id3v2.mp3", false, true, true},
            {"ape.mp3", false, false, true},
    };

    for(const auto &item : expected) {
        const auto path = fixtureRoot / item.fileName;
        TagLib::MPEG::File file(path.string().c_str(), true, TagLib::AudioProperties::Fast);
        if(!file.isValid() || file.hasID3v1Tag() != item.id3v1
                || file.hasID3v2Tag() != item.id3v2 || file.hasAPETag() != item.ape) {
            return fail(item.fileName, "ID3v1/ID3v2/APE presence did not match the fixture contract");
        }
    }

    const auto source = fixtureRoot / "lame_cbr.mp3";
    const auto destination = temporaryRoot / "mpeg-id3v1-id3v2.mp3";
    std::error_code error;
    std::filesystem::copy_file(source, destination,
                               std::filesystem::copy_options::overwrite_existing, error);
    if(error) {
        return fail("lame_cbr.mp3", "unable to create MPEG dual-tag fixture copy");
    }

    {
        TagLib::MPEG::File file(destination.string().c_str(), true, TagLib::AudioProperties::Fast);
        if(!file.isValid()) {
            return fail("lame_cbr.mp3", "MPEG fixture copy is invalid");
        }
        file.ID3v1Tag(true)->setTitle(TagLib::String("Legacy title"));
        file.ID3v2Tag(true)->setTitle(TagLib::String("Modern title"));
        if(!file.save(TagLib::MPEG::File::ID3v1 | TagLib::MPEG::File::ID3v2,
                      TagLib::File::StripNone, TagLib::ID3v2::v4,
                      TagLib::File::DoNotDuplicate)) {
            return fail("lame_cbr.mp3", "MPEG writer could not save simultaneous ID3v1 and ID3v2 tags");
        }
    }

    TagLib::MPEG::File reopened(destination.string().c_str(), true, TagLib::AudioProperties::Fast);
    if(!reopened.isValid() || !reopened.hasID3v1Tag() || !reopened.hasID3v2Tag()
            || reopened.ID3v1Tag() == nullptr || reopened.ID3v2Tag() == nullptr
            || reopened.ID3v1Tag()->title() != TagLib::String("Legacy title")
            || reopened.ID3v2Tag()->title() != TagLib::String("Modern title")) {
        return fail("lame_cbr.mp3", "ID3v1 and ID3v2 did not coexist after save and reopen");
    }
    return true;
}

} // namespace

int main(int argc, char **argv)
{
    if(argc != 3) {
        std::cerr << "Usage: taglib_android_format_matrix <taglib-tests-data> <temporary-directory>\n";
        return 2;
    }

    const std::filesystem::path fixtureRoot(argv[1]);
    const std::filesystem::path temporaryRoot(argv[2]);
    std::error_code error;
    std::filesystem::remove_all(temporaryRoot, error);
    error.clear();
    std::filesystem::create_directories(temporaryRoot, error);
    if(error) {
        std::cerr << "Unable to create format-matrix temporary directory: " << error.message() << '\n';
        return 1;
    }

    std::size_t validated = 0U;
    std::size_t roundTrips = 0U;
    for(const auto &fixture : kFixtures) {
        if(!validateFixture(fixtureRoot, fixture)) {
            return 1;
        }
        ++validated;
        if(fixture.roundTrip) {
            if(!roundTripFixture(fixtureRoot, temporaryRoot, fixture)) {
                return 1;
            }
            ++roundTrips;
        }
    }

    if(!validateMpegTagCombinations(fixtureRoot, temporaryRoot)) {
        return 1;
    }

    std::cout << "Validated " << validated << " fixtures across 22 format families; "
              << (roundTrips - 1U) << " writer round-trips passed and Shorten save "
              << "was rejected as expected.\n";
    return 0;
}
