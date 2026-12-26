#include "native_bridge_internal.h"

#include "formats/wav/inspectable_wav_file.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>

namespace taglib_android::internal {
namespace {

constexpr uint64_t kRiffByteVectorMaximum = 0xFFFFFFFFULL;

InspectableWavFile *inspectableWavFile(TagLib::File *base, const char *operation) {
    auto *file = dynamic_cast<InspectableWavFile *>(base);
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The WAV parser does not expose the RIFF chunk inspection adapter.");
    }
    return file;
}

bool isKnownWavChunk(const std::string &id) {
    // These identifiers are explicitly inspected by TagLib's WAV parser,
    // WAV properties reader, or generic RF64/BW64 RIFF size handling.
    return id == "fmt " || id == "data" || id == "ID3 " || id == "id3 "
            || id == "LIST" || id == "iXML" || id == "bext" || id == "fact"
            || id == "ds64";
}

void validateChunkCount(
        const NativeSession &session,
        unsigned int count,
        const char *operation
) {
    if (count > session.maxContainerItemsPerLevel()) {
        throw NativeFailure(kResourceLimit, operation,
                "The RIFF chunk count exceeds maxContainerItemsPerLevel.", 0,
                "maxContainerItemsPerLevel", static_cast<jlong>(count),
                static_cast<jlong>(session.maxContainerItemsPerLevel()));
    }
    if (count > session.maxTotalContainerItems()) {
        throw NativeFailure(kResourceLimit, operation,
                "The RIFF chunk count exceeds maxTotalContainerItems.", 0,
                "maxTotalContainerItems", static_cast<jlong>(count),
                static_cast<jlong>(session.maxTotalContainerItems()));
    }
    if (count > static_cast<unsigned int>(std::numeric_limits<jint>::max())) {
        throw NativeFailure(kResourceLimit, operation,
                "The RIFF chunk count exceeds the JNI array item limit.", 0,
                "jniArrayLength", static_cast<jlong>(count),
                static_cast<jlong>(std::numeric_limits<jint>::max()));
    }
}

void validateChunkRecord(
        const InspectableWavFile &file,
        unsigned int index,
        uint64_t fileSize,
        NativeRiffChunkInfo *result,
        const char *operation
) {
    const TagLib::ByteVector name = file.inspectedChunkName(index);
    if (name.size() != 4U) {
        throw NativeFailure(kInvalidFile, operation,
                "TagLib returned a RIFF chunk identifier that is not four bytes long.");
    }
    const std::string id(name.data(), name.size());
    for (const unsigned char value : id) {
        if (value < 32U || value > 127U) {
            throw NativeFailure(kInvalidFile, operation,
                    "TagLib returned a RIFF chunk identifier outside TagLib's accepted RIFF name byte range.");
        }
    }

    const TagLib::offset_t signedOffset = file.inspectedChunkOffset(index);
    const TagLib::offset_t signedSize = file.inspectedChunkDataSize(index);
    const unsigned int padding = file.inspectedChunkPadding(index);
    if (signedOffset < 0 || signedSize < 0 || padding > 1U) {
        throw NativeFailure(kInvalidFile, operation,
                "TagLib returned a negative RIFF chunk range or invalid padding length.");
    }

    const uint64_t offset = static_cast<uint64_t>(signedOffset);
    const uint64_t size = static_cast<uint64_t>(signedSize);
    if (offset > fileSize || size > fileSize - offset
            || static_cast<uint64_t>(padding) > fileSize - offset - size) {
        throw NativeFailure(kInvalidFile, operation,
                "A RIFF chunk range extends beyond the opened file.");
    }

    if (result != nullptr) {
        result->index = index;
        result->id = id;
        result->dataSize = size;
        result->offset = offset;
        result->paddingSize = padding;
        result->known = isKnownWavChunk(id);
    }
}

class ScopedStreamPosition final {
public:
    explicit ScopedStreamPosition(taglib_android::CheckedFdIOStream &stream)
            : stream_(stream), position_(stream.tell()), active_(position_ >= 0) {}

    ~ScopedStreamPosition() {
        if (active_) {
            stream_.seek(position_, TagLib::IOStream::Beginning);
        }
    }

    bool valid() const { return position_ >= 0; }

    bool restore() {
        if (!active_) return !stream_.hasError();
        stream_.seek(position_, TagLib::IOStream::Beginning);
        active_ = false;
        return !stream_.hasError();
    }

private:
    taglib_android::CheckedFdIOStream &stream_;
    TagLib::offset_t position_;
    bool active_;
};

} // namespace

bool NativeSession::riffChunkSnapshot(std::vector<NativeRiffChunkInfo> *result) {
    const char *operation = "riffChunkSnapshot";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The RIFF chunk snapshot destination must not be null.");
    }
    result->clear();
    verifyBudgetState(operation);
    if (format_ != Format::WAV) {
        verifyStream(operation);
        return false;
    }

    InspectableWavFile *file = inspectableWavFile(file_.get(), operation);
    const unsigned int count = file->inspectedChunkCount();
    validateChunkCount(*this, count, operation);
    const TagLib::offset_t streamSize = stream_->length();
    if (streamSize < 0) {
        throw NativeFailure(kInvalidFile, operation,
                "The opened WAV stream has a negative reported size.");
    }
    const uint64_t fileSize = static_cast<uint64_t>(streamSize);

    result->reserve(count);
    for (unsigned int index = 0; index < count; ++index) {
        NativeRiffChunkInfo record;
        validateChunkRecord(*file, index, fileSize, &record, operation);
        result->push_back(std::move(record));
    }
    verifyStream(operation);
    return true;
}

TagLib::ByteVector NativeSession::readRiffChunkData(int index) {
    const char *operation = "readRiffChunkData";
    ensureOpen(operation);
    if (format_ != Format::WAV) {
        throw NativeFailure(kInvalidArgument, operation,
                "RIFF chunk data is available only for WAV sessions.");
    }
    if (index < 0) {
        throw NativeFailure(kInvalidArgument, operation,
                "The RIFF chunk index must not be negative.");
    }
    verifyBudgetState(operation);

    InspectableWavFile *file = inspectableWavFile(file_.get(), operation);
    const unsigned int count = file->inspectedChunkCount();
    validateChunkCount(*this, count, operation);
    if (static_cast<uint64_t>(index) >= static_cast<uint64_t>(count)) {
        throw NativeFailure(kInvalidArgument, operation,
                "The RIFF chunk index is outside the current chunk list.");
    }
    const TagLib::offset_t streamSize = stream_->length();
    if (streamSize < 0) {
        throw NativeFailure(kInvalidFile, operation,
                "The opened WAV stream has a negative reported size.");
    }

    NativeRiffChunkInfo record;
    validateChunkRecord(*file, static_cast<unsigned int>(index),
            static_cast<uint64_t>(streamSize), &record, operation);
    const uint64_t size = record.dataSize;
    if (size > maxMetadataBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "The RIFF chunk payload exceeds maxMetadataBytes.", 0,
                "maxMetadataBytes", static_cast<jlong>(size),
                static_cast<jlong>(maxMetadataBytes_));
    }
    if (size > maxSingleReadBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "The RIFF chunk payload exceeds maxSingleReadBytes.", 0,
                "maxSingleReadBytes", static_cast<jlong>(size),
                static_cast<jlong>(maxSingleReadBytes_));
    }
    if (size > kRiffByteVectorMaximum) {
        throw NativeFailure(kResourceLimit, operation,
                "TagLib ByteVector cannot represent the complete RIFF chunk payload.", 0,
                "riffByteVectorBytes", static_cast<jlong>(size),
                static_cast<jlong>(kRiffByteVectorMaximum));
    }
    if (size > static_cast<uint64_t>(std::numeric_limits<jsize>::max())) {
        throw NativeFailure(kResourceLimit, operation,
                "The RIFF chunk payload exceeds the JNI byte-array limit.", 0,
                "jniArrayLength", static_cast<jlong>(size),
                static_cast<jlong>(std::numeric_limits<jsize>::max()));
    }

    ScopedStreamPosition restorePosition(*stream_);
    if (!restorePosition.valid()) {
        throw NativeFailure(kReadFailed, operation,
                "Unable to capture the current TagLib stream position.");
    }

    const TagLib::ByteVector value = file->readInspectedChunkData(
            static_cast<unsigned int>(index));
    const bool restored = restorePosition.restore();
    if (!restored) {
        verifyStream(operation);
        throw NativeFailure(kReadFailed, operation,
                "Unable to restore the TagLib stream position after reading a RIFF chunk.");
    }
    verifyStream(operation);
    if (static_cast<uint64_t>(value.size()) != size) {
        throw NativeFailure(kParserIncomplete, operation,
                "TagLib returned an incomplete RIFF chunk payload.");
    }
    return value;
}

} // namespace taglib_android::internal
