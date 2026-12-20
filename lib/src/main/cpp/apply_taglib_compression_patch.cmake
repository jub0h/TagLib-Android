set(TAGLIB_ID3_FRAME_SOURCE
        "${taglib_SOURCE_DIR}/taglib/mpeg/id3v2/id3v2frame.cpp")

if(NOT EXISTS "${TAGLIB_ID3_FRAME_SOURCE}")
    message(FATAL_ERROR
            "TagLib 2.3.2 ID3v2 frame source was not found: ${TAGLIB_ID3_FRAME_SOURCE}")
endif()

file(READ "${TAGLIB_ID3_FRAME_SOURCE}" TAGLIB_ID3_FRAME_CONTENT)

if(TAGLIB_ID3_FRAME_CONTENT MATCHES "taglib_android_compression_budget.h")
    if(NOT TAGLIB_ID3_FRAME_CONTENT MATCHES "decompressId3Frame")
        message(FATAL_ERROR
                "A partial TagLib-Android ID3v2 patch was detected; refusing to continue.")
    endif()
    return()
endif()

set(TAGLIB_ID3_FRAME_OLD_INCLUDE [=[#include "tzlib.h"]=])
set(TAGLIB_ID3_FRAME_NEW_INCLUDE [=[#include "taglib_android_compression_budget.h"]=])

string(FIND
        "${TAGLIB_ID3_FRAME_CONTENT}"
        "${TAGLIB_ID3_FRAME_OLD_INCLUDE}"
        TAGLIB_ID3_FRAME_INCLUDE_POSITION
)
if(TAGLIB_ID3_FRAME_INCLUDE_POSITION EQUAL -1)
    message(FATAL_ERROR
            "The TagLib 2.3.2 ID3v2 frame include block changed; refusing an unsafe patch.")
endif()

string(REPLACE
        "${TAGLIB_ID3_FRAME_OLD_INCLUDE}"
        "${TAGLIB_ID3_FRAME_NEW_INCLUDE}"
        TAGLIB_ID3_FRAME_CONTENT
        "${TAGLIB_ID3_FRAME_CONTENT}"
)

set(TAGLIB_ID3_FRAME_OLD_LENGTH [=[  unsigned int frameDataLength = size();]=])
set(TAGLIB_ID3_FRAME_NEW_LENGTH [=[  const unsigned int frameSize = size();
  unsigned int frameDataLength = frameSize;]=])
string(FIND
        "${TAGLIB_ID3_FRAME_CONTENT}"
        "${TAGLIB_ID3_FRAME_OLD_LENGTH}"
        TAGLIB_ID3_FRAME_LENGTH_POSITION
)
if(TAGLIB_ID3_FRAME_LENGTH_POSITION EQUAL -1)
    message(FATAL_ERROR
            "The TagLib 2.3.2 ID3v2 frame-length declaration changed; refusing an unsafe patch.")
endif()
string(REPLACE
        "${TAGLIB_ID3_FRAME_OLD_LENGTH}"
        "${TAGLIB_ID3_FRAME_NEW_LENGTH}"
        TAGLIB_ID3_FRAME_CONTENT
        "${TAGLIB_ID3_FRAME_CONTENT}"
)

set(TAGLIB_ID3_FRAME_OLD_BLOCK [=[
  if(zlib::isAvailable() && d->header->compression() && !d->header->encryption()) {
    if(frameData.size() <= frameDataOffset) {
      debug("Compressed frame doesn't have enough data to decode");
      return ByteVector();
    }

    const ByteVector compressedData = frameData.mid(frameDataOffset);
    const uint64_t maxOutputSizeForInput =
      static_cast<uint64_t>(compressedData.size()) * maxCompressedFrameRatio;
    if(frameDataLength > maxCompressedFrameOutputSize ||
       frameDataLength > maxOutputSizeForInput) {
      debug("Compressed frame exceeds decompression limit");
      return ByteVector();
    }

    const ByteVector outData = zlib::decompress(compressedData, frameDataLength);
    if(!outData.isEmpty() && frameDataLength != outData.size()) {
      debug("frameDataLength does not match the data length returned by zlib");
    }

    return outData;
  }
]=])

set(TAGLIB_ID3_FRAME_NEW_BLOCK [=[
  if(d->header->compression() && !d->header->encryption()) {
    const unsigned int framePayloadPrefixLength = frameDataOffset - headerSize;
    if(frameSize < framePayloadPrefixLength) {
      return taglib_android::decompressId3Frame(
        frameData, frameData.size(), 0, frameDataLength);
    }

    const unsigned int compressedDataLength = frameSize - framePayloadPrefixLength;
    return taglib_android::decompressId3Frame(
      frameData, frameDataOffset, compressedDataLength, frameDataLength);
  }
]=])

string(FIND
        "${TAGLIB_ID3_FRAME_CONTENT}"
        "${TAGLIB_ID3_FRAME_OLD_BLOCK}"
        TAGLIB_ID3_FRAME_BLOCK_POSITION
)
if(TAGLIB_ID3_FRAME_BLOCK_POSITION EQUAL -1)
    message(FATAL_ERROR
            "The TagLib 2.3.2 ID3v2 decompression block changed; refusing an unsafe patch.")
endif()

string(REPLACE
        "${TAGLIB_ID3_FRAME_OLD_BLOCK}"
        "${TAGLIB_ID3_FRAME_NEW_BLOCK}"
        TAGLIB_ID3_FRAME_CONTENT
        "${TAGLIB_ID3_FRAME_CONTENT}"
)

set(TAGLIB_ID3_FRAME_OLD_LIMITS [=[  constexpr unsigned int maxCompressedFrameOutputSize = 64U * 1024U * 1024U;
  constexpr unsigned int maxCompressedFrameRatio = 64;

]=])
string(FIND
        "${TAGLIB_ID3_FRAME_CONTENT}"
        "${TAGLIB_ID3_FRAME_OLD_LIMITS}"
        TAGLIB_ID3_FRAME_LIMITS_POSITION
)
if(TAGLIB_ID3_FRAME_LIMITS_POSITION EQUAL -1)
    message(FATAL_ERROR
            "The TagLib 2.3.2 ID3v2 compression constants changed; refusing an unsafe patch.")
endif()
string(REPLACE
        "${TAGLIB_ID3_FRAME_OLD_LIMITS}"
        ""
        TAGLIB_ID3_FRAME_CONTENT
        "${TAGLIB_ID3_FRAME_CONTENT}"
)

file(WRITE "${TAGLIB_ID3_FRAME_SOURCE}" "${TAGLIB_ID3_FRAME_CONTENT}")
message(STATUS
        "Applied TagLib-Android bounded ID3v2 decompression patch to TagLib 2.3.2.")
