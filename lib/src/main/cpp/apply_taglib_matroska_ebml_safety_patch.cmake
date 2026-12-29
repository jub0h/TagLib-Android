# Harden the pinned TagLib 2.3.2 EBML reader and add bounded single-element
# binary access. This patch is deliberately fail-closed and never adds writes.

function(taglib_android_ebml_replace VAR FILE OLD NEW LABEL)
    string(FIND "${${VAR}}" "${OLD}" _position)
    if(_position EQUAL -1)
        message(FATAL_ERROR "TagLib 2.3.2 ${LABEL} block changed in ${FILE}; refusing an unsafe EBML hardening patch.")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _updated "${${VAR}}")
    set(${VAR} "${_updated}" PARENT_SCOPE)
endfunction()

set(_element_header "${taglib_SOURCE_DIR}/taglib/matroska/ebml/ebmlelement.h")
set(_element_source "${taglib_SOURCE_DIR}/taglib/matroska/ebml/ebmlelement.cpp")
set(_utils_source "${taglib_SOURCE_DIR}/taglib/matroska/ebml/ebmlutils.cpp")
set(_master_source "${taglib_SOURCE_DIR}/taglib/matroska/ebml/ebmlmasterelement.cpp")
set(_uint_source "${taglib_SOURCE_DIR}/taglib/matroska/ebml/ebmluintelement.cpp")
set(_float_source "${taglib_SOURCE_DIR}/taglib/matroska/ebml/ebmlfloatelement.cpp")
set(_binary_source "${taglib_SOURCE_DIR}/taglib/matroska/ebml/ebmlbinaryelement.cpp")
set(_deferred_source "${taglib_SOURCE_DIR}/taglib/matroska/ebml/ebmldeferredbinaryelement.cpp")
set(_string_source "${taglib_SOURCE_DIR}/taglib/matroska/ebml/ebmlstringelement.cpp")
set(_segment_source "${taglib_SOURCE_DIR}/taglib/matroska/ebml/ebmlmksegment.cpp")
set(_file_header "${taglib_SOURCE_DIR}/taglib/matroska/matroskafile.h")
set(_file_source "${taglib_SOURCE_DIR}/taglib/matroska/matroskafile.cpp")
foreach(_file IN ITEMS
        "${_element_header}" "${_element_source}" "${_utils_source}"
        "${_master_source}" "${_uint_source}" "${_float_source}"
        "${_binary_source}" "${_deferred_source}" "${_string_source}"
        "${_segment_source}" "${_file_header}" "${_file_source}")
    if(NOT EXISTS "${_file}")
        message(FATAL_ERROR "TagLib 2.3.2 EBML source was not found: ${_file}")
    endif()
endforeach()

file(READ "${_element_header}" _eh)
file(READ "${_element_source}" _ec)
file(READ "${_utils_source}" _uc)
file(READ "${_master_source}" _mc)
file(READ "${_uint_source}" _uic)
file(READ "${_float_source}" _flc)
file(READ "${_binary_source}" _bc)
file(READ "${_deferred_source}" _dc)
file(READ "${_string_source}" _sc)
file(READ "${_segment_source}" _sgc)
file(READ "${_file_header}" _fh)
file(READ "${_file_source}" _fc)

string(FIND "${_eh}" "bool hasUnknownSize() const;" _has_unknown_size)
string(FIND "${_fh}" "readEbmlBinaryPayload" _has_binary_reader)
string(FIND "${_fh}" "#include <cstdint>" _has_file_header_uint_include)
string(FIND "${_fh}" "std::uint64_t offset, std::uint64_t size" _has_binary_reader_types)
string(FIND "${_uc}" "EBML VINT is truncated" _has_vint_guard)
string(FIND "${_mc}" "MasterElement range exceeds the source file" _has_master_guard)
string(FIND "${_fc}" "MAX_EBML_BINARY_TRANSFER" _has_file_reader)
string(FIND "${_ec}" "TagLib-Android: verify opaque-element skip" _has_generic_read_marker)
string(FIND "${_ec}" "id != Id::MkSegment && id != Id::MkCluster" _has_unknown_size_marker)

if(NOT _has_unknown_size EQUAL -1 AND NOT _has_binary_reader EQUAL -1
        AND NOT _has_file_header_uint_include EQUAL -1
        AND NOT _has_binary_reader_types EQUAL -1
        AND NOT _has_vint_guard EQUAL -1 AND NOT _has_master_guard EQUAL -1
        AND NOT _has_file_reader EQUAL -1 AND NOT _has_generic_read_marker EQUAL -1
        AND NOT _has_unknown_size_marker EQUAL -1)
    message(STATUS "TagLib-Android bounded EBML validation and binary accessors are already applied.")
else()
    if(NOT _has_unknown_size EQUAL -1 OR NOT _has_binary_reader EQUAL -1
            OR NOT _has_file_header_uint_include EQUAL -1
            OR NOT _has_binary_reader_types EQUAL -1
            OR NOT _has_vint_guard EQUAL -1 OR NOT _has_master_guard EQUAL -1
            OR NOT _has_file_reader EQUAL -1 OR NOT _has_generic_read_marker EQUAL -1
            OR NOT _has_unknown_size_marker EQUAL -1)
        message(FATAL_ERROR "A partial TagLib-Android EBML safety patch was detected; refusing to continue.")
    endif()

    taglib_android_ebml_replace(_eh "${_element_header}"
        [=[      int getSizeLength() const;
      int64_t getDataSize() const;]=]
        [=[      int getSizeLength() const;
      bool hasUnknownSize() const;
      void setUnknownSize(bool value);
      int64_t getDataSize() const;]=]
        "EBML element size metadata declarations")
    taglib_android_ebml_replace(_eh "${_element_header}"
        [=[      int sizeLength;
      offset_t dataSize;]=]
        [=[      int sizeLength;
      offset_t dataSize;
      bool unknownSize = false;]=]
        "EBML element unknown-size state")

    taglib_android_ebml_replace(_ec "${_element_source}"
        [=[#include "ebmlutils.h"
#include "tfile.h"]=]
        [=[#include "ebmlutils.h"
#include "tfile.h"
#include <limits>]=]
        "EBML element numeric bounds include")
    taglib_android_ebml_replace(_ec "${_element_source}"
        [=[#define RETURN_ELEMENT_FOR_CASE(eid) \
  case (eid): return make_unique_element<eid>(id, sizeLength, dataSize, offset)]=]
        [=[#define RETURN_ELEMENT_FOR_CASE(eid) \
  case (eid): { \
    auto element = make_unique_element<eid>(id, sizeLength, dataSize, offset); \
    if(unknownSize && (dynamic_cast<MasterElement *>(element.get()) == nullptr \
       || (id != Id::MkSegment && id != Id::MkCluster))) \
      return nullptr; \
    element->setUnknownSize(unknownSize); \
    return element; \
  }]=]
        "EBML element factory typed unknown-size validation")
    taglib_android_ebml_replace(_ec "${_element_source}"
        [=[std::unique_ptr<EBML::Element> EBML::Element::factory(File &file, offset_t maxOffset)
{
  // Get the element ID
  const offset_t offset = file.tell();
  unsigned int uintId = readId(file);
  if(!uintId) {
    debug("Failed to parse EMBL ElementID");
    return nullptr;
  }

  // Get the size length and data length
  auto [sizeLength, dataSize] = readVINT(file);
  if(!sizeLength)
    return nullptr;

  if(const offset_t currentOffset = file.tell();
     isUnknownSize(sizeLength, dataSize)) {
    dataSize = maxOffset - currentOffset;
  } else if(static_cast<offset_t>(dataSize) > maxOffset - currentOffset) {
    debug(Utils::formatString("EBML: datasize too great: %lu > (%lld - %lld)",
      dataSize, maxOffset, currentOffset));
    return nullptr;
  }

  // Return the subclass
  // The enum switch without default will give us a warning if an ID is missing
  auto id = static_cast<Id>(uintId);
  switch(id) {]=]
        [=[std::unique_ptr<EBML::Element> EBML::Element::factory(File &file, offset_t maxOffset)
{
  // Get the element ID.
  const offset_t offset = file.tell();
  const offset_t fileLength = file.length();
  if(offset < 0 || maxOffset < 0 || fileLength < 0 || offset > maxOffset || maxOffset > fileLength)
    return nullptr;
  unsigned int uintId = readId(file);
  if(!uintId) {
    debug("Failed to parse EBML ElementID");
    return nullptr;
  }

  // Read and validate the Element Data Size VINT.
  auto [sizeLength, dataSize] = readVINT(file);
  if(sizeLength == 0 || sizeLength > 8)
    return nullptr;
  const offset_t currentOffset = file.tell();
  if(currentOffset < offset || currentOffset > maxOffset)
    return nullptr;
  const uint64_t availableBytes = static_cast<uint64_t>(maxOffset - currentOffset);
  const bool unknownSize = isUnknownSize(sizeLength, dataSize);
  if(unknownSize) {
    dataSize = availableBytes;
  }
  else if(dataSize > availableBytes) {
    debug("EBML: element payload extends beyond its enclosing boundary");
    return nullptr;
  }
  if(dataSize > static_cast<uint64_t>(std::numeric_limits<offset_t>::max()))
    return nullptr;
  dataSize = static_cast<offset_t>(dataSize);

  // Return the subclass. Unknown-sized values are accepted only for known
  // MasterElement-derived IDs; an unknown ID is never assumed to be a master.
  auto id = static_cast<Id>(uintId);
  switch(id) {]=]
        "EBML element factory range validation")
    taglib_android_ebml_replace(_ec "${_element_source}"
        [=[  }
  return std::make_unique<Element>(id, sizeLength, dataSize);
}]=]
        [=[  }
  if(unknownSize)
    return nullptr;
  auto element = std::make_unique<Element>(id, sizeLength, dataSize);
  element->setUnknownSize(false);
  return element;
}]=]
        "EBML opaque element factory")
    taglib_android_ebml_replace(_ec "${_element_source}"
        [=[bool EBML::Element::read(File& file)
{
  skipData(file);
  return true;
}]=]
        [=[bool EBML::Element::read(File &file)
{
  // TagLib-Android: verify opaque-element skip.
  const offset_t position = file.tell();
  const offset_t fileLength = file.length();
  if(dataSize < 0 || position < 0 || fileLength < 0 || position > fileLength
     || dataSize > fileLength - position)
    return false;
  skipData(file);
  return file.tell() == position + dataSize;
}]=]
        "EBML opaque element checked read")
    taglib_android_ebml_replace(_ec "${_element_source}"
        [=[void EBML::Element::skipData(File &file)
{
  file.seek(dataSize, File::Position::Current);
}]=]
        [=[void EBML::Element::skipData(File &file)
{
  const offset_t position = file.tell();
  const offset_t fileLength = file.length();
  if(dataSize < 0 || position < 0 || fileLength < 0 || position > fileLength
     || dataSize > fileLength - position)
    return;
  file.seek(dataSize, File::Position::Current);
}]=]
        "EBML element bounded skip")
    taglib_android_ebml_replace(_ec "${_element_source}"
        [=[offset_t EBML::Element::getSize() const
{
  return headSize() + dataSize;
}]=]
        [=[offset_t EBML::Element::getSize() const
{
  const offset_t headerSize = headSize();
  if(dataSize < 0 || headerSize < 0
     || dataSize > std::numeric_limits<offset_t>::max() - headerSize)
    return -1;
  return headerSize + dataSize;
}]=]
        "EBML element checked total size")
    taglib_android_ebml_replace(_ec "${_element_source}"
        [=[int EBML::Element::getSizeLength() const
{
  return sizeLength;
}

int64_t EBML::Element::getDataSize() const]=]
        [=[int EBML::Element::getSizeLength() const
{
  return sizeLength;
}

bool EBML::Element::hasUnknownSize() const
{
  return unknownSize;
}

void EBML::Element::setUnknownSize(bool value)
{
  unknownSize = value;
}

int64_t EBML::Element::getDataSize() const]=]
        "EBML element unknown-size accessors")

    taglib_android_ebml_replace(_uc "${_utils_source}"
        [=[  if(numBytes > 1)
    buffer.append(file.readBlock(numBytes - 1));
  const int bitsToShift = static_cast<int>(sizeof(uint64_t) * 8) - 7 * numBytes;]=]
        [=[  if(numBytes > 1)
    buffer.append(file.readBlock(numBytes - 1));
  if(buffer.size() != numBytes) {
    debug("EBML VINT is truncated");
    return {0, 0};
  }
  const int bitsToShift = static_cast<int>(sizeof(uint64_t) * 8) - 7 * numBytes;]=]
        "EBML read VINT truncation validation")
    taglib_android_ebml_replace(_uc "${_utils_source}"
        [=[  unsigned int numBytes = VINTSizeLength<8>(*buffer.begin());
  if(!numBytes)
    return {0, 0};

  const int bitsToShift = static_cast<int>(sizeof(uint64_t) * 8) - 7 * numBytes;]=]
        [=[  unsigned int numBytes = VINTSizeLength<8>(*buffer.begin());
  if(!numBytes || buffer.size() < numBytes)
    return {0, 0};

  const int bitsToShift = static_cast<int>(sizeof(uint64_t) * 8) - 7 * numBytes;]=]
        "EBML parse VINT truncation validation")
    taglib_android_ebml_replace(_uc "${_utils_source}"
        [=[  const int numBytes = std::max(minSizeLength, minSize(number));
  number |= 1ULL << (numBytes * 7);]=]
        [=[  const int numBytes = std::max(minSizeLength, minSize(number));
  if(numBytes < 1 || numBytes > 8)
    return {};
  number |= 1ULL << (numBytes * 7);]=]
        "EBML VINT render bounds")

    taglib_android_ebml_replace(_mc "${_master_source}"
        [=[#include "tfile.h"]=]
        [=[#include "tfile.h"
#include <limits>]=]
        "EBML master numeric bounds include")
    taglib_android_ebml_replace(_mc "${_master_source}"
        [=[  const offset_t maxOffset = file.tell() + dataSize;
  std::unique_ptr<Element> element;]=]
        [=[  const offset_t startOffset = file.tell();
  const offset_t fileLength = file.length();
  if(dataSize < 0 || startOffset < 0 || fileLength < 0 || startOffset > fileLength
     || dataSize > fileLength - startOffset
     || dataSize > std::numeric_limits<offset_t>::max() - startOffset) {
    debug("EBML: MasterElement range exceeds the source file");
    return false;
  }
  const offset_t maxOffset = startOffset + dataSize;
  std::unique_ptr<Element> element;]=]
        "EBML master range validation")
    taglib_android_ebml_replace(_mc "${_master_source}"
        [=[      if(!master->read(file, depth + 1, elementCount)) {
        debug("EBML: Invalid MasterElement");
        continue;
      }]=]
        [=[        if(!master->read(file, depth + 1, elementCount)) {
        debug("EBML: Invalid MasterElement");
        return false;
      }]=]
        "EBML malformed nested master rejection")
    taglib_android_ebml_replace(_mc "${_master_source}"
        [=[      if(!element->read(file)) {
        debug("EBML: Invalid Element");
        continue;
      }]=]
        [=[      if(!element->read(file)) {
        debug("EBML: Invalid Element");
        return false;
      }]=]
        "EBML malformed scalar rejection")

    taglib_android_ebml_replace(_uic "${_uint_source}"
        [=[bool EBML::UIntElement::read(File &file)
{
  const ByteVector buffer = file.readBlock(dataSize);]=]
        [=[bool EBML::UIntElement::read(File &file)
{
  if(dataSize < 1 || dataSize > 8)
    return false;
  const offset_t position = file.tell();
  const offset_t fileLength = file.length();
  if(position < 0 || fileLength < 0 || position > fileLength
     || dataSize > fileLength - position)
    return false;
  const ByteVector buffer = file.readBlock(static_cast<size_t>(dataSize));]=]
        "EBML unsigned integer width and range validation")
    taglib_android_ebml_replace(_flc "${_float_source}"
        [=[bool EBML::FloatElement::read(File &file)
{
  const ByteVector buffer = file.readBlock(dataSize);]=]
        [=[bool EBML::FloatElement::read(File &file)
{
  if(dataSize != 4 && dataSize != 8)
    return false;
  const offset_t position = file.tell();
  const offset_t fileLength = file.length();
  if(position < 0 || fileLength < 0 || position > fileLength
     || dataSize > fileLength - position)
    return false;
  const ByteVector buffer = file.readBlock(static_cast<size_t>(dataSize));]=]
        "EBML float width and range validation")
    taglib_android_ebml_replace(_bc "${_binary_source}"
        [=[#include "tdebug.h"]=]
        [=[#include "tdebug.h"
#include <cstdint>]=]
        "EBML binary bounds include")
    taglib_android_ebml_replace(_bc "${_binary_source}"
        [=[bool EBML::BinaryElement::read(File &file)
{
  value = file.readBlock(dataSize);]=]
        [=[bool EBML::BinaryElement::read(File &file)
{
  // Eager binary elements are capped independently of deferred attachments.
  static constexpr uint64_t MAX_EAGER_EBML_BINARY_BYTES = 32ULL * 1024ULL * 1024ULL;
  const offset_t position = file.tell();
  const offset_t fileLength = file.length();
  if(dataSize < 0 || static_cast<uint64_t>(dataSize) > MAX_EAGER_EBML_BINARY_BYTES
     || position < 0 || fileLength < 0 || position > fileLength
     || dataSize > fileLength - position)
    return false;
  value = file.readBlock(static_cast<size_t>(dataSize));]=]
        "EBML eager binary payload limit")
    taglib_android_ebml_replace(_dc "${_deferred_source}"
        [=[bool EBML::DeferredBinaryElement::read(File &file)
{
  // The file is positioned at the data of the element, which is all we have
  // to remember in order to be able to read it later.
  dataOffset = file.tell();
  deferred = true;
  skipData(file);
  return true;
}]=]
        [=[bool EBML::DeferredBinaryElement::read(File &file)
{
  // The file is positioned at the data of the element, which is all we have
  // to remember in order to be able to read it later.
  const offset_t position = file.tell();
  const offset_t fileLength = file.length();
  if(dataSize < 0 || position < 0 || fileLength < 0 || position > fileLength
     || dataSize > fileLength - position)
    return false;
  dataOffset = position;
  deferred = true;
  skipData(file);
  return file.tell() == position + dataSize;
}]=]
        "EBML deferred binary range validation")
    taglib_android_ebml_replace(_sc "${_string_source}"
        [=[#include "ebmlutils.h"]=]
        [=[#include "ebmlutils.h"
#include <cstdint>]=]
        "EBML string bounds include")
    taglib_android_ebml_replace(_sc "${_string_source}"
        [=[bool EBML::StringElement::read(File &file)
{
  ByteVector buffer = file.readBlock(dataSize);]=]
        [=[bool EBML::StringElement::read(File &file)
{
  static constexpr uint64_t MAX_EBML_STRING_BYTES = 16ULL * 1024ULL * 1024ULL;
  const offset_t position = file.tell();
  const offset_t fileLength = file.length();
  if(dataSize < 0 || static_cast<uint64_t>(dataSize) > MAX_EBML_STRING_BYTES
     || position < 0 || fileLength < 0 || position > fileLength
     || dataSize > fileLength - position)
    return false;
  ByteVector buffer = file.readBlock(static_cast<size_t>(dataSize));]=]
        "EBML text payload limit")

    taglib_android_ebml_replace(_sgc "${_segment_source}"
        [=[#include "ebmlmksegment.h"

#include <algorithm>]=]
        [=[#include "ebmlmksegment.h"

#include <algorithm>

#include "tdebug.h"]=]
        "Matroska Segment debug include")
    taglib_android_ebml_replace(_sgc "${_segment_source}"
        [=[bool EBML::MkSegment::readLimited(File &file, offset_t scanLimit)
{
  parsedElementInfo.clear();
  parsedElementInfoComplete = scanLimit >= dataSize;
  std::set<std::pair<offset_t, unsigned int>> seenElementOffsets;
  appendElementTree(*this, offset, 0, 0, false, &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);
  const offset_t filePos = file.tell();
  const offset_t maxOffset = filePos + dataSize;
  const offset_t maxScanOffset = filePos + std::min(scanLimit, dataSize);]=]
        [=[bool EBML::MkSegment::readLimited(File &file, offset_t scanLimit)
{
  parsedElementInfo.clear();
  const offset_t filePos = file.tell();
  const offset_t fileLength = file.length();
  if(dataSize < 0 || scanLimit < 0 || filePos < 0 || fileLength < 0
     || filePos > fileLength || dataSize > fileLength - filePos)
    return false;
  const offset_t maxOffset = filePos + dataSize;
  const offset_t boundedScanLimit = std::min(scanLimit, dataSize);
  if(boundedScanLimit < 0 || boundedScanLimit > fileLength - filePos)
    return false;
  const offset_t maxScanOffset = filePos + boundedScanLimit;
  parsedElementInfoComplete = boundedScanLimit >= dataSize;
  std::set<std::pair<offset_t, unsigned int>> seenElementOffsets;
  appendElementTree(*this, offset, 0, 0, false, &parsedElementInfo, &seenElementOffsets, &parsedElementInfoComplete);]=]
        "Matroska Segment checked scan bounds")
    taglib_android_ebml_replace(_sgc "${_segment_source}"
        [=[        const offset_t absoluteOffset = segDataOffset + relativeOffset;
        switch(static_cast<Id>(idValue)) {]=]
        [=[        if(segDataOffset < 0 || relativeOffset < 0 || segDataOffset > maxOffset
           || relativeOffset > maxOffset - segDataOffset) {
          debug("EBML: SeekHead target is outside the Segment boundary");
          return false;
        }
        const offset_t absoluteOffset = segDataOffset + relativeOffset;
        switch(static_cast<Id>(idValue)) {]=]
        "Matroska SeekHead offset overflow validation")

    taglib_android_ebml_replace(_fh "${_file_header}"
        [=[#include "matroskawritestyle.h"]=]
        [=[#include "matroskawritestyle.h"

#include <cstdint>]=]
        "Matroska EBML binary reader fixed-width integer include")
    taglib_android_ebml_replace(_fh "${_file_header}"
        [=[    bool ebmlElementSnapshotComplete() const;

    /*!]=]
        [=[    bool ebmlElementSnapshotComplete() const;

    // Reads one validated, previously snapshotted EBML binary payload.
    bool readEbmlBinaryPayload(std::uint64_t offset, std::uint64_t size,
                               std::uint64_t maximumSize, ByteVector *result);

    /*!]=]
        "Matroska bounded EBML binary reader declaration")
    taglib_android_ebml_replace(_fc "${_file_source}"
        [=[#include <memory>]=]
        [=[#include <memory>
#include <limits>
#include <cstdint>]=]
        "Matroska EBML binary reader bounds includes")
    taglib_android_ebml_replace(_fc "${_file_source}"
        [=[bool Matroska::File::ebmlElementSnapshotComplete() const
{
  return d->ebmlElementInfoComplete;
}

Matroska::Properties *Matroska::File::audioProperties() const]=]
        [=[bool Matroska::File::ebmlElementSnapshotComplete() const
{
  return d->ebmlElementInfoComplete;
}

bool Matroska::File::readEbmlBinaryPayload(std::uint64_t offset, std::uint64_t size,
                                           std::uint64_t maximumSize, ByteVector *result)
{
  static constexpr std::uint64_t MAX_EBML_BINARY_TRANSFER = 32ULL * 1024ULL * 1024ULL;
  if(result == nullptr || maximumSize == 0 || maximumSize > MAX_EBML_BINARY_TRANSFER
     || size > maximumSize || size > static_cast<std::uint64_t>(std::numeric_limits<size_t>::max()))
    return false;
  const offset_t fileLength = length();
  const offset_t originalPosition = tell();
  if(fileLength < 0 || originalPosition < 0
     || offset > static_cast<std::uint64_t>(fileLength)
     || size > static_cast<std::uint64_t>(fileLength) - offset
     || offset > static_cast<std::uint64_t>(std::numeric_limits<offset_t>::max()))
    return false;

  seek(static_cast<offset_t>(offset));
  if(tell() != static_cast<offset_t>(offset)) {
    seek(originalPosition);
    return false;
  }
  ByteVector payload = readBlock(static_cast<size_t>(size));
  const bool readComplete = static_cast<std::uint64_t>(payload.size()) == size;
  seek(originalPosition);
  if(tell() != originalPosition || !readComplete)
    return false;
  *result = std::move(payload);
  return true;
}

Matroska::Properties *Matroska::File::audioProperties() const]=]
        "Matroska bounded EBML binary reader implementation")

    file(WRITE "${_element_header}" "${_eh}")
    file(WRITE "${_element_source}" "${_ec}")
    file(WRITE "${_utils_source}" "${_uc}")
    file(WRITE "${_master_source}" "${_mc}")
    file(WRITE "${_uint_source}" "${_uic}")
    file(WRITE "${_float_source}" "${_flc}")
    file(WRITE "${_binary_source}" "${_bc}")
    file(WRITE "${_deferred_source}" "${_dc}")
    file(WRITE "${_string_source}" "${_sc}")
    file(WRITE "${_segment_source}" "${_sgc}")
    file(WRITE "${_file_header}" "${_fh}")
    file(WRITE "${_file_source}" "${_fc}")
endif()
message(STATUS "Applied bounded EBML VINT, range, typed payload, and single-binary-read safeguards to TagLib 2.3.2.")
