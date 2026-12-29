# Avoid an invalid ID3v1 seek when TagLib inspects files shorter than 128 bytes.
# No ID3v1 tag can fit in such a file, so the upstream helper must skip the
# backward seek and leave the stream available to the actual format parser.

set(_tagutils_source "${taglib_SOURCE_DIR}/taglib/tagutils.cpp")
if(NOT EXISTS "${_tagutils_source}")
    message(FATAL_ERROR "TagLib 2.3.2 tag utility source was not found: ${_tagutils_source}")
endif()

file(READ "${_tagutils_source}" _tagutils_contents)

set(_tagutils_original [=[  // Differentiate between a match of APEv2 magic and a match of ID3v1 magic.

  if (file->length() >= 131) {
    file->seek(-131, File::End);
    const offset_t p = file->tell() + 3;

    if(const TagLib::ByteVector data = file->readBlock(8);
       data.containsAt(ID3v1::Tag::fileIdentifier(), 3) &&
#ifdef TAGLIB_WITH_APE
       data != APE::Tag::fileIdentifier()
#else
       data != ByteVector::fromCString("APETAGEX")
#endif
      )
      return p;
  } else {
    file->seek(-128, File::End);
    const offset_t p = file->tell();

    if(file->readBlock(3) == ID3v1::Tag::fileIdentifier())
      return p;
  }
]=])

set(_tagutils_patched [=[  // Differentiate between a match of APEv2 magic and a match of ID3v1 magic.

  const offset_t fileLength = file->length();
  if (fileLength >= 131) {
    file->seek(-131, File::End);
    const offset_t p = file->tell() + 3;

    if(const TagLib::ByteVector data = file->readBlock(8);
       data.containsAt(ID3v1::Tag::fileIdentifier(), 3) &&
#ifdef TAGLIB_WITH_APE
       data != APE::Tag::fileIdentifier()
#else
       data != ByteVector::fromCString("APETAGEX")
#endif
      )
      return p;
  } else if (fileLength >= 128) {
    file->seek(-128, File::End);
    const offset_t p = file->tell();

    if(file->readBlock(3) == ID3v1::Tag::fileIdentifier())
      return p;
  }
]=])

string(FIND "${_tagutils_contents}" "${_tagutils_patched}" _patched_position)
if(NOT _patched_position EQUAL -1)
    message(STATUS "TagLib-Android short-file ID3v1 seek guard is already applied.")
else()
    string(FIND "${_tagutils_contents}" "${_tagutils_original}" _original_position)
    if(_original_position EQUAL -1)
        message(FATAL_ERROR "TagLib 2.3.2 Utils::findID3v1() differs from the expected implementation; refusing an unsafe short-file patch.")
    endif()

    string(REPLACE "${_tagutils_original}" "${_tagutils_patched}"
            _tagutils_updated "${_tagutils_contents}")
    file(WRITE "${_tagutils_source}" "${_tagutils_updated}")
    message(STATUS "Applied TagLib-Android short-file ID3v1 seek guard to TagLib 2.3.2.")
endif()
