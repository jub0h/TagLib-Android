function(taglib_android_container_replace VAR FILE OLD NEW LABEL)
    string(FIND "${${VAR}}" "${OLD}" _pos)
    if(_pos EQUAL -1)
        message(FATAL_ERROR "TagLib 2.3.2 ${LABEL} block changed in ${FILE}; refusing an unsafe container patch.")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _out "${${VAR}}")
    set(${VAR} "${_out}" PARENT_SCOPE)
endfunction()

set(_f "${taglib_SOURCE_DIR}/taglib/mp4/mp4atom.cpp")
if(NOT EXISTS "${_f}")
    message(FATAL_ERROR "TagLib 2.3.2 container source was not found: ${_f}")
endif()
file(READ "${_f}" _c)
if(_c MATCHES "taglib_android_container_budget.h")
    if(NOT _c MATCHES "taglib_android::containerBudget")
        message(FATAL_ERROR "A partial TagLib-Android container patch was detected in taglib/mp4/mp4atom.cpp; refusing to continue.")
    endif()
else()
    taglib_android_container_replace(_c "${_f}" [=[#include "mp4atom.h"]=] [=[#include "mp4atom.h"
#include "taglib_android_container_budget.h"]=] "taglib/mp4/mp4atom.cpp include")
    taglib_android_container_replace(_c "${_f}" [=[  if(++atomCount > MAX_MP4_ATOM_COUNT) {
    debug("MP4: Maximum atom count exceeded");
    d->length = 0;
    file->seek(0, File::End);
    return;
  }]=] [=[  if(++atomCount > MAX_MP4_ATOM_COUNT ||
     !taglib_android::containerBudgetCountTotal()) {
    debug("MP4: Maximum atom count exceeded");
    d->length = 0;
    file->seek(0, File::End);
    return;
  }]=] "MP4 global atom count")
    taglib_android_container_replace(_c "${_f}" [=[      static constexpr int MAX_MP4_ATOM_DEPTH = 64;
      if(depth > MAX_MP4_ATOM_DEPTH) {
        debug("MP4: Maximum nesting depth exceeded");
        return;
      }]=] [=[      static constexpr int MAX_MP4_ATOM_DEPTH = 64;
      if(depth > MAX_MP4_ATOM_DEPTH ||
         !taglib_android::containerBudgetCheckDepth(static_cast<unsigned int>(depth))) {
        debug("MP4: Maximum nesting depth exceeded");
        return;
      }]=] "MP4 atom nesting depth")
    taglib_android_container_replace(_c "${_f}" [=[        if(d->children.size() >= MAX_MP4_ATOM_COUNT_PER_LEVEL) {
          debug("MP4: Maximum atom count exceeded");
          d->children.clear();
          d->length = 0;
          file->seek(0, File::End);
          return;
        }]=] [=[        if(d->children.size() >= MAX_MP4_ATOM_COUNT_PER_LEVEL ||
           !taglib_android::containerBudgetCheckLevel(d->children.size())) {
          debug("MP4: Maximum atom count exceeded");
          d->children.clear();
          d->length = 0;
          file->seek(0, File::End);
          return;
        }]=] "MP4 per-level atom count")
    file(WRITE "${_f}" "${_c}")
endif()

set(_f "${taglib_SOURCE_DIR}/taglib/flac/flacfile.cpp")
if(NOT EXISTS "${_f}")
    message(FATAL_ERROR "TagLib 2.3.2 container source was not found: ${_f}")
endif()
file(READ "${_f}" _c)
if(_c MATCHES "taglib_android_container_budget.h")
    if(NOT _c MATCHES "taglib_android::containerBudget")
        message(FATAL_ERROR "A partial TagLib-Android container patch was detected in taglib/flac/flacfile.cpp; refusing to continue.")
    endif()
else()
    taglib_android_container_replace(_c "${_f}" [=[#include "flacfile.h"]=] [=[#include "flacfile.h"
#include "taglib_android_container_budget.h"]=] "taglib/flac/flacfile.cpp include")
    taglib_android_container_replace(_c "${_f}" [=[    if(blockCount++ >= MAX_FLAC_METADATA_BLOCK_COUNT) {
      debug("FLAC::File::scan() -- Maximum metadata block count exceeded");
      setValid(false);
      return;
    }]=] [=[    if(blockCount++ >= MAX_FLAC_METADATA_BLOCK_COUNT ||
       !taglib_android::containerBudgetCountTotal()) {
      debug("FLAC::File::scan() -- Maximum metadata block count exceeded");
      setValid(false);
      return;
    }]=] "FLAC metadata block count")
    file(WRITE "${_f}" "${_c}")
endif()

set(_f "${taglib_SOURCE_DIR}/taglib/riff/rifffile.cpp")
if(NOT EXISTS "${_f}")
    message(FATAL_ERROR "TagLib 2.3.2 container source was not found: ${_f}")
endif()
file(READ "${_f}" _c)
if(_c MATCHES "taglib_android_container_budget.h")
    if(NOT _c MATCHES "taglib_android::containerBudget")
        message(FATAL_ERROR "A partial TagLib-Android container patch was detected in taglib/riff/rifffile.cpp; refusing to continue.")
    endif()
else()
    taglib_android_container_replace(_c "${_f}" [=[#include "rifffile.h"]=] [=[#include "rifffile.h"
#include "taglib_android_container_budget.h"]=] "taglib/riff/rifffile.cpp include")
    taglib_android_container_replace(_c "${_f}" [=[    if(d->chunks.size() >= MAX_RIFF_CHUNK_COUNT) {
      debug("RIFF::File::read() -- Maximum chunk count exceeded");
      setValid(false);
      return;
    }]=] [=[    if(d->chunks.size() >= MAX_RIFF_CHUNK_COUNT ||
       !taglib_android::containerBudgetCountTotal()) {
      debug("RIFF::File::read() -- Maximum chunk count exceeded");
      setValid(false);
      return;
    }]=] "RIFF chunk count")
    file(WRITE "${_f}" "${_c}")
endif()

set(_f "${taglib_SOURCE_DIR}/taglib/asf/asffile.cpp")
if(NOT EXISTS "${_f}")
    message(FATAL_ERROR "TagLib 2.3.2 container source was not found: ${_f}")
endif()
file(READ "${_f}" _c)
if(_c MATCHES "taglib_android_container_budget.h")
    if(NOT _c MATCHES "taglib_android::containerBudget")
        message(FATAL_ERROR "A partial TagLib-Android container patch was detected in taglib/asf/asffile.cpp; refusing to continue.")
    endif()
else()
    taglib_android_container_replace(_c "${_f}" [=[#include "asffile.h"]=] [=[#include "asffile.h"
#include "taglib_android_container_budget.h"]=] "taglib/asf/asffile.cpp include")
    taglib_android_container_replace(_c "${_f}" [=[    if(objectCount++ >= MAX_ASF_HEADER_EXTENSION_OBJECT_COUNT) {
      debug("ASF::HeaderExtensionObject::parse(): Maximum child object count exceeded.");
      file->setValid(false);
      break;
    }]=] [=[    if(objectCount++ >= MAX_ASF_HEADER_EXTENSION_OBJECT_COUNT ||
       !taglib_android::containerBudgetCountTotal()) {
      debug("ASF::HeaderExtensionObject::parse(): Maximum child object count exceeded.");
      file->setValid(false);
      break;
    }]=] "ASF header-extension child object count")
    taglib_android_container_replace(_c "${_f}" [=[  if(numObjects > MAX_ASF_HEADER_OBJECT_COUNT) {
    debug("ASF::File::read(): Maximum header object count exceeded.");
    setValid(false);
    return;
  }]=] [=[  if(numObjects > MAX_ASF_HEADER_OBJECT_COUNT ||
     !taglib_android::containerBudgetCheckDeclared(numObjects)) {
    debug("ASF::File::read(): Maximum header object count exceeded.");
    setValid(false);
    return;
  }]=] "ASF declared header object count")
    file(WRITE "${_f}" "${_c}")
endif()

set(_f "${taglib_SOURCE_DIR}/taglib/mpeg/id3v2/id3v2tag.cpp")
if(NOT EXISTS "${_f}")
    message(FATAL_ERROR "TagLib 2.3.2 container source was not found: ${_f}")
endif()
file(READ "${_f}" _c)
if(_c MATCHES "taglib_android_container_budget.h")
    if(NOT _c MATCHES "taglib_android::containerBudget")
        message(FATAL_ERROR "A partial TagLib-Android container patch was detected in taglib/mpeg/id3v2/id3v2tag.cpp; refusing to continue.")
    endif()
else()
    taglib_android_container_replace(_c "${_f}" [=[#include "id3v2tag.h"]=] [=[#include "id3v2tag.h"
#include "taglib_android_container_budget.h"]=] "taglib/mpeg/id3v2/id3v2tag.cpp include")
    taglib_android_container_replace(_c "${_f}" [=[    if(frameCount++ >= MAX_ID3V2_FRAME_COUNT) {
      debug("ID3v2::Tag::parse() -- Maximum frame count exceeded");
      break;
    }]=] [=[    if(frameCount++ >= MAX_ID3V2_FRAME_COUNT ||
       !taglib_android::containerBudgetCountTotal()) {
      debug("ID3v2::Tag::parse() -- Maximum frame count exceeded");
      break;
    }]=] "ID3v2 frame count")
    file(WRITE "${_f}" "${_c}")
endif()

set(_f "${taglib_SOURCE_DIR}/taglib/ape/apetag.cpp")
if(NOT EXISTS "${_f}")
    message(FATAL_ERROR "TagLib 2.3.2 container source was not found: ${_f}")
endif()
file(READ "${_f}" _c)
if(_c MATCHES "taglib_android_container_budget.h")
    if(NOT _c MATCHES "taglib_android::containerBudget")
        message(FATAL_ERROR "A partial TagLib-Android container patch was detected in taglib/ape/apetag.cpp; refusing to continue.")
    endif()
else()
    taglib_android_container_replace(_c "${_f}" [=[#include "apetag.h"]=] [=[#include "apetag.h"
#include "taglib_android_container_budget.h"]=] "taglib/ape/apetag.cpp include")
    taglib_android_container_replace(_c "${_f}" [=[    if(i >= MAX_APE_ITEM_COUNT) {
      debug("APE::Tag::parse() - Maximum item count exceeded. Stopped parsing.");
      return;
    }]=] [=[    if(i >= MAX_APE_ITEM_COUNT ||
       !taglib_android::containerBudgetCountTotal()) {
      debug("APE::Tag::parse() - Maximum item count exceeded. Stopped parsing.");
      return;
    }]=] "APE item count")
    file(WRITE "${_f}" "${_c}")
endif()

set(_f "${taglib_SOURCE_DIR}/taglib/ogg/xiphcomment.cpp")
if(NOT EXISTS "${_f}")
    message(FATAL_ERROR "TagLib 2.3.2 container source was not found: ${_f}")
endif()
file(READ "${_f}" _c)
if(_c MATCHES "taglib_android_container_budget.h")
    if(NOT _c MATCHES "taglib_android::containerBudget")
        message(FATAL_ERROR "A partial TagLib-Android container patch was detected in taglib/ogg/xiphcomment.cpp; refusing to continue.")
    endif()
else()
    taglib_android_container_replace(_c "${_f}" [=[#include "xiphcomment.h"]=] [=[#include "xiphcomment.h"
#include "taglib_android_container_budget.h"]=] "taglib/ogg/xiphcomment.cpp include")
    taglib_android_container_replace(_c "${_f}" [=[  if(commentFields > MAX_XIPH_COMMENT_FIELD_COUNT ||
     commentFields > (data.size() - 8) / 4) {
    debug("Ogg::XiphComment::parse() - Maximum comment field count exceeded.");
    return;
  }]=] [=[  if(commentFields > MAX_XIPH_COMMENT_FIELD_COUNT ||
     commentFields > (data.size() - 8) / 4 ||
     !taglib_android::containerBudgetCheckDeclared(commentFields)) {
    debug("Ogg::XiphComment::parse() - Maximum comment field count exceeded.");
    return;
  }]=] "Xiph comment field count")
    file(WRITE "${_f}" "${_c}")
endif()
message(STATUS "Applied TagLib-Android container structure budgets to TagLib 2.3.2.")
