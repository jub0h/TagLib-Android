function(taglib_android_matroska_attachment_replace VAR FILE OLD NEW LABEL)
    string(FIND "${${VAR}}" "${OLD}" _pos)
    if(_pos EQUAL -1)
        message(FATAL_ERROR "TagLib 2.3.2 ${LABEL} block changed in ${FILE}; refusing an unsafe Matroska attachment patch.")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _out "${${VAR}}")
    set(${VAR} "${_out}" PARENT_SCOPE)
endfunction()

set(_header "${taglib_SOURCE_DIR}/taglib/matroska/matroskafile.h")
set(_source "${taglib_SOURCE_DIR}/taglib/matroska/matroskafile.cpp")
if(NOT EXISTS "${_header}" OR NOT EXISTS "${_source}")
    message(FATAL_ERROR "TagLib 2.3.2 Matroska attachment source was not found.")
endif()
file(READ "${_header}" _h)
file(READ "${_source}" _c)
if(_h MATCHES "attachmentInfoList" AND _h MATCHES "hasAttachmentElement" AND _h MATCHES "hasChapterElement"
        AND _c MATCHES "Matroska::File::attachmentInfoList"
        AND _c MATCHES "Matroska::File::hasAttachmentElement"
        AND _c MATCHES "Matroska::File::hasChapterElement")
    message(STATUS "TagLib-Android Matroska deferred-attachment accessors are already applied.")
elseif(_h MATCHES "attachmentInfoList" OR _h MATCHES "hasAttachmentElement" OR _h MATCHES "hasChapterElement"
        OR _c MATCHES "Matroska::File::attachmentInfoList"
        OR _c MATCHES "Matroska::File::hasAttachmentElement"
        OR _c MATCHES "Matroska::File::hasChapterElement")
    message(FATAL_ERROR "A partial TagLib-Android Matroska attachment patch was detected; refusing to continue.")
else()
    taglib_android_matroska_attachment_replace(_h "${_header}"
        [=[#include "matroskawritestyle.h"]=]
        [=[#include "matroskawritestyle.h"
#include <vector>
#include <cstddef>
#include "tbytevector.h"
#include "tstring.h"]=]
        "Matroska file header includes")
    taglib_android_matroska_attachment_replace(_h "${_header}"
        [=[    Attachments *attachments(bool create = false) const;]=]
        [=[    Attachments *attachments(bool create = false) const;

    struct AttachmentInfo {
      String fileName;
      String mediaType;
      String description;
      unsigned long long uid = 0;
      offset_t dataSize = 0;
    };

    // Reports whether the source contains these structural elements, including empty ones.
    bool hasAttachmentElement() const;
    bool hasChapterElement() const;

    // Enumerates attachment metadata without loading deferred binary payloads.
    bool attachmentInfoList(std::size_t maxCount, std::vector<AttachmentInfo> *result) const;

    // Reads one attachment payload while restoring the parser stream position.
    bool readAttachmentData(unsigned int index, offset_t maxBytes, ByteVector *data) const;]=]
        "Matroska attachment metadata API")
    taglib_android_matroska_attachment_replace(_c "${_source}"
        [=[#include <memory>]=]
        [=[#include <memory>
#include <limits>
#include <utility>]=]
        "Matroska file source includes")
    taglib_android_matroska_attachment_replace(_c "${_source}"
        [=[Matroska::Chapters *Matroska::File::chapters(bool create) const
{]=]
        [=[bool Matroska::File::hasAttachmentElement() const
{
  return d->attachments != nullptr;
}

bool Matroska::File::hasChapterElement() const
{
  return d->chapters != nullptr;
}

bool Matroska::File::attachmentInfoList(std::size_t maxCount,
                                        std::vector<AttachmentInfo> *result) const
{
  if(result == nullptr)
    return false;
  result->clear();
  if(!d->attachments)
    return true;
  const auto &files = d->attachments->attachedFileList();
  if(files.size() > maxCount)
    return false;
  result->reserve(files.size());
  for(const auto &attachedFile : files) {
    AttachmentInfo info;
    info.fileName = attachedFile.fileName();
    info.mediaType = attachedFile.mediaType();
    info.description = attachedFile.description();
    info.uid = attachedFile.uid();
    info.dataSize = attachedFile.isDataDeferred()
      ? attachedFile.deferredDataSize()
      : static_cast<offset_t>(attachedFile.data().size());
    result->push_back(std::move(info));
  }
  return true;
}

bool Matroska::File::readAttachmentData(unsigned int index, offset_t maxBytes,
                                       ByteVector *data) const
{
  if(data == nullptr || maxBytes < 0 || !d->attachments || d->file == nullptr)
    return false;
  const auto &files = d->attachments->attachedFileList();
  if(static_cast<size_t>(index) >= files.size())
    return false;
  const auto &attachedFile = files[static_cast<size_t>(index)];
  const offset_t dataSize = attachedFile.isDataDeferred()
    ? attachedFile.deferredDataSize()
    : static_cast<offset_t>(attachedFile.data().size());
  if(dataSize < 0 || dataSize > maxBytes
      || static_cast<unsigned long long>(dataSize)
          > static_cast<unsigned long long>(std::numeric_limits<size_t>::max()))
    return false;

  ByteVector payload;
  if(!attachedFile.isDataDeferred()) {
    payload = attachedFile.data();
  }
  else {
    const offset_t originalPosition = d->file->tell();
    const offset_t dataOffset = attachedFile.deferredDataOffset();
    if(dataOffset < 0) return false;
    d->file->seek(dataOffset);
    if(d->file->tell() != dataOffset) {
      d->file->seek(originalPosition);
      return false;
    }
    payload = d->file->readBlock(static_cast<size_t>(dataSize));
    const bool complete = static_cast<offset_t>(payload.size()) == dataSize;
    d->file->seek(originalPosition);
    if(d->file->tell() != originalPosition || !complete)
      return false;
  }
  if(static_cast<offset_t>(payload.size()) != dataSize)
    return false;
  *data = payload;
  return true;
}

Matroska::Chapters *Matroska::File::chapters(bool create) const
{]=]
        "Matroska deferred attachment readers")
    file(WRITE "${_header}" "${_h}")
    file(WRITE "${_source}" "${_c}")
endif()
message(STATUS "Applied bounded, metadata-only Matroska attachment accessors to TagLib 2.3.2.")
