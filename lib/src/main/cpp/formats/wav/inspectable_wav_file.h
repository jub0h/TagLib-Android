#pragma once

#include <cstdint>

#include "riff/wav/wavfile.h"

namespace taglib_android::internal {

/**
 * WAV parser adapter that exposes TagLib's protected RIFF chunk readers.
 * It deliberately does not publish any chunk mutation method.
 */
class InspectableWavFile final : public TagLib::RIFF::WAV::File {
public:
    explicit InspectableWavFile(TagLib::IOStream *stream)
            : TagLib::RIFF::WAV::File(stream, true) {}

    unsigned int inspectedChunkCount() const { return chunkCount(); }
    TagLib::ByteVector inspectedChunkName(unsigned int index) const {
        return chunkName(index);
    }
    TagLib::offset_t inspectedChunkOffset(unsigned int index) const {
        return chunkOffset(index);
    }
    TagLib::offset_t inspectedChunkDataSize(unsigned int index) const {
        return chunkDataSize64(index);
    }
    unsigned int inspectedChunkPadding(unsigned int index) const {
        return chunkPadding(index);
    }
    TagLib::ByteVector readInspectedChunkData(unsigned int index) {
        return chunkData(index);
    }
};

} // namespace taglib_android::internal
