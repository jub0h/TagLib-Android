#pragma once

// Internal umbrella header shared by native implementation modules.
#include <jni.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <limits>
#include <memory>
#include <map>
#include <mutex>
#include <stdexcept>
#include <string>
#include <sys/file.h>
#include <sys/stat.h>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include <unistd.h>

#include "taglib.h"
#include "tfile.h"
#include "tag.h"
#include "tagunion.h"
#include "audioproperties.h"
#include "tpropertymap.h"
#include "tstring.h"
#include "tvariant.h"
#include "tbytevector.h"
#include "tbytevectorlist.h"
#include "mpeg/id3v1/id3v1tag.h"
#include "mpeg/id3v1/id3v1genres.h"
#include "mpeg/id3v2/id3v2tag.h"
#include "mpeg/id3v2/id3v2header.h"
#include "mpeg/id3v2/id3v2extendedheader.h"
#include "mpeg/id3v2/id3v2frame.h"
#include "mpeg/id3v2/id3v2framefactory.h"
#include "ape/apetag.h"
#include "ogg/xiphcomment.h"
#include "ogg/oggfile.h"
#include "mp4/mp4tag.h"
#include "mp4/mp4item.h"
#include "mp4/mp4itemfactory.h"
#include "mp4/mp4coverart.h"
#include "mp4/mp4stem.h"
#include "asf/asftag.h"
#include "riff/wav/infotag.h"

#include "mpeg/mpegfile.h"
#include "mpeg/xingheader.h"
#include "flac/flacfile.h"
#include "flac/flacpicture.h"
#include "flac/flacunknownmetadatablock.h"
#include "ogg/opus/opusfile.h"
#include "ogg/opus/opusproperties.h"
#include "ogg/vorbis/vorbisfile.h"
#include "ogg/flac/oggflacfile.h"
#include "mp4/mp4file.h"
#include "ape/apefile.h"
#include "asf/asffile.h"
#include "riff/wav/wavfile.h"
#include "riff/aiff/aifffile.h"
#include "dsdiff/dsdifffile.h"
#include "dsf/dsffile.h"
#include "mpc/mpcfile.h"
#include "ogg/speex/speexfile.h"
#include "ogg/speex/speexproperties.h"
#include "shorten/shortenfile.h"
#include "trueaudio/trueaudiofile.h"
#include "wavpack/wavpackfile.h"
#include "matroska/matroskafile.h"
#include "matroska/matroskaproperties.h"

#include "common/checked_fd_io_stream.h"
#include "common/taglib_android_compression_budget.h"
#include "common/taglib_android_container_budget.h"

#include "common/error_codes.h"
#include "common/jni_helpers.h"
#include "common/jni_byte_array_budget.h"
#include "common/native_failure.h"
#include "common/scoped_fd.h"
#include "session/native_session.h"
#include "session/parser_factory.h"
#include "session/session_handle.h"
#include "formats/mp4/mp4_item_factory.h"
#include "formats/mp4/mp4_items.h"
#include "operations/write_operations.h"
#include "operations/complex_transport_budget.h"
#include "operations/publish_operations.h"
#include "transport/complex_property.h"
#include "transport/jni_dto_builders.h"

namespace taglib_android::internal {
using taglib_android::CheckedFdIOStream;
}
