#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <limits>
#include <string>
#include <system_error>

#include "apeitem.h"
#include "asfattribute.h"
#include "asffile.h"
#include "asfpicture.h"
#include "asftag.h"
#include "attachedpictureframe.h"
#include "dsdifffile.h"
#include "flacfile.h"
#include "flacpicture.h"
#include "flacunknownmetadatablock.h"
#include "id3v1tag.h"
#include "id3v1genres.h"
#include "id3v2tag.h"
#include "matroskaattachedfile.h"
#include "matroskaattachments.h"
#include "matroskachapteredition.h"
#include "matroskachapters.h"
#include "matroskafile.h"
#include "matroskatag.h"
#include "matroskasimpletag.h"
#include "mp4atom.h"
#include "mp4chapter.h"
#include "mp4coverart.h"
#include "mp4file.h"
#include "mp4item.h"
#include "mp4stem.h"
#include "mpegfile.h"
#include "privateframe.h"
#include "textidentificationframe.h"
#include "tfilestream.h"
#include "xiphcomment.h"
#include "wavfile.h"

#include "formats/wav/inspectable_wav_file.h"

namespace {

using TagLib::ByteVector;
using TagLib::String;

constexpr unsigned int kLargeArtworkBytes = 128U * 1024U;

bool check(bool condition, const char *name)
{
    if(!condition) {
        std::cerr << "complex structures: " << name << '\n';
    }
    return condition;
}

ByteVector makePayload(std::size_t size)
{
    ByteVector result;
    for(std::size_t index = 0; index < size; ++index) {
        result.append(static_cast<char>((index * 37U) & 0xffU));
    }
    return result;
}

bool copyFixture(const std::filesystem::path &fixtureRoot,
                 const std::filesystem::path &temporaryRoot,
                 const char *name,
                 std::filesystem::path *destination)
{
    const auto source = fixtureRoot / name;
    *destination = temporaryRoot / name;
    std::error_code error;
    std::filesystem::copy_file(source, *destination,
                               std::filesystem::copy_options::overwrite_existing, error);
    return check(!error, name);
}

bool testId3v1(const std::filesystem::path &fixtureRoot,
               const std::filesystem::path &temporaryRoot)
{
    if(!check(TagLib::ID3v1::genre(50) == String("Darkwave"), "ID3v1 genre lookup"))
        return false;
    if(!check(TagLib::ID3v1::genreIndex("Humour") == 100, "ID3v1 genre reverse lookup"))
        return false;
    if(!check(TagLib::ID3v1::genreList().contains("Heavy Metal"), "ID3v1 genre enumeration"))
        return false;

    TagLib::ID3v1::Tag inMemory;
    inMemory.setGenre("Hardcore");
    if(!check(inMemory.genre() == String("Hardcore Techno") && inMemory.genreNumber() == 129U,
              "ID3v1 renamed genre variant"))
        return false;
    inMemory.setGenreNumber(255U);
    if(!check(inMemory.genreNumber() == 255U, "ID3v1 no-genre sentinel"))
        return false;

    std::filesystem::path destination;
    if(!copyFixture(fixtureRoot, temporaryRoot, "lame_cbr.mp3", &destination))
        return false;
    {
        TagLib::MPEG::File file(destination.string().c_str());
        if(!check(file.isValid(), "ID3v1 MPEG fixture validity"))
            return false;
        auto *tag = file.ID3v1Tag(true);
        tag->setTitle("Complex ID3v1 title");
        tag->setArtist("Complex ID3v1 artist");
        tag->setComment("ID3v1.1 comment");
        tag->setTrack(7U);
        tag->setGenreNumber(17U);
        if(!check(file.save(), "ID3v1 save"))
            return false;
    }
    {
        TagLib::MPEG::File file(destination.string().c_str());
        auto *tag = file.ID3v1Tag(false);
        if(!check(tag != nullptr, "ID3v1 reopened tag"))
            return false;
        if(!check(tag->title() == String("Complex ID3v1 title")
                          && tag->artist() == String("Complex ID3v1 artist")
                          && tag->track() == 7U && tag->genreNumber() == 17U,
                  "ID3v1.1 fields round-trip"))
            return false;
    }
    return true;
}

bool testId3v2(const std::filesystem::path &fixtureRoot,
               const std::filesystem::path &temporaryRoot)
{
    std::filesystem::path destination;
    if(!copyFixture(fixtureRoot, temporaryRoot, "lame_cbr.mp3", &destination))
        return false;

    const ByteVector privatePayload = makePayload(257U);
    const ByteVector picturePayload = makePayload(kLargeArtworkBytes);
    {
        TagLib::MPEG::File file(destination.string().c_str());
        auto *tag = file.ID3v2Tag(true);
        tag->removeFrames("TIT2");
        tag->removeFrames("TALB");
        tag->removeFrames("PRIV");
        tag->removeFrames("APIC");
        auto *firstTitle = new TagLib::ID3v2::TextIdentificationFrame(
                "TIT2", String::UTF8);
        firstTitle->setText("First duplicate title");
        tag->addFrame(firstTitle);

        auto *secondTitle = new TagLib::ID3v2::TextIdentificationFrame(
                "TIT2", String::UTF8);
        secondTitle->setText("Second duplicate title");
        tag->addFrame(secondTitle);

        auto *privateFrame = new TagLib::ID3v2::PrivateFrame();
        privateFrame->setOwner("org.taglib.android.tests");
        privateFrame->setData(privatePayload);
        tag->addFrame(privateFrame);

        auto *picture = new TagLib::ID3v2::AttachedPictureFrame();
        picture->setTextEncoding(String::UTF8);
        picture->setMimeType("image/png");
        picture->setType(TagLib::ID3v2::AttachedPictureFrame::FrontCover);
        picture->setDescription("Large artwork payload");
        picture->setPicture(picturePayload);
        tag->addFrame(picture);

        auto *flaggedFrame = new TagLib::ID3v2::TextIdentificationFrame(
                "TALB", String::UTF8);
        flaggedFrame->setText("Tag-alter preservation flag");
        flaggedFrame->header()->setTagAlterPreservation(true);
        if(!check(flaggedFrame->header()->tagAlterPreservation(),
                  "ID3v2 tag-alter preservation flag setter"))
            return false;
        tag->addFrame(flaggedFrame);

        if(!check(file.save(), "ID3v2 frame save"))
            return false;
    }
    {
        TagLib::MPEG::File file(destination.string().c_str());
        auto *tag = file.ID3v2Tag(false);
        if(!check(tag != nullptr, "ID3v2 reopened tag"))
            return false;

        const auto titles = tag->frameList("TIT2");
        if(!check(titles.size() == 2U, "ID3v2 duplicate frame count"))
            return false;
        auto *first = dynamic_cast<TagLib::ID3v2::TextIdentificationFrame *>(titles[0]);
        auto *second = dynamic_cast<TagLib::ID3v2::TextIdentificationFrame *>(titles[1]);
        if(!check(first != nullptr && second != nullptr
                          && first->toString() == String("First duplicate title")
                          && second->toString() == String("Second duplicate title"),
                  "ID3v2 frame order and text values"))
            return false;

        const auto privateFrames = tag->frameList("PRIV");
        if(!check(privateFrames.size() == 1U, "ID3v2 private frame count"))
            return false;
        auto *privateFrame = dynamic_cast<TagLib::ID3v2::PrivateFrame *>(privateFrames.front());
        if(!check(privateFrame != nullptr
                          && privateFrame->owner() == String("org.taglib.android.tests")
                          && privateFrame->data() == privatePayload,
                  "ID3v2 private owner and opaque payload round-trip"))
            return false;

        const auto pictures = tag->frameList("APIC");
        if(!check(pictures.size() == 1U, "ID3v2 attached picture count"))
            return false;
        auto *picture = dynamic_cast<TagLib::ID3v2::AttachedPictureFrame *>(pictures.front());
        if(!check(picture != nullptr && picture->mimeType() == String("image/png")
                          && picture->description() == String("Large artwork payload")
                          && picture->picture() == picturePayload,
                  "ID3v2 artwork MIME, description, and payload round-trip"))
            return false;

        // TagLib intentionally omits frames carrying the tag-alter preservation flag on save.
        if(!check(tag->frameList("TALB").isEmpty(),
                  "ID3v2 tag-alter preservation behavior"))
            return false;
    }
    return true;
}

bool testApeItems()
{
    TagLib::StringList values;
    values.append("first value");
    values.append("second value");
    TagLib::APE::Item textItem("MultiValue", values);
    textItem.setReadOnly(true);
    TagLib::APE::Item parsedText;
    parsedText.parse(textItem.render());
    if(!check(parsedText.type() == TagLib::APE::Item::Text
                      && parsedText.values() == values && parsedText.isReadOnly(),
              "APE text multivalue and read-only round-trip"))
        return false;

    ByteVector binaryPayload;
    binaryPayload.append('\0');
    for(const char value : std::string("binary\0payload", 14))
        binaryPayload.append(value);
    TagLib::APE::Item binaryItem("Binary", binaryPayload, true);
    TagLib::APE::Item parsedBinary;
    parsedBinary.parse(binaryItem.render());
    if(!check(parsedBinary.type() == TagLib::APE::Item::Binary
                      && parsedBinary.binaryData() == binaryPayload,
              "APE binary payload round-trip"))
        return false;

    TagLib::APE::Item locatorItem("Locator", binaryPayload, true);
    locatorItem.setType(TagLib::APE::Item::Locator);
    TagLib::APE::Item parsedLocator;
    parsedLocator.parse(locatorItem.render());
    if(!check(parsedLocator.type() == TagLib::APE::Item::Locator
                      && parsedLocator.binaryData() == binaryPayload,
              "APE locator payload round-trip"))
        return false;

    TagLib::APE::Item reservedItem("Reserved", binaryPayload, true);
    reservedItem.setType(static_cast<TagLib::APE::Item::ItemTypes>(3));
    TagLib::APE::Item parsedReserved;
    parsedReserved.parse(reservedItem.render());
    if(!check(static_cast<int>(parsedReserved.type()) == 3
                      && parsedReserved.binaryData() == binaryPayload,
              "APE reserved item type raw payload round-trip"))
        return false;

    TagLib::APE::Item emptyText("Empty", String());
    return check(emptyText.isEmpty() && emptyText.render().isEmpty(),
                 "APE empty text item semantics");
}

bool testAsfAttributes(const std::filesystem::path &fixtureRoot,
                       const std::filesystem::path &temporaryRoot)
{
    const ByteVector binaryPayload = makePayload(513U);
    const ByteVector guidPayload = makePayload(16U);
    TagLib::ASF::Attribute unicode(String("Unicode value"));
    TagLib::ASF::Attribute bytes(binaryPayload);
    TagLib::ASF::Attribute boolean(true);
    TagLib::ASF::Attribute dword(std::numeric_limits<unsigned int>::max());
    TagLib::ASF::Attribute qword(std::numeric_limits<unsigned long long>::max());
    TagLib::ASF::Attribute word(std::numeric_limits<unsigned short>::max());
    TagLib::ASF::Attribute guid = TagLib::ASF::Attribute::fromGuid(guidPayload);

    if(!check(unicode.type() == TagLib::ASF::Attribute::UnicodeType
                      && unicode.toString() == String("Unicode value"),
              "ASF Unicode attribute"))
        return false;
    if(!check(bytes.type() == TagLib::ASF::Attribute::BytesType
                      && bytes.toByteVector() == binaryPayload,
              "ASF byte-vector attribute"))
        return false;
    if(!check(boolean.type() == TagLib::ASF::Attribute::BoolType && boolean.toBool() == 1U,
              "ASF boolean attribute"))
        return false;
    if(!check(dword.type() == TagLib::ASF::Attribute::DWordType
                      && dword.toUInt() == std::numeric_limits<unsigned int>::max(),
              "ASF DWORD maximum"))
        return false;
    if(!check(qword.type() == TagLib::ASF::Attribute::QWordType
                      && qword.toULongLong() == std::numeric_limits<unsigned long long>::max(),
              "ASF QWORD maximum"))
        return false;
    if(!check(word.type() == TagLib::ASF::Attribute::WordType
                      && word.toUShort() == std::numeric_limits<unsigned short>::max(),
              "ASF WORD maximum"))
        return false;
    if(!check(guid.type() == TagLib::ASF::Attribute::GuidType
                      && guid.toByteVector() == guidPayload,
              "ASF GUID attribute"))
        return false;

    TagLib::ASF::Picture picture;
    picture.setMimeType("image/jpeg");
    picture.setType(TagLib::ASF::Picture::FrontCover);
    picture.setDescription("ASF cover");
    picture.setPicture(binaryPayload);
    TagLib::ASF::Attribute pictureAttribute(picture);
    if(!check(pictureAttribute.type() == TagLib::ASF::Attribute::BytesType
                      && pictureAttribute.toPicture().picture() == binaryPayload,
              "ASF picture attribute"))
        return false;

    std::filesystem::path destination;
    if(!copyFixture(fixtureRoot, temporaryRoot, "silence-1.wma", &destination))
        return false;
    {
        TagLib::ASF::File file(destination.string().c_str());
        if(!check(file.isValid() && file.tag() != nullptr, "ASF fixture and tag"))
            return false;
        auto *tag = file.tag();
        tag->setAttribute("TL-Test-Unicode", unicode);
        tag->setAttribute("TL-Test-Bytes", bytes);
        tag->setAttribute("TL-Test-Bool", boolean);
        tag->setAttribute("TL-Test-DWord", dword);
        tag->setAttribute("TL-Test-QWord", qword);
        tag->setAttribute("TL-Test-Word", word);
        tag->setAttribute("TL-Test-Guid", guid);
        tag->setAttribute("WM/Picture", pictureAttribute);
        TagLib::ASF::Attribute languageAttribute(unicode);
        languageAttribute.setLanguage(0x0409);
        languageAttribute.setStream(1);
        if(!check(languageAttribute.language() == 0x0409 && languageAttribute.stream() == 1,
                  "ASF attribute language and stream metadata"))
            return false;
        tag->setAttribute("TL-Test-Language", languageAttribute);
        tag->addAttribute("TL-Test-Multi", unicode);
        tag->addAttribute("TL-Test-Multi", TagLib::ASF::Attribute(String("Second value")));
        if(!check(file.save(), "ASF typed attributes save"))
            return false;
    }
    {
        TagLib::ASF::File file(destination.string().c_str());
        auto *tag = file.tag();
        if(!check(tag != nullptr, "ASF reopened tag"))
            return false;
        const auto unicodeValues = tag->attribute("TL-Test-Unicode");
        const auto byteValues = tag->attribute("TL-Test-Bytes");
        const auto boolValues = tag->attribute("TL-Test-Bool");
        const auto dwordValues = tag->attribute("TL-Test-DWord");
        const auto qwordValues = tag->attribute("TL-Test-QWord");
        const auto wordValues = tag->attribute("TL-Test-Word");
        const auto guidValues = tag->attribute("TL-Test-Guid");
        if(!check(unicodeValues.size() == 1U && byteValues.size() == 1U
                          && boolValues.size() == 1U && dwordValues.size() == 1U
                          && qwordValues.size() == 1U && wordValues.size() == 1U
                          && guidValues.size() == 1U,
                  "ASF typed attribute value counts"))
            return false;
        if(!check(unicodeValues.front().toString() == String("Unicode value"),
                  "ASF Unicode file round-trip"))
            return false;
        if(!check(byteValues.front().toByteVector() == binaryPayload,
                  "ASF binary file round-trip"))
            return false;
        if(!check(boolValues.front().toBool() == 1U
                          && dwordValues.front().toUInt()
                                  == std::numeric_limits<unsigned int>::max()
                          && qwordValues.front().toULongLong()
                                  == std::numeric_limits<unsigned long long>::max()
                          && wordValues.front().toUShort()
                                  == std::numeric_limits<unsigned short>::max(),
                  "ASF numeric attribute file round-trip"))
            return false;
        if(!check(guidValues.front().toByteVector() == guidPayload,
                  "ASF GUID file round-trip"))
            return false;
        const auto languageValues = tag->attribute("TL-Test-Language");
        if(!check(languageValues.size() == 1U && languageValues.front().language() == 0x0409
                          && languageValues.front().stream() == 1,
                  "ASF attribute language and stream file round-trip"))
            return false;
        const auto multiValues = tag->attribute("TL-Test-Multi");
        if(!check(multiValues.size() == 2U
                          && multiValues[0].toString() == String("Unicode value")
                          && multiValues[1].toString() == String("Second value"),
                  "ASF duplicate attribute values"))
            return false;
        const auto pictures = tag->attribute("WM/Picture");
        if(!check(!pictures.isEmpty() && pictures.front().toPicture().picture() == binaryPayload,
                  "ASF artwork file round-trip"))
            return false;
    }
    return true;
}

bool testXiphAndFlac(const std::filesystem::path &fixtureRoot,
                     const std::filesystem::path &temporaryRoot)
{
    TagLib::Ogg::XiphComment comment;
    comment.addField("ARTIST", "First artist", false);
    comment.addField("ARTIST", "Second artist", false);
    comment.addField("EMPTY", "", false);

    auto *commentPicture = new TagLib::FLAC::Picture();
    commentPicture->setType(TagLib::FLAC::Picture::FrontCover);
    commentPicture->setMimeType("image/png");
    commentPicture->setDescription("Xiph embedded picture");
    commentPicture->setWidth(640);
    commentPicture->setHeight(480);
    commentPicture->setColorDepth(24);
    commentPicture->setData(makePayload(4096U));
    comment.addPicture(commentPicture);

    TagLib::Ogg::XiphComment parsedComment(comment.render(false));
    const auto artistValues = parsedComment.fieldListMap().value("ARTIST");
    if(!check(artistValues.size() == 2U
                      && artistValues[0] == String("First artist")
                      && artistValues[1] == String("Second artist"),
              "Xiph duplicate comment fields"))
        return false;
    if(!check(!parsedComment.contains("EMPTY"), "Xiph empty field removal"))
        return false;
    const auto parsedPictures = parsedComment.pictureList();
    if(!check(parsedPictures.size() == 1U
                      && parsedPictures.front()->data() == makePayload(4096U),
              "Xiph embedded FLAC picture round-trip"))
        return false;

    const ByteVector unknownPayload = makePayload(257U);
    TagLib::FLAC::UnknownMetadataBlock unknown(7, unknownPayload);
    if(!check(unknown.code() == 7 && unknown.data() == unknownPayload
                      && unknown.render() == unknownPayload,
              "FLAC unknown metadata block preservation"))
        return false;
    unknown.setCode(6);
    unknown.setData(ByteVector());
    if(!check(unknown.code() == 6 && unknown.data().isEmpty() && unknown.render().isEmpty(),
              "FLAC empty unknown metadata block"))
        return false;

    const ByteVector artworkPayload = makePayload(kLargeArtworkBytes);
    TagLib::FLAC::Picture picture;
    picture.setType(TagLib::FLAC::Picture::FrontCover);
    picture.setMimeType("image/jpeg");
    picture.setDescription("Declared JPEG with opaque test payload");
    picture.setWidth(1920);
    picture.setHeight(1080);
    picture.setColorDepth(24);
    picture.setNumColors(0);
    picture.setData(artworkPayload);
    TagLib::FLAC::Picture parsedPicture;
    if(!check(parsedPicture.parse(picture.render()), "FLAC picture metadata parse"))
        return false;
    if(!check(parsedPicture.mimeType() == String("image/jpeg")
                      && parsedPicture.width() == 1920 && parsedPicture.height() == 1080
                      && parsedPicture.colorDepth() == 24
                      && parsedPicture.data() == artworkPayload,
              "FLAC picture dimensions, MIME, and large payload"))
        return false;

    TagLib::FLAC::Picture emptyPicture;
    emptyPicture.setMimeType("image/png");
    emptyPicture.setWidth(0);
    emptyPicture.setHeight(0);
    emptyPicture.setData(ByteVector());
    if(!check(emptyPicture.data().isEmpty() && emptyPicture.mimeType() == String("image/png"),
              "FLAC empty artwork payload and metadata"))
        return false;

    std::filesystem::path destination;
    if(!copyFixture(fixtureRoot, temporaryRoot, "silence-44-s.flac", &destination))
        return false;
    const String xml("<BWFXML><IXML_VERSION>1.6</IXML_VERSION></BWFXML>");
    const ByteVector bext("FLAC BEXT payload");
    const ByteVector addedPicturePayload = makePayload(8192U);
    ByteVector originalPicturePayload;
    String originalPictureMimeType;
    String originalPictureDescription;
    TagLib::FLAC::Picture::Type originalPictureType = TagLib::FLAC::Picture::Other;
    int originalPictureWidth = 0;
    int originalPictureHeight = 0;
    int originalPictureColorDepth = 0;
    int originalPictureNumColors = 0;
    {
        TagLib::FLAC::File file(destination.string().c_str());
        if(!check(file.isValid(), "FLAC metadata fixture validity"))
            return false;
        const auto originalPictures = file.pictureList();
        if(!check(originalPictures.size() == 1U,
                  "FLAC fixture pre-existing picture"))
            return false;
        originalPicturePayload = originalPictures.front()->data();
        originalPictureMimeType = originalPictures.front()->mimeType();
        originalPictureDescription = originalPictures.front()->description();
        originalPictureType = originalPictures.front()->type();
        originalPictureWidth = originalPictures.front()->width();
        originalPictureHeight = originalPictures.front()->height();
        originalPictureColorDepth = originalPictures.front()->colorDepth();
        originalPictureNumColors = originalPictures.front()->numColors();

        auto *filePicture = new TagLib::FLAC::Picture();
        filePicture->setType(TagLib::FLAC::Picture::FrontCover);
        filePicture->setMimeType("image/png");
        filePicture->setDescription("FLAC file artwork");
        filePicture->setWidth(64);
        filePicture->setHeight(64);
        filePicture->setColorDepth(24);
        filePicture->setData(addedPicturePayload);
        file.addPicture(filePicture);
        file.setiXMLData(xml);
        file.setBEXTData(bext);
        if(!check(file.save(), "FLAC picture, BEXT, and iXML save"))
            return false;
    }
    {
        TagLib::FLAC::File file(destination.string().c_str());
        const auto filePictures = file.pictureList();
        bool preservedOriginalPicture = false;
        bool preservedAddedPicture = false;
        for(const auto *picture : filePictures) {
            if(picture->data() == originalPicturePayload
                    && picture->mimeType() == originalPictureMimeType
                    && picture->description() == originalPictureDescription
                    && picture->type() == originalPictureType
                    && picture->width() == originalPictureWidth
                    && picture->height() == originalPictureHeight
                    && picture->colorDepth() == originalPictureColorDepth
                    && picture->numColors() == originalPictureNumColors) {
                preservedOriginalPicture = true;
            }
            if(picture->data() == addedPicturePayload
                    && picture->mimeType() == String("image/png")
                    && picture->description() == String("FLAC file artwork")
                    && picture->width() == 64 && picture->height() == 64
                    && picture->colorDepth() == 24) {
                preservedAddedPicture = true;
            }
        }
        if(!check(file.isValid() && filePictures.size() == 2U
                          && preservedOriginalPicture && preservedAddedPicture,
                  "FLAC original and added picture preservation"))
            return false;
        if(!check(file.hasiXMLData() && file.iXMLData() == xml
                          && file.hasBEXTData() && file.BEXTData() == bext,
                  "FLAC BEXT and iXML file round-trip"))
            return false;
    }
    return true;
}

bool testMp4ItemsAndFile(const std::filesystem::path &fixtureRoot,
                         const std::filesystem::path &temporaryRoot)
{
    using Item = TagLib::MP4::Item;
    const Item emptyItem;
    if(!check(emptyItem.type() == Item::Type::Void && !emptyItem.isValid(),
              "MP4 empty void item"))
        return false;
    if(!check(Item(true).type() == Item::Type::Bool && Item(true).toBool(), "MP4 boolean item"))
        return false;
    if(!check(Item(-123).type() == Item::Type::Int && Item(-123).toInt() == -123,
              "MP4 signed integer item"))
        return false;
    if(!check(Item(static_cast<unsigned char>(255U)).type() == Item::Type::Byte
                      && Item(static_cast<unsigned char>(255U)).toByte() == 255U,
              "MP4 byte item"))
        return false;
    if(!check(Item(std::numeric_limits<unsigned int>::max()).type() == Item::Type::UInt
                      && Item(std::numeric_limits<unsigned int>::max()).toUInt()
                              == std::numeric_limits<unsigned int>::max(),
              "MP4 unsigned integer maximum"))
        return false;
    if(!check(Item(std::numeric_limits<long long>::max()).type() == Item::Type::LongLong
                      && Item(std::numeric_limits<long long>::max()).toLongLong()
                              == std::numeric_limits<long long>::max(),
              "MP4 64-bit integer maximum"))
        return false;
    const Item pair(3, 9);
    if(!check(pair.type() == Item::Type::IntPair && pair.toIntPair().first == 3
                      && pair.toIntPair().second == 9,
              "MP4 integer pair item"))
        return false;

    TagLib::StringList strings;
    strings.append("one");
    strings.append("two");
    const Item stringItem(strings);
    if(!check(stringItem.type() == Item::Type::StringList
                      && stringItem.toStringList() == strings,
              "MP4 string-list item"))
        return false;

    TagLib::ByteVectorList byteVectors;
    byteVectors.append(makePayload(32U));
    byteVectors.append(ByteVector());
    const Item byteVectorItem(byteVectors);
    if(!check(byteVectorItem.type() == Item::Type::ByteVectorList
                      && byteVectorItem.toByteVectorList() == byteVectors,
              "MP4 byte-vector-list item"))
        return false;

    TagLib::MP4::CoverArtList coverArts;
    coverArts.append(TagLib::MP4::CoverArt(TagLib::MP4::CoverArt::PNG, makePayload(2048U)));
    coverArts.append(TagLib::MP4::CoverArt(TagLib::MP4::CoverArt::JPEG, ByteVector()));
    const Item coverArtItem(coverArts);
    if(!check(coverArtItem.type() == Item::Type::CoverArtList
                      && coverArtItem.toCoverArtList().size() == 2U
                      && coverArtItem.toCoverArtList()[0].data() == makePayload(2048U),
              "MP4 cover-art-list item"))
        return false;

    const TagLib::MP4::Stem stem(makePayload(127U));
    const Item stemItem(stem);
    if(!check(stemItem.type() == Item::Type::Stem
                      && stemItem.toStem().data() == makePayload(127U),
              "MP4 STEM item"))
        return false;

    std::filesystem::path destination;
    if(!copyFixture(fixtureRoot, temporaryRoot, "no-tags.m4a", &destination))
        return false;
    const ByteVector savedCover = makePayload(8192U);
    {
        TagLib::MP4::File file(destination.string().c_str());
        if(!check(file.isValid() && file.tag() != nullptr, "MP4 fixture and tag"))
            return false;
        TagLib::MP4::CoverArtList fileCover;
        fileCover.append(TagLib::MP4::CoverArt(TagLib::MP4::CoverArt::PNG, savedCover));
        file.tag()->setItem("covr", Item(fileCover));
        file.setNeroChapters(TagLib::MP4::ChapterList{
                TagLib::MP4::Chapter("Nero chapter", 0)});
        file.setQtChapters(TagLib::MP4::ChapterList{
                TagLib::MP4::Chapter("QuickTime chapter", 1000)});
        if(!check(file.save(), "MP4 items and chapters save"))
            return false;
    }
    {
        TagLib::MP4::File file(destination.string().c_str());
        if(!check(file.isValid() && file.tag() != nullptr, "MP4 reopened file and tag"))
            return false;
        const auto storedCover = file.tag()->item("covr").toCoverArtList();
        if(!check(storedCover.size() == 1U && storedCover.front().data() == savedCover,
                  "MP4 cover-art file round-trip"))
            return false;
        if(!check(file.neroChapters().size() == 1U
                          && file.neroChapters().front().title() == String("Nero chapter"),
                  "MP4 Nero chapter file round-trip"))
            return false;
        if(!check(file.qtChapters().size() == 1U
                          && file.qtChapters().front().title() == String("QuickTime chapter"),
                  "MP4 QuickTime chapter file round-trip"))
            return false;

        TagLib::MP4::Atoms atoms(&file);
        if(!check(!atoms.atoms().isEmpty() && atoms.find("moov") != nullptr,
                  "MP4 root atom tree"))
            return false;
    }
    return true;
}

bool testWavRiff(const std::filesystem::path &fixtureRoot,
                 const std::filesystem::path &temporaryRoot)
{
    std::filesystem::path destination;
    if(!copyFixture(fixtureRoot, temporaryRoot, "empty.wav", &destination))
        return false;
    const String xml("<BWFXML><IXML_VERSION>1.6</IXML_VERSION></BWFXML>");
    const ByteVector bext("bext payload byte");
    {
        TagLib::RIFF::WAV::File file(destination.string().c_str());
        if(!check(file.isValid(), "WAV fixture validity"))
            return false;
        file.setiXMLData(xml);
        file.setBEXTData(bext);
        if(!check(file.save(), "WAV BEXT and iXML save"))
            return false;
    }
    {
        TagLib::RIFF::WAV::File file(destination.string().c_str());
        if(!check(file.isValid() && file.hasiXMLData() && file.hasBEXTData()
                          && file.iXMLData() == xml && file.BEXTData() == bext,
                  "WAV BEXT and iXML round-trip"))
            return false;
    }
    {
        TagLib::FileStream stream(destination.string().c_str());
        taglib_android::internal::InspectableWavFile file(
                &stream, TagLib::AudioProperties::Fast);
        if(!check(file.isValid() && file.inspectedChunkCount() > 0U,
                  "RIFF chunk inspector initialization"))
            return false;
        bool foundBext = false;
        bool foundIXml = false;
        for(unsigned int index = 0; index < file.inspectedChunkCount(); ++index) {
            const ByteVector name = file.inspectedChunkName(index);
            const auto offset = file.inspectedChunkOffset(index);
            const auto dataSize = file.inspectedChunkDataSize(index);
            if(name == ByteVector("bext")) {
                foundBext = offset >= static_cast<TagLib::offset_t>(12)
                        && dataSize == static_cast<TagLib::offset_t>(bext.size())
                        && file.inspectedChunkPadding(index) == 1U
                        && file.readInspectedChunkData(index) == bext;
            }
            if(name == ByteVector("iXML")) {
                const ByteVector xmlBytes(xml.toCString(true));
                foundIXml = offset >= static_cast<TagLib::offset_t>(12)
                        && dataSize == static_cast<TagLib::offset_t>(xmlBytes.size())
                        && file.readInspectedChunkData(index) == xmlBytes;
            }
        }
        if(!check(foundBext && foundIXml, "RIFF chunk offsets, lengths, padding, and raw data"))
            return false;
    }
    return true;
}

bool testDsdiffDiin(const std::filesystem::path &fixtureRoot,
                    const std::filesystem::path &temporaryRoot)
{
    std::filesystem::path destination;
    if(!copyFixture(fixtureRoot, temporaryRoot, "empty10ms.dff", &destination))
        return false;
    {
        TagLib::DSDIFF::File file(destination.string().c_str());
        if(!check(file.isValid() && !file.hasDIINTag(), "DSDIFF chunked fixture validity"))
            return false;
        auto *tag = file.DIINTag(true);
        if(!check(tag != nullptr, "DSDIFF DIIN tag creation"))
            return false;
        tag->setArtist("DIIN Artist");
        tag->setTitle("DIIN Title");
        tag->setAlbum("unsupported field");
        if(!check(file.save(), "DSDIFF DIIN save"))
            return false;
    }
    {
        TagLib::DSDIFF::File file(destination.string().c_str());
        auto *tag = file.DIINTag(false);
        if(!check(file.isValid() && file.hasDIINTag() && tag != nullptr,
                  "DSDIFF DIIN reopened tag"))
            return false;
        if(!check(tag->artist() == String("DIIN Artist") && tag->title() == String("DIIN Title"),
                  "DSDIFF DIIN supported fields round-trip"))
            return false;
        if(!check(tag->album().isEmpty() && tag->comment().isEmpty() && tag->genre().isEmpty()
                          && tag->year() == 0U && tag->track() == 0U,
                  "DSDIFF DIIN unsupported fields remain empty"))
            return false;
    }
    return true;
}

bool testMatroskaStructures(const std::filesystem::path &fixtureRoot,
                            const std::filesystem::path &temporaryRoot)
{
    std::filesystem::path destination;
    if(!copyFixture(fixtureRoot, temporaryRoot, "no-tags.mka", &destination))
        return false;
    const ByteVector binaryTagPayload = makePayload(4096U);
    {
        TagLib::Matroska::File file(destination.string().c_str());
        if(!check(file.isValid(), "Matroska fixture validity"))
            return false;
        auto *tag = file.tag(true);
        if(!check(tag != nullptr, "Matroska tag creation"))
            return false;
        tag->setTitle("Complex Matroska title");
        tag->addSimpleTag(TagLib::Matroska::SimpleTag(
                "CUSTOM-TEXT", String("tag value"),
                TagLib::Matroska::SimpleTag::TargetTypeValue::Track, "eng", true, 1));
        tag->addSimpleTag(TagLib::Matroska::SimpleTag(
                "CUSTOM-BINARY", binaryTagPayload,
                TagLib::Matroska::SimpleTag::TargetTypeValue::Track, "und", false, 1));

        auto *attachments = file.attachments(true);
        if(!check(attachments != nullptr, "Matroska attachment collection creation"))
            return false;
        attachments->addAttachedFile(TagLib::Matroska::AttachedFile(
                makePayload(8192U), "cover.bin", "application/octet-stream", 987654321ULL,
                "Opaque attachment"));

        TagLib::List<TagLib::Matroska::Chapter::Display> displays;
        displays.append(TagLib::Matroska::Chapter::Display("Chapter One", "eng"));
        TagLib::List<TagLib::Matroska::Chapter> chapters;
        chapters.append(TagLib::Matroska::Chapter(0ULL, 1000000000ULL, displays, 123ULL, false));
        auto *chapterContainer = file.chapters(true);
        if(!check(chapterContainer != nullptr, "Matroska chapter collection creation"))
            return false;
        chapterContainer->addChapterEdition(
                TagLib::Matroska::ChapterEdition(chapters, true, false, 456ULL));
        if(!check(file.save(), "Matroska tags, chapters, and attachments save"))
            return false;
    }
    {
        TagLib::Matroska::File file(destination.string().c_str());
        auto *tag = file.tag(false);
        auto *attachments = file.attachments(false);
        auto *chapters = file.chapters(false);
        if(!check(file.isValid() && tag != nullptr && attachments != nullptr && chapters != nullptr,
                  "Matroska complex structures reopened"))
            return false;
        if(!check(tag->title() == String("Complex Matroska title"),
                  "Matroska generic tag round-trip"))
            return false;
        bool foundText = false;
        bool foundBinary = false;
        for(const auto &simpleTag : tag->simpleTagsList()) {
            if(simpleTag.name() == String("CUSTOM-TEXT"))
                foundText = simpleTag.toString() == String("tag value");
            if(simpleTag.name() == String("CUSTOM-BINARY"))
                foundBinary = simpleTag.toByteVector() == binaryTagPayload
                        && simpleTag.type() == TagLib::Matroska::SimpleTag::BinaryType;
        }
        if(!check(foundText && foundBinary, "Matroska text and binary simple tags"))
            return false;
        const auto &files = attachments->attachedFileList();
        if(!check(files.size() == 1U && files.front().fileName() == String("cover.bin")
                          && files.front().data() == makePayload(8192U),
                  "Matroska attachment metadata and payload"))
            return false;
        const auto &editions = chapters->chapterEditionList();
        if(!check(editions.size() == 1U && editions.front().isDefault()
                          && editions.front().chapterList().size() == 1U
                          && editions.front().chapterList().front().displayList().size() == 1U
                          && editions.front().chapterList().front().displayList().front().string()
                                  == String("Chapter One"),
                  "Matroska chapter edition round-trip"))
            return false;
    }

    // Exercise the detached snapshots injected into the pinned TagLib build for production and tests.
    {
        TagLib::Matroska::File file((fixtureRoot / "no-tags.mka").string().c_str());
        if(!check(file.isValid(), "Matroska snapshot fixture validity"))
            return false;
        const auto tracks = file.trackInfoList();
        const auto elements = file.ebmlElementInfoList();
        if(!check(!tracks.isEmpty() && !elements.isEmpty(),
                  "Matroska track and EBML snapshots"))
            return false;
        bool codecOk = false;
        bool channelCountOk = false;
        const String codecId = tracks.front().value("codecId").toString(&codecOk);
        const auto channelCount = tracks.front().value("audioChannels")
                                          .toULongLong(&channelCountOk);
        if(!check(codecOk && codecId == String("A_MPEG/L3")
                          && channelCountOk && channelCount == 2ULL,
                  "Matroska track snapshot decoded fields"))
            return false;
        if(!check(elements.front().contains("elementId")
                          && elements.front().contains("offset")
                          && elements.front().contains("headerSize")
                          && elements.front().contains("dataSize")
                          && elements.front().contains("totalSize"),
                  "Matroska EBML element snapshot fields"))
            return false;
    }
    {
        TagLib::Matroska::File file((fixtureRoot / "tags-before-cues.mkv").string().c_str());
        if(!check(file.isValid(), "Matroska indexed fixture validity"))
            return false;
        const auto cuePoints = file.cuePointInfoList();
        const auto seekEntries = file.seekHeadEntryInfoList();
        if(!check(!cuePoints.isEmpty() && !seekEntries.isEmpty(),
                  "Matroska cue and SeekHead snapshots"))
            return false;
        if(!check(cuePoints.front().contains("timeTicks")
                          && cuePoints.front().contains("positions")
                          && seekEntries.front().contains("elementId")
                          && seekEntries.front().contains("relativePosition"),
                  "Matroska cue and SeekHead snapshot fields"))
            return false;
    }
    return true;
}

} // namespace

int main(int argc, char **argv)
{
    if(argc != 3) {
        std::cerr << "usage: taglib_android_complex_structures <fixture-dir> <temporary-dir>\n";
        return 2;
    }

    const std::filesystem::path fixtureRoot(argv[1]);
    const std::filesystem::path temporaryRoot(argv[2]);
    std::error_code error;
    std::filesystem::remove_all(temporaryRoot, error);
    error.clear();
    std::filesystem::create_directories(temporaryRoot, error);
    if(error) {
        std::cerr << "unable to create complex-structure temporary directory: "
                  << error.message() << '\n';
        return 2;
    }

    const bool passed = testId3v1(fixtureRoot, temporaryRoot)
            && testId3v2(fixtureRoot, temporaryRoot)
            && testApeItems()
            && testAsfAttributes(fixtureRoot, temporaryRoot)
            && testXiphAndFlac(fixtureRoot, temporaryRoot)
            && testMp4ItemsAndFile(fixtureRoot, temporaryRoot)
            && testWavRiff(fixtureRoot, temporaryRoot)
            && testDsdiffDiin(fixtureRoot, temporaryRoot)
            && testMatroskaStructures(fixtureRoot, temporaryRoot);

    if(!passed)
        return 1;
    std::cout << "Complex metadata structure regressions passed.\n";
    return 0;
}
