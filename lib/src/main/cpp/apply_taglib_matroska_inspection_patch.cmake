# Add narrowly scoped, read-only Matroska track/cue/seek/EBML snapshots to the
# pinned TagLib 2.3.2 parser. This patch never exposes live EBML objects.

function(taglib_android_inspection_replace VAR FILE OLD NEW LABEL)
    string(FIND "${${VAR}}" "${OLD}" _position)
    if(_position EQUAL -1)
        message(FATAL_ERROR "TagLib 2.3.2 ${LABEL} block changed in ${FILE}; refusing an unsafe Matroska inspection patch.")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _updated "${${VAR}}")
    set(${VAR} "${_updated}" PARENT_SCOPE)
endfunction()

set(_element_header "${taglib_SOURCE_DIR}/taglib/matroska/ebml/ebmlelement.h")
set(_element_source "${taglib_SOURCE_DIR}/taglib/matroska/ebml/ebmlelement.cpp")
set(_tracks_header "${taglib_SOURCE_DIR}/taglib/matroska/ebml/ebmlmksegment.h")
set(_tracks_source "${taglib_SOURCE_DIR}/taglib/matroska/ebml/ebmlmksegment.cpp")
set(_file_header "${taglib_SOURCE_DIR}/taglib/matroska/matroskafile.h")
set(_file_source "${taglib_SOURCE_DIR}/taglib/matroska/matroskafile.cpp")
foreach(_file IN ITEMS "${_element_header}" "${_element_source}" "${_tracks_header}" "${_tracks_source}" "${_file_header}" "${_file_source}")
    if(NOT EXISTS "${_file}")
        message(FATAL_ERROR "TagLib 2.3.2 Matroska inspection source was not found: ${_file}")
    endif()
endforeach()

file(READ "${_element_header}" _eh)
file(READ "${_element_source}" _ec)
file(READ "${_tracks_header}" _th)
file(READ "${_tracks_source}" _tc)
file(READ "${_file_header}" _fh)
file(READ "${_file_source}" _fc)

if(_eh MATCHES "MkTrackNumber" AND _th MATCHES "parseTrackInfoList" AND _fh MATCHES "cuePointInfoList" AND _fc MATCHES "Matroska::File::ebmlElementInfoList")
    message(STATUS "TagLib-Android Matroska track/cue/seek/EBML inspection accessors are already applied.")
else()
    if(_eh MATCHES "MkTrackNumber" OR _th MATCHES "parseTrackInfoList" OR _fh MATCHES "cuePointInfoList" OR _fc MATCHES "Matroska::File::ebmlElementInfoList")
        message(FATAL_ERROR "A partial TagLib-Android Matroska inspection patch was detected; refusing to continue.")
    endif()

    taglib_android_inspection_replace(_eh "${_element_header}"
        [=[        MkTrackEntry              = 0xAE,
        MkCodecID                 = 0x86,]=]
        [=[        MkTrackEntry              = 0xAE,
        MkTrackNumber             = 0xD7,
        MkTrackEntryUID           = 0x73C5,
        MkTrackType               = 0x83,
        MkFlagEnabled             = 0xB9,
        MkFlagDefault             = 0x88,
        MkFlagForced              = 0x55AA,
        MkDefaultDuration         = 0x23E383,
        MkTrackName               = 0x536E,
        MkTrackLanguage           = 0x22B59C,
        MkCodecDelay              = 0x56AA,
        MkSeekPreRoll             = 0x56BB,
        MkVideo                   = 0xE0,
        MkPixelWidth              = 0xB0,
        MkPixelHeight             = 0xBA,
        MkDisplayWidth            = 0x54B0,
        MkDisplayHeight           = 0x54BA,
        MkDisplayUnit             = 0x54B2,
        MkOutputSamplingFrequency = 0x78B5,
        MkCodecPrivate            = 0x63A2,
        MkCodecID                 = 0x86,]=]
        "Matroska track element IDs")

    taglib_android_inspection_replace(_eh "${_element_header}"
        [=[    template <> struct GetElementTypeById<Element::Id::MkTrackEntry> { using type = MasterElement; };
    template <> struct GetElementTypeById<Element::Id::MkAudio> { using type = MasterElement; };]=]
        [=[    template <> struct GetElementTypeById<Element::Id::MkTrackEntry> { using type = MasterElement; };
    template <> struct GetElementTypeById<Element::Id::MkTrackNumber> { using type = UIntElement; };
    template <> struct GetElementTypeById<Element::Id::MkTrackEntryUID> { using type = UIntElement; };
    template <> struct GetElementTypeById<Element::Id::MkTrackType> { using type = UIntElement; };
    template <> struct GetElementTypeById<Element::Id::MkFlagEnabled> { using type = UIntElement; };
    template <> struct GetElementTypeById<Element::Id::MkFlagDefault> { using type = UIntElement; };
    template <> struct GetElementTypeById<Element::Id::MkFlagForced> { using type = UIntElement; };
    template <> struct GetElementTypeById<Element::Id::MkDefaultDuration> { using type = UIntElement; };
    template <> struct GetElementTypeById<Element::Id::MkTrackName> { using type = UTF8StringElement; };
    template <> struct GetElementTypeById<Element::Id::MkTrackLanguage> { using type = Latin1StringElement; };
    template <> struct GetElementTypeById<Element::Id::MkCodecDelay> { using type = UIntElement; };
    template <> struct GetElementTypeById<Element::Id::MkSeekPreRoll> { using type = UIntElement; };
    template <> struct GetElementTypeById<Element::Id::MkVideo> { using type = MasterElement; };
    template <> struct GetElementTypeById<Element::Id::MkPixelWidth> { using type = UIntElement; };
    template <> struct GetElementTypeById<Element::Id::MkPixelHeight> { using type = UIntElement; };
    template <> struct GetElementTypeById<Element::Id::MkDisplayWidth> { using type = UIntElement; };
    template <> struct GetElementTypeById<Element::Id::MkDisplayHeight> { using type = UIntElement; };
    template <> struct GetElementTypeById<Element::Id::MkDisplayUnit> { using type = UIntElement; };
    template <> struct GetElementTypeById<Element::Id::MkOutputSamplingFrequency> { using type = FloatElement; };
    template <> struct GetElementTypeById<Element::Id::MkCodecPrivate> { using type = DeferredBinaryElement; };
    template <> struct GetElementTypeById<Element::Id::MkAudio> { using type = MasterElement; };]=]
        "Matroska track element type mappings")

    taglib_android_inspection_replace(_ec "${_element_source}"
        [=[    RETURN_ELEMENT_FOR_CASE(Id::MkTrackEntry);
    RETURN_ELEMENT_FOR_CASE(Id::MkAudio);]=]
        [=[    RETURN_ELEMENT_FOR_CASE(Id::MkTrackEntry);
    RETURN_ELEMENT_FOR_CASE(Id::MkTrackNumber);
    RETURN_ELEMENT_FOR_CASE(Id::MkTrackEntryUID);
    RETURN_ELEMENT_FOR_CASE(Id::MkTrackType);
    RETURN_ELEMENT_FOR_CASE(Id::MkFlagEnabled);
    RETURN_ELEMENT_FOR_CASE(Id::MkFlagDefault);
    RETURN_ELEMENT_FOR_CASE(Id::MkFlagForced);
    RETURN_ELEMENT_FOR_CASE(Id::MkDefaultDuration);
    RETURN_ELEMENT_FOR_CASE(Id::MkTrackName);
    RETURN_ELEMENT_FOR_CASE(Id::MkTrackLanguage);
    RETURN_ELEMENT_FOR_CASE(Id::MkCodecDelay);
    RETURN_ELEMENT_FOR_CASE(Id::MkSeekPreRoll);
    RETURN_ELEMENT_FOR_CASE(Id::MkVideo);
    RETURN_ELEMENT_FOR_CASE(Id::MkPixelWidth);
    RETURN_ELEMENT_FOR_CASE(Id::MkPixelHeight);
    RETURN_ELEMENT_FOR_CASE(Id::MkDisplayWidth);
    RETURN_ELEMENT_FOR_CASE(Id::MkDisplayHeight);
    RETURN_ELEMENT_FOR_CASE(Id::MkDisplayUnit);
    RETURN_ELEMENT_FOR_CASE(Id::MkOutputSamplingFrequency);
    RETURN_ELEMENT_FOR_CASE(Id::MkCodecPrivate);
    RETURN_ELEMENT_FOR_CASE(Id::MkAudio);]=]
        "Matroska track element factory cases")

    taglib_android_inspection_replace(_th "${_tracks_header}"
        [=[#include "taglib.h"]=]
        [=[#include "taglib.h"
#include "tvariant.h"]=]
        "Matroska segment snapshot includes")
    taglib_android_inspection_replace(_th "${_tracks_header}"
        [=[      void parseTracks(Matroska::Properties *properties) const;
      String parseSegmentTitle() const;]=]
        [=[      void parseTracks(Matroska::Properties *properties) const;
      List<VariantMap> parseTrackInfoList() const;
      const List<VariantMap> &elementInfoList() const;
      bool elementInfoComplete() const;
      String parseSegmentTitle() const;]=]
        "Matroska segment inspection methods")
    taglib_android_inspection_replace(_th "${_tracks_header}"
        [=[      std::unique_ptr<MkTracks> tracks;
    };]=]
        [=[      std::unique_ptr<MkTracks> tracks;
      List<VariantMap> parsedElementInfo;
      bool parsedElementInfoComplete = false;
    };]=]
        "Matroska segment inspection storage")

    taglib_android_inspection_replace(_fh "${_file_header}"
        [=[#include "matroskawritestyle.h"]=]
        [=[#include "matroskawritestyle.h"
#include "tvariant.h"]=]
        "Matroska file inspection include")
    taglib_android_inspection_replace(_fh "${_file_header}"
        [=[    Chapters *chapters(bool create = false) const;

    /*!
     * Returns whether or not the given \a stream]=]
        [=[    Chapters *chapters(bool create = false) const;

    // Detached, read-only snapshots. No TagLib-owned EBML object escapes the file.
    List<VariantMap> trackInfoList() const;
    List<VariantMap> cuePointInfoList() const;
    List<VariantMap> seekHeadEntryInfoList() const;
    List<VariantMap> ebmlElementInfoList() const;
    bool ebmlElementSnapshotComplete() const;

    /*!
     * Returns whether or not the given \a stream]=]
        "Matroska file inspection declarations")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[#include "ebmlmksegment.h"

#include <algorithm>]=]
        [=[#include "ebmlmksegment.h"

#include <algorithm>
#include <limits>
#include <set>

#include "ebmlelement.h"
#include "ebmlmasterelement.h"
#include "ebmluintelement.h"
#include "ebmlfloatelement.h"
#include "ebmlbinaryelement.h"
#include "ebmldeferredbinaryelement.h"
#include "ebmlstringelement.h"
#include "ebmlvoidelement.h"]=]
        "Matroska segment inspection implementation includes")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[namespace {

template <EBML::Element::Id Id, typename ElementType>]=]
        [=[namespace {

const EBML::UIntElement *uintChild(const EBML::MasterElement &parent, EBML::Element::Id id)
{
  for(const auto &child : parent) {
    if(child->getId() == id)
      return dynamic_cast<const EBML::UIntElement *>(child.get());
  }
  return nullptr;
}

const EBML::FloatElement *floatChild(const EBML::MasterElement &parent, EBML::Element::Id id)
{
  for(const auto &child : parent) {
    if(child->getId() == id)
      return dynamic_cast<const EBML::FloatElement *>(child.get());
  }
  return nullptr;
}

const EBML::StringElement *stringChild(const EBML::MasterElement &parent, EBML::Element::Id id)
{
  for(const auto &child : parent) {
    if(child->getId() == id)
      return dynamic_cast<const EBML::StringElement *>(child.get());
  }
  return nullptr;
}

int elementPayloadKind(const EBML::Element &element)
{
  if(dynamic_cast<const EBML::MasterElement *>(&element)) return 0;
  if(dynamic_cast<const EBML::UIntElement *>(&element)) return 1;
  if(dynamic_cast<const EBML::FloatElement *>(&element)) return 2;
  if(dynamic_cast<const EBML::StringElement *>(&element)) return 3;
  if(dynamic_cast<const EBML::DeferredBinaryElement *>(&element)) return 5;
  if(dynamic_cast<const EBML::BinaryElement *>(&element)) return 4;
  if(dynamic_cast<const EBML::VoidElement *>(&element)) return 6;
  return 7;
}

bool checkedOffsetAdd(offset_t left, offset_t right, offset_t *result)
{
  if(result == nullptr || left < 0 || right < 0
     || right > std::numeric_limits<offset_t>::max() - left)
    return false;
  *result = left + right;
  return true;
}

void appendElementTree(const EBML::Element &element, offset_t offset, int depth,
                       unsigned int parentId, bool childrenParsed,
                       List<VariantMap> *result,
                       std::set<std::pair<offset_t, unsigned int>> *seen,
                       bool *complete)
{
  if(result == nullptr || seen == nullptr || complete == nullptr)
    return;
  if(result->size() >= 50000U || depth > 64) {
    *complete = false;
    return;
  }
  const auto id = static_cast<unsigned int>(element.getId());
  const offset_t headerSize = element.headSize();
  const offset_t dataSize = element.getDataSize();
  const offset_t totalSize = element.getSize();
  offset_t elementEnd = 0;
  if(offset < 0 || headerSize < 1 || dataSize < 0 || totalSize < headerSize
     || !checkedOffsetAdd(offset, totalSize, &elementEnd)) {
    *complete = false;
    return;
  }
  if(!seen->insert({offset, id}).second) {
    *complete = false;
    return;
  }

  const int payloadKind = elementPayloadKind(element);
  const bool binaryPayloadReadable = (payloadKind == 4 || payloadKind == 5)
      && id != static_cast<unsigned int>(EBML::Element::Id::MkAttachedFileData);
  VariantMap record;
  record.insert("elementId", id);
  record.insert("offset", static_cast<long long>(offset));
  record.insert("headerSize", static_cast<long long>(headerSize));
  record.insert("dataSize", static_cast<long long>(dataSize));
  record.insert("totalSize", static_cast<long long>(totalSize));
  record.insert("idLengthBytes", EBML::idSize(element.getId()));
  record.insert("sizeLengthBytes", element.getSizeLength());
  record.insert("hasUnknownSize", element.hasUnknownSize());
  record.insert("binaryPayloadReadable", binaryPayloadReadable);
  record.insert("depth", depth);
  record.insert("parentElementId", parentId);
  record.insert("payloadKind", payloadKind);
  const bool scalarDecoded = dynamic_cast<const EBML::UIntElement *>(&element) != nullptr
      || dynamic_cast<const EBML::FloatElement *>(&element) != nullptr
      || dynamic_cast<const EBML::StringElement *>(&element) != nullptr;
  const bool masterDecoded = childrenParsed
      && dynamic_cast<const EBML::MasterElement *>(&element) != nullptr;
  record.insert("valueDecoded", scalarDecoded || masterDecoded);
  if(const auto value = dynamic_cast<const EBML::UIntElement *>(&element))
    record.insert("unsignedValue", value->getValue());
  if(const auto value = dynamic_cast<const EBML::FloatElement *>(&element))
    record.insert("floatingValue", value->getValueAsDouble());
  if(const auto value = dynamic_cast<const EBML::StringElement *>(&element))
    record.insert("stringValue", value->getValue());
  // Binary payloads are deliberately never copied into this structural snapshot.
  record.insert("payloadBytesExposed", false);
  result->append(record);

  const auto master = dynamic_cast<const EBML::MasterElement *>(&element);
  if(!master || !childrenParsed)
    return;
  offset_t childOffset = 0;
  if(!checkedOffsetAdd(offset, headerSize, &childOffset)) {
    *complete = false;
    return;
  }
  for(const auto &child : *master) {
    const offset_t childSize = child->getSize();
    if(childSize < 0 || childOffset > elementEnd || childSize > elementEnd - childOffset) {
      *complete = false;
      return;
    }
    appendElementTree(*child, childOffset, depth + 1, id, true, result, seen, complete);
    if(!checkedOffsetAdd(childOffset, childSize, &childOffset)) {
      *complete = false;
      return;
    }
  }
  if(childOffset != elementEnd)
    *complete = false;
}

template <EBML::Element::Id Id, typename ElementType>]=]
        "Matroska EBML snapshot helpers")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[bool EBML::MkSegment::readLimited(File &file, offset_t scanLimit)
{
  const offset_t filePos = file.tell();]=]
        [=[bool EBML::MkSegment::readLimited(File &file, offset_t scanLimit)
{
  parsedElementInfo.clear();
  parsedElementInfoComplete = scanLimit >= dataSize;
  std::set<std::pair<offset_t, unsigned int>> seenElementOffsets;
  appendElementTree(*this, offset, 0, 0, false, &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
  const offset_t filePos = file.tell();]=]
        "Matroska EBML snapshot initialization")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[  while((element = findNextElement(file, maxOffset, maxScanOffset))) {
    if(const Id id = element->getId(); id == Id::MkSeekHead) {]=]
        [=[  while((element = findNextElement(file, maxOffset, maxScanOffset))) {
    const offset_t elementOffset = file.tell() - element->headSize();
    if(const Id id = element->getId(); id == Id::MkSeekHead) {]=]
        "Matroska EBML snapshot element offsets")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[      if(!seekHead->read(file))
        return false;
      // We have a seek head, let's use it for faster access to the other elements]=]
        [=[      if(!seekHead->read(file))
        return false;
      appendElementTree(*seekHead, elementOffset, 0, 0, true,
                        &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
      // We have a seek head, let's use it for faster access to the other elements]=]
        "Matroska SeekHead EBML snapshot")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[          if(const auto parsed = chained->parse(segDataOffset)) {
            for(const auto &entry : parsed->entryList())]=]
        [=[          if(const auto parsed = chained->parse(segDataOffset)) {
            appendElementTree(*chained, absoluteOffset, 0, 0, true,
                              &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
            for(const auto &entry : parsed->entryList())]=]
        "Matroska chained SeekHead snapshot")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[          if(!skipCues) {
            if(!((cues = readElementAt<Id::MkCues, MkCues>(
              file, absoluteOffset, maxOffset))))
              return false;
          }
          break;]=]
        [=[          if(!skipCues) {
            if(!((cues = readElementAt<Id::MkCues, MkCues>(
              file, absoluteOffset, maxOffset))))
              return false;
            appendElementTree(*cues, absoluteOffset, 0, 0, true,
                              &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
          }
          break;]=]
        "Matroska SeekHead-referenced Cues snapshot")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[          if(!((info = readElementAt<Id::MkInfo, MkInfo>(
            file, absoluteOffset, maxOffset))))
            return false;
          break;]=]
        [=[          if(!((info = readElementAt<Id::MkInfo, MkInfo>(
            file, absoluteOffset, maxOffset))))
            return false;
          appendElementTree(*info, absoluteOffset, 0, 0, true,
                            &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
          break;]=]
        "Matroska SeekHead-referenced Info snapshot")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[          if(!((tracks = readElementAt<Id::MkTracks, MkTracks>(
            file, absoluteOffset, maxOffset))))
            return false;
          break;]=]
        [=[          if(!((tracks = readElementAt<Id::MkTracks, MkTracks>(
            file, absoluteOffset, maxOffset))))
            return false;
          appendElementTree(*tracks, absoluteOffset, 0, 0, true,
                            &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
          break;]=]
        "Matroska SeekHead-referenced Tracks snapshot")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[          if(!((tags = readElementAt<Id::MkTags, MkTags>(
            file, absoluteOffset, maxOffset))))
            return false;
          accumulateVoidPadding(tags.get());]=]
        [=[          if(!((tags = readElementAt<Id::MkTags, MkTags>(
            file, absoluteOffset, maxOffset))))
            return false;
          appendElementTree(*tags, absoluteOffset, 0, 0, true,
                            &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
          accumulateVoidPadding(tags.get());]=]
        "Matroska SeekHead-referenced Tags snapshot")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[          if(!((attachments = readElementAt<Id::MkAttachments, MkAttachments>(
            file, absoluteOffset, maxOffset))))
            return false;
          accumulateVoidPadding(attachments.get());]=]
        [=[          if(!((attachments = readElementAt<Id::MkAttachments, MkAttachments>(
            file, absoluteOffset, maxOffset))))
            return false;
          appendElementTree(*attachments, absoluteOffset, 0, 0, true,
                            &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
          accumulateVoidPadding(attachments.get());]=]
        "Matroska SeekHead-referenced Attachments snapshot")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[          if(!((chapters = readElementAt<Id::MkChapters, MkChapters>(
            file, absoluteOffset, maxOffset))))
            return false;
          accumulateVoidPadding(chapters.get());]=]
        [=[          if(!((chapters = readElementAt<Id::MkChapters, MkChapters>(
            file, absoluteOffset, maxOffset))))
            return false;
          appendElementTree(*chapters, absoluteOffset, 0, 0, true,
                            &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
          accumulateVoidPadding(chapters.get());]=]
        "Matroska SeekHead-referenced Chapters snapshot")

    # The direct-scan branches retain the same decoded trees as the SeekHead path.
    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[      if(!skipCues) {
        cues = element_cast<Id::MkCues>(std::move(element));
        if(!cues->read(file))
          return false;
      }
      else {
        element->skipData(file);
      }]=]
        [=[      if(!skipCues) {
        cues = element_cast<Id::MkCues>(std::move(element));
        if(!cues->read(file))
          return false;
        appendElementTree(*cues, elementOffset, 0, 0, true,
                          &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
      }
      else {
        appendElementTree(*element, elementOffset, 0, 0, false,
                          &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
        element->skipData(file);
      }]=]
        "Matroska direct Cues snapshot")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[      info = element_cast<Id::MkInfo>(std::move(element));
      if(!info->read(file))
        return false;]=]
        [=[      info = element_cast<Id::MkInfo>(std::move(element));
      if(!info->read(file))
        return false;
      appendElementTree(*info, elementOffset, 0, 0, true,
                        &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);]=]
        "Matroska direct Info snapshot")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[      tracks = element_cast<Id::MkTracks>(std::move(element));
      if(!tracks->read(file))
        return false;]=]
        [=[      tracks = element_cast<Id::MkTracks>(std::move(element));
      if(!tracks->read(file))
        return false;
      appendElementTree(*tracks, elementOffset, 0, 0, true,
                        &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);]=]
        "Matroska direct Tracks snapshot")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[      if(!tags->read(file))
        return false;
      pendingPaddingTarget = tags.get();]=]
        [=[      if(!tags->read(file))
        return false;
      appendElementTree(*tags, elementOffset, 0, 0, true,
                        &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
      pendingPaddingTarget = tags.get();]=]
        "Matroska direct Tags snapshot")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[      if(!attachments->read(file))
        return false;
      pendingPaddingTarget = attachments.get();]=]
        [=[      if(!attachments->read(file))
        return false;
      appendElementTree(*attachments, elementOffset, 0, 0, true,
                        &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
      pendingPaddingTarget = attachments.get();]=]
        "Matroska direct Attachments snapshot")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[      if(!chapters->read(file))
        return false;
      pendingPaddingTarget = chapters.get();]=]
        [=[      if(!chapters->read(file))
        return false;
      appendElementTree(*chapters, elementOffset, 0, 0, true,
                        &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
      pendingPaddingTarget = chapters.get();]=]
        "Matroska direct Chapters snapshot")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[    else {
      pendingPaddingTarget = nullptr;
      accumulatedPadding = 0;
      element->skipData(file);
    }]=]
        [=[    else {
      pendingPaddingTarget = nullptr;
      accumulatedPadding = 0;
      appendElementTree(*element, elementOffset, 0, 0, false,
                        &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
      element->skipData(file);
    }]=]
        "Matroska opaque top-level element snapshot")

    taglib_android_inspection_replace(_tc "${_tracks_source}"
        [=[std::unique_ptr<Matroska::Tag> EBML::MkSegment::parseTag() const
{]=]
        [=[List<VariantMap> EBML::MkSegment::parseTrackInfoList() const
{
  List<VariantMap> result;
  if(!tracks)
    return result;

  for(const auto &element : *tracks) {
    if(element->getId() != Id::MkTrackEntry)
      continue;
    const auto entry = dynamic_cast<const MasterElement *>(element.get());
    if(!entry)
      continue;
    VariantMap record;
    if(const auto value = uintChild(*entry, Id::MkTrackNumber))
      record.insert("trackNumber", value->getValue());
    if(const auto value = uintChild(*entry, Id::MkTrackEntryUID))
      record.insert("trackUid", value->getValue());
    if(const auto value = uintChild(*entry, Id::MkTrackType))
      record.insert("trackType", value->getValue());
    if(const auto value = stringChild(*entry, Id::MkCodecID))
      record.insert("codecId", value->getValue());
    if(const auto value = stringChild(*entry, Id::MkTrackName))
      record.insert("name", value->getValue());
    if(const auto value = stringChild(*entry, Id::MkTrackLanguage))
      record.insert("language", value->getValue());
    record.insert("enabled", uintChild(*entry, Id::MkFlagEnabled)
        ? uintChild(*entry, Id::MkFlagEnabled)->getValue() != 0 : true);
    record.insert("defaultTrack", uintChild(*entry, Id::MkFlagDefault)
        ? uintChild(*entry, Id::MkFlagDefault)->getValue() != 0 : true);
    record.insert("forced", uintChild(*entry, Id::MkFlagForced)
        ? uintChild(*entry, Id::MkFlagForced)->getValue() != 0 : false);
    if(const auto value = uintChild(*entry, Id::MkDefaultDuration))
      record.insert("defaultDurationNanoseconds", value->getValue());
    if(const auto value = uintChild(*entry, Id::MkCodecDelay))
      record.insert("codecDelayNanoseconds", value->getValue());
    if(const auto value = uintChild(*entry, Id::MkSeekPreRoll))
      record.insert("seekPreRollNanoseconds", value->getValue());

    for(const auto &child : *entry) {
      const auto master = dynamic_cast<const MasterElement *>(child.get());
      if(!master)
        continue;
      if(child->getId() == Id::MkAudio) {
        if(const auto value = floatChild(*master, Id::MkSamplingFrequency))
          record.insert("audioSamplingFrequencyHz", value->getValueAsDouble());
        if(const auto value = floatChild(*master, Id::MkOutputSamplingFrequency))
          record.insert("audioOutputSamplingFrequencyHz", value->getValueAsDouble());
        if(const auto value = uintChild(*master, Id::MkChannels))
          record.insert("audioChannels", value->getValue());
        if(const auto value = uintChild(*master, Id::MkBitDepth))
          record.insert("audioBitDepth", value->getValue());
      }
      else if(child->getId() == Id::MkVideo) {
        if(const auto value = uintChild(*master, Id::MkPixelWidth))
          record.insert("videoPixelWidth", value->getValue());
        if(const auto value = uintChild(*master, Id::MkPixelHeight))
          record.insert("videoPixelHeight", value->getValue());
        if(const auto value = uintChild(*master, Id::MkDisplayWidth))
          record.insert("videoDisplayWidth", value->getValue());
        if(const auto value = uintChild(*master, Id::MkDisplayHeight))
          record.insert("videoDisplayHeight", value->getValue());
        if(const auto value = uintChild(*master, Id::MkDisplayUnit))
          record.insert("videoDisplayUnit", value->getValue());
      }
    }
    result.append(record);
  }
  return result;
}

const List<VariantMap> &EBML::MkSegment::elementInfoList() const
{
  return parsedElementInfo;
}

bool EBML::MkSegment::elementInfoComplete() const
{
  return parsedElementInfoComplete;
}

std::unique_ptr<Matroska::Tag> EBML::MkSegment::parseTag() const
{]=]
        "Matroska track and EBML snapshots")

    taglib_android_inspection_replace(_fc "${_file_source}"
        [=[  std::unique_ptr<Properties> properties;
  // Matroska::Tag::title() falls back to this when the file has no TITLE simple]=]
        [=[  std::unique_ptr<Properties> properties;
  List<VariantMap> trackInfo;
  List<VariantMap> ebmlElementInfo;
  bool ebmlElementInfoComplete = false;
  // Matroska::Tag::title() falls back to this when the file has no TITLE simple]=]
        "Matroska file inspection storage")

    taglib_android_inspection_replace(_fc "${_file_source}"
        [=[  if(!segment->readLimited(*this, scanLimit)) {
    debug("Failed to read segment");
    setValid(false);
    return;
  }

  // Parse the elements]=]
        [=[  if(!segment->readLimited(*this, scanLimit)) {
    debug("Failed to read segment");
    setValid(false);
    return;
  }
  d->trackInfo = segment->parseTrackInfoList();
  d->ebmlElementInfo = segment->elementInfoList();
  d->ebmlElementInfoComplete = segment->elementInfoComplete();

  // Parse the elements]=]
        "Matroska file snapshot capture")

    taglib_android_inspection_replace(_fc "${_file_source}"
        [=[Matroska::Properties *Matroska::File::audioProperties() const
{]=]
        [=[List<VariantMap> Matroska::File::trackInfoList() const
{
  return d->trackInfo;
}

List<VariantMap> Matroska::File::cuePointInfoList() const
{
  List<VariantMap> result;
  if(!d->cues)
    return result;
  for(const auto &cuePoint : d->cues->cuePointList()) {
    VariantMap point;
    point.insert("timeTicks", cuePoint->getTime());
    VariantList positions;
    for(const auto &cueTrack : cuePoint->cueTrackList()) {
      VariantMap position;
      position.insert("trackNumber", cueTrack->getTrackNumber());
      position.insert("clusterPosition", static_cast<long long>(cueTrack->getClusterPosition()));
      if(const auto value = cueTrack->getRelativePosition())
        position.insert("relativePosition", static_cast<long long>(*value));
      if(const auto value = cueTrack->getBlockNumber())
        position.insert("blockNumber", *value);
      if(const auto value = cueTrack->getDuration())
        position.insert("durationSegmentTicks", *value);
      if(const auto value = cueTrack->getCodecState())
        position.insert("codecStatePosition", static_cast<long long>(*value));
      VariantList references;
      for(const auto reference : cueTrack->referenceTimes())
        references.append(Variant(reference));
      position.insert("referenceTimes", references);
      positions.append(Variant(position));
    }
    point.insert("positions", positions);
    result.append(point);
  }
  return result;
}

List<VariantMap> Matroska::File::seekHeadEntryInfoList() const
{
  List<VariantMap> result;
  if(!d->seekHead || !d->segment)
    return result;
  const offset_t segmentDataOffset = d->segment->dataOffset();
  for(const auto &entry : d->seekHead->entryList()) {
    VariantMap record;
    record.insert("elementId", entry.first);
    record.insert("relativePosition", static_cast<long long>(entry.second));
    if(entry.second >= 0 && segmentDataOffset >= 0
        && entry.second <= std::numeric_limits<offset_t>::max() - segmentDataOffset)
      record.insert("absolutePosition", static_cast<long long>(segmentDataOffset + entry.second));
    result.append(record);
  }
  return result;
}

List<VariantMap> Matroska::File::ebmlElementInfoList() const
{
  return d->ebmlElementInfo;
}

bool Matroska::File::ebmlElementSnapshotComplete() const
{
  return d->ebmlElementInfoComplete;
}

Matroska::Properties *Matroska::File::audioProperties() const
{]=]
        "Matroska public inspection snapshot methods")

    taglib_android_inspection_replace(_fc "${_file_source}"
        [=[#include <memory>]=]
        [=[#include <memory>
#include <limits>]=]
        "Matroska file numeric bounds include")

    file(WRITE "${_element_header}" "${_eh}")
    file(WRITE "${_element_source}" "${_ec}")
    file(WRITE "${_tracks_header}" "${_th}")
    file(WRITE "${_tracks_source}" "${_tc}")
    file(WRITE "${_file_header}" "${_fh}")
    file(WRITE "${_file_source}" "${_fc}")
endif()
message(STATUS "Applied detached Matroska track, cue, SeekHead, and EBML inspection snapshots to TagLib 2.3.2.")
