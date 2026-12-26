#include "native_bridge_internal.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>

namespace taglib_android::internal {
namespace {

constexpr uint64_t kDsdiffChunkHeaderBytes = 12U;
constexpr uint64_t kDsdiffFormHeaderBytes = 16U;

uint64_t readUInt64BigEndian(const TagLib::ByteVector &bytes, unsigned int offset) {
    uint64_t value = 0U;
    for (unsigned int index = 0U; index < 8U; ++index) {
        value = (value << 8U)
                | static_cast<uint64_t>(static_cast<unsigned char>(bytes[offset + index]));
    }
    return value;
}

bool isValidDsdiffChunkId(const std::string &id) {
    if (id.size() != 4U) return false;
    return std::all_of(id.begin(), id.end(), [](unsigned char value) {
        return value >= 32U && value <= 126U;
    });
}

bool isKnownDsdiffChunkId(const std::string &id) {
    // These identifiers are read or explicitly handled by TagLib 2.3.2's DSDIFF parser.
    static const std::array<const char *, 12> known = {{
            "DSD ", "DST ", "PROP", "DIIN", "ID3 ", "id3 ",
            "FS  ", "CHNL", "FRTE", "DITI", "DIAR", "SND "
    }};
    return std::any_of(known.begin(), known.end(), [&](const char *candidate) {
        return id == candidate;
    });
}

class ScopedDsdiffStreamPosition final {
public:
    explicit ScopedDsdiffStreamPosition(taglib_android::CheckedFdIOStream &stream)
            : stream_(stream), position_(stream.tell()), active_(position_ >= 0) {}

    ~ScopedDsdiffStreamPosition() {
        if (active_) stream_.seek(position_, TagLib::IOStream::Beginning);
    }

    bool valid() const { return active_; }

    bool restore() {
        if (!active_) return !stream_.hasError();
        stream_.seek(position_, TagLib::IOStream::Beginning);
        active_ = false;
        return !stream_.hasError() && !stream_.resourceLimitExceeded();
    }

private:
    taglib_android::CheckedFdIOStream &stream_;
    TagLib::offset_t position_;
    bool active_;
};

bool readDsdiffBytesAt(
        taglib_android::CheckedFdIOStream &stream,
        uint64_t offset,
        size_t size,
        TagLib::ByteVector *result
) {
    if (result == nullptr || offset > static_cast<uint64_t>(std::numeric_limits<TagLib::offset_t>::max())
            || size > static_cast<size_t>(std::numeric_limits<unsigned int>::max())) {
        return false;
    }
    const TagLib::offset_t fileLength = stream.length();
    if (fileLength < 0 || offset > static_cast<uint64_t>(fileLength)
            || static_cast<uint64_t>(size) > static_cast<uint64_t>(fileLength) - offset) {
        return false;
    }
    stream.seek(static_cast<TagLib::offset_t>(offset), TagLib::IOStream::Beginning);
    if (stream.hasError() || stream.resourceLimitExceeded()) return false;
    *result = stream.readBlock(size);
    return !stream.hasError() && !stream.resourceLimitExceeded() && result->size() == size;
}

struct DsdiffChunkScan final {
    std::vector<NativeDsdiffChunkInfo> chunks;
};

void appendDsdiffChunk(
        taglib_android::CheckedFdIOStream &stream,
        uint64_t parentStart,
        uint64_t parentEnd,
        jint parentIndex,
        unsigned int depth,
        unsigned int *levelCount,
        DsdiffChunkScan *scan,
        const NativeSession &session,
        const char *operation
);

void scanDsdiffChunkRange(
        taglib_android::CheckedFdIOStream &stream,
        uint64_t start,
        uint64_t end,
        jint parentIndex,
        unsigned int depth,
        DsdiffChunkScan *scan,
        const NativeSession &session,
        const char *operation
) {
    if (start > end) {
        throw NativeFailure(kInvalidFile, operation,
                "A DSDIFF child-chunk range starts beyond its parent boundary.");
    }
    unsigned int levelCount = 0U;
    uint64_t position = start;
    while (position < end) {
        const uint64_t remaining = end - position;
        if (remaining < kDsdiffChunkHeaderBytes) {
            throw NativeFailure(kInvalidFile, operation,
                    "A DSDIFF chunk container ends with an incomplete chunk header.");
        }
        const uint64_t previousPosition = position;
        const size_t chunkIndex = scan->chunks.size();
        appendDsdiffChunk(stream, position, end, parentIndex, depth,
                &levelCount, scan, session, operation);
        const NativeDsdiffChunkInfo &chunk = scan->chunks[chunkIndex];
        const uint64_t dataEnd = static_cast<uint64_t>(chunk.offset)
                + static_cast<uint64_t>(chunk.dataSize);
        const uint64_t padding = static_cast<uint64_t>(chunk.paddingSize);
        if (dataEnd > end || padding > end - dataEnd) {
            throw NativeFailure(kInvalidFile, operation,
                    "A DSDIFF chunk range overflows or exceeds its container boundary.");
        }
        position = dataEnd + padding;
        if (position <= previousPosition) {
            throw NativeFailure(kInvalidFile, operation,
                    "A DSDIFF chunk does not advance within its container boundary.");
        }
    }
}

void appendDsdiffChunk(
        taglib_android::CheckedFdIOStream &stream,
        uint64_t chunkHeaderOffset,
        uint64_t parentEnd,
        jint parentIndex,
        unsigned int depth,
        unsigned int *levelCount,
        DsdiffChunkScan *scan,
        const NativeSession &session,
        const char *operation
) {
    if (levelCount == nullptr || scan == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The DSDIFF chunk-scan state is invalid.");
    }
    if (depth > session.maxContainerDepth()) {
        throw NativeFailure(kResourceLimit, operation,
                "The DSDIFF chunk nesting exceeds maxContainerDepth.", 0,
                "maxContainerDepth", static_cast<jlong>(depth),
                static_cast<jlong>(session.maxContainerDepth()));
    }
    if (*levelCount >= session.maxContainerItemsPerLevel()) {
        throw NativeFailure(kResourceLimit, operation,
                "The DSDIFF chunk level exceeds maxContainerItemsPerLevel.", 0,
                "maxContainerItemsPerLevel", static_cast<jlong>(*levelCount + 1U),
                static_cast<jlong>(session.maxContainerItemsPerLevel()));
    }
    if (scan->chunks.size() >= session.maxTotalContainerItems()
            || scan->chunks.size() >= static_cast<size_t>(std::numeric_limits<jint>::max())) {
        throw NativeFailure(kResourceLimit, operation,
                "The DSDIFF chunk tree exceeds maxTotalContainerItems or the JNI index limit.", 0,
                "maxTotalContainerItems", static_cast<jlong>(scan->chunks.size() + 1U),
                static_cast<jlong>(session.maxTotalContainerItems()));
    }
    if (chunkHeaderOffset > parentEnd
            || kDsdiffChunkHeaderBytes > parentEnd - chunkHeaderOffset) {
        throw NativeFailure(kInvalidFile, operation,
                "A DSDIFF chunk header exceeds its parent boundary.");
    }

    TagLib::ByteVector header;
    if (!readDsdiffBytesAt(stream, chunkHeaderOffset,
            static_cast<size_t>(kDsdiffChunkHeaderBytes), &header)) {
        if (stream.resourceLimitExceeded()) {
            throw NativeFailure(kResourceLimit, operation,
                    "Reading a DSDIFF chunk header exceeded the stream scan budget.", 0,
                    stream.resourceLimitName(),
                    static_cast<jlong>(stream.resourceLimitActualValue()),
                    static_cast<jlong>(stream.resourceLimitMaximumValue()));
        }
        if (stream.hasError()) {
            throw NativeFailure(kReadFailed, operation,
                    "The DSDIFF chunk header could not be read because the source stream failed.");
        }
        throw NativeFailure(kInvalidFile, operation,
                "A DSDIFF chunk header could not be read completely.");
    }
    const std::string id(header.data(), 4U);
    if (!isValidDsdiffChunkId(id)) {
        throw NativeFailure(kInvalidFile, operation,
                "A DSDIFF chunk identifier contains invalid bytes.");
    }

    const uint64_t dataSize = readUInt64BigEndian(header, 4U);
    const uint64_t dataOffset = chunkHeaderOffset + kDsdiffChunkHeaderBytes;
    if (dataOffset > parentEnd || dataSize > parentEnd - dataOffset) {
        throw NativeFailure(kInvalidFile, operation,
                "A DSDIFF chunk payload exceeds its parent boundary.");
    }
    const uint64_t dataEnd = dataOffset + dataSize;
    uint32_t paddingSize = 0U;
    if ((dataSize & 1U) != 0U && dataEnd < parentEnd) {
        TagLib::ByteVector padding;
        if (readDsdiffBytesAt(stream, dataEnd, 1U, &padding)
                && padding.size() == 1U && padding[0] == '\0') {
            paddingSize = 1U;
        }
        if (stream.resourceLimitExceeded()) {
            throw NativeFailure(kResourceLimit, operation,
                    "Reading DSDIFF chunk padding exceeded the stream scan budget.", 0,
                    stream.resourceLimitName(),
                    static_cast<jlong>(stream.resourceLimitActualValue()),
                    static_cast<jlong>(stream.resourceLimitMaximumValue()));
        }
        if (stream.hasError()) {
            throw NativeFailure(kReadFailed, operation,
                    "The DSDIFF chunk padding could not be read because the source stream failed.");
        }
    }

    NativeDsdiffChunkInfo record;
    record.index = static_cast<jint>(scan->chunks.size());
    record.parentIndex = parentIndex;
    record.id = id;
    if (dataSize > static_cast<uint64_t>(std::numeric_limits<jlong>::max())
            || dataOffset > static_cast<uint64_t>(std::numeric_limits<jlong>::max())) {
        throw NativeFailure(kResourceLimit, operation,
                "A DSDIFF chunk offset or size exceeds the signed public Long range.");
    }
    record.dataSize = static_cast<jlong>(dataSize);
    record.offset = static_cast<jlong>(dataOffset);
    record.paddingSize = static_cast<jint>(paddingSize);
    record.known = isKnownDsdiffChunkId(id);
    record.container = parentIndex < 0 && (id == "PROP" || id == "DIIN" || id == "DST ");
    scan->chunks.push_back(std::move(record));
    ++(*levelCount);

    const jint currentIndex = static_cast<jint>(scan->chunks.size() - 1U);
    const NativeDsdiffChunkInfo &current = scan->chunks.back();
    if (!current.container) return;

    uint64_t childStart = dataOffset;
    if (id == "PROP") {
        if (dataSize < 4U) {
            throw NativeFailure(kInvalidFile, operation,
                    "The DSDIFF PROP chunk is missing its four-byte SND marker.");
        }
        TagLib::ByteVector marker;
        if (!readDsdiffBytesAt(stream, dataOffset, 4U, &marker)) {
            if (stream.resourceLimitExceeded()) {
                throw NativeFailure(kResourceLimit, operation,
                        "Reading the DSDIFF PROP marker exceeded the stream scan budget.", 0,
                        stream.resourceLimitName(),
                        static_cast<jlong>(stream.resourceLimitActualValue()),
                        static_cast<jlong>(stream.resourceLimitMaximumValue()));
            }
            if (stream.hasError()) {
                throw NativeFailure(kReadFailed, operation,
                        "The DSDIFF PROP marker could not be read because the source stream failed.");
            }
            throw NativeFailure(kInvalidFile, operation,
                    "The DSDIFF PROP marker could not be read completely.");
        }
        if (marker != "SND ") {
            throw NativeFailure(kInvalidFile, operation,
                    "The DSDIFF PROP chunk does not begin with the required SND marker.");
        }
        childStart += 4U;
    }
    const uint64_t childEnd = dataEnd;
    scanDsdiffChunkRange(stream, childStart, childEnd, currentIndex,
            depth + 1U, scan, session, operation);
}

DsdiffChunkScan scanDsdiffChunks(
        taglib_android::CheckedFdIOStream &stream,
        const NativeSession &session,
        const char *operation
) {
    const TagLib::offset_t signedLength = stream.length();
    if (signedLength < static_cast<TagLib::offset_t>(kDsdiffFormHeaderBytes)) {
        throw NativeFailure(kInvalidFile, operation,
                "The DSDIFF source is shorter than its form header.");
    }
    const uint64_t fileLength = static_cast<uint64_t>(signedLength);
    TagLib::ByteVector formHeader;
    if (!readDsdiffBytesAt(stream, 0U, static_cast<size_t>(kDsdiffFormHeaderBytes),
            &formHeader)) {
        if (stream.resourceLimitExceeded()) {
            throw NativeFailure(kResourceLimit, operation,
                    "Reading the DSDIFF form header exceeded the stream scan budget.", 0,
                    stream.resourceLimitName(),
                    static_cast<jlong>(stream.resourceLimitActualValue()),
                    static_cast<jlong>(stream.resourceLimitMaximumValue()));
        }
        if (stream.hasError()) {
            throw NativeFailure(kReadFailed, operation,
                    "The DSDIFF form header could not be read because the source stream failed.");
        }
        throw NativeFailure(kInvalidFile, operation,
                "The DSDIFF form header could not be read completely.");
    }
    if (formHeader.mid(0, 4) != "FRM8" || formHeader.mid(12, 4) != "DSD ") {
        throw NativeFailure(kInvalidFile, operation,
                "The opened source no longer has a valid DSDIFF FRM8/DSD form header.");
    }
    const uint64_t formSize = readUInt64BigEndian(formHeader, 4U);
    if (formSize < 4U || formSize > std::numeric_limits<uint64_t>::max() - 12U
            || formSize + 12U != fileLength) {
        throw NativeFailure(kInvalidFile, operation,
                "The DSDIFF declared form size does not match the opened source length.");
    }

    DsdiffChunkScan scan;
    scanDsdiffChunkRange(stream, kDsdiffFormHeaderBytes,
            fileLength, -1, 1U, &scan, session, operation);
    return scan;
}

} // namespace

bool NativeSession::dsdiffChunkSnapshot(std::vector<NativeDsdiffChunkInfo> *result) {
    const char *operation = "dsdiffChunkSnapshot";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The DSDIFF chunk snapshot destination must not be null.");
    }
    result->clear();
    verifyBudgetState(operation);
    if (format_ != Format::DSDIFF) {
        verifyStream(operation);
        return false;
    }

    ScopedDsdiffStreamPosition restorePosition(*stream_);
    if (!restorePosition.valid()) {
        throw NativeFailure(kReadFailed, operation,
                "Unable to capture the current DSDIFF stream position.");
    }
    DsdiffChunkScan scan;
    try {
        scan = scanDsdiffChunks(*stream_, *this, operation);
    } catch (...) {
        if (!restorePosition.restore()) {
            verifyStream(operation);
            throw NativeFailure(kReadFailed, operation,
                    "Unable to restore the stream position after a failed DSDIFF chunk scan.");
        }
        throw;
    }
    const bool restored = restorePosition.restore();
    if (!restored) {
        verifyStream(operation);
        throw NativeFailure(kReadFailed, operation,
                "Unable to restore the stream position after reading the DSDIFF chunk layout.");
    }
    verifyStream(operation);
    *result = std::move(scan.chunks);
    return true;
}

TagLib::ByteVector NativeSession::readDsdiffChunkData(int index) {
    const char *operation = "readDsdiffChunkData";
    ensureOpen(operation);
    if (format_ != Format::DSDIFF) {
        throw NativeFailure(kInvalidArgument, operation,
                "DSDIFF chunk data is available only for DSDIFF sessions.");
    }
    if (index < 0) {
        throw NativeFailure(kInvalidArgument, operation,
                "The DSDIFF chunk index must not be negative.");
    }
    verifyBudgetState(operation);

    ScopedDsdiffStreamPosition restorePosition(*stream_);
    if (!restorePosition.valid()) {
        throw NativeFailure(kReadFailed, operation,
                "Unable to capture the current DSDIFF stream position.");
    }
    DsdiffChunkScan scan;
    try {
        scan = scanDsdiffChunks(*stream_, *this, operation);
    } catch (...) {
        if (!restorePosition.restore()) {
            verifyStream(operation);
            throw NativeFailure(kReadFailed, operation,
                    "Unable to restore the stream position after a failed DSDIFF chunk scan.");
        }
        throw;
    }
    if (static_cast<size_t>(index) >= scan.chunks.size()) {
        const bool restored = restorePosition.restore();
        if (!restored) verifyStream(operation);
        verifyStream(operation);
        throw NativeFailure(kInvalidArgument, operation,
                "The DSDIFF chunk index is outside the current flattened chunk list.");
    }
    const NativeDsdiffChunkInfo &record = scan.chunks[static_cast<size_t>(index)];
    const uint64_t size = static_cast<uint64_t>(record.dataSize);
    if (size > maxMetadataBytes_) {
        if (!restorePosition.restore()) {
            verifyStream(operation);
            throw NativeFailure(kReadFailed, operation,
                    "Unable to restore the stream position after rejecting a DSDIFF payload read.");
        }
        verifyStream(operation);
        throw NativeFailure(kResourceLimit, operation,
                "The DSDIFF chunk payload exceeds maxMetadataBytes.", 0,
                "maxMetadataBytes", static_cast<jlong>(size),
                static_cast<jlong>(maxMetadataBytes_));
    }
    if (size > maxSingleReadBytes_) {
        if (!restorePosition.restore()) {
            verifyStream(operation);
            throw NativeFailure(kReadFailed, operation,
                    "Unable to restore the stream position after rejecting a DSDIFF payload read.");
        }
        verifyStream(operation);
        throw NativeFailure(kResourceLimit, operation,
                "The DSDIFF chunk payload exceeds maxSingleReadBytes.", 0,
                "maxSingleReadBytes", static_cast<jlong>(size),
                static_cast<jlong>(maxSingleReadBytes_));
    }
    if (size > static_cast<uint64_t>(std::numeric_limits<unsigned int>::max())
            || size > static_cast<uint64_t>(std::numeric_limits<jsize>::max())) {
        if (!restorePosition.restore()) {
            verifyStream(operation);
            throw NativeFailure(kReadFailed, operation,
                    "Unable to restore the stream position after rejecting a DSDIFF payload read.");
        }
        verifyStream(operation);
        throw NativeFailure(kResourceLimit, operation,
                "The DSDIFF chunk payload exceeds the TagLib ByteVector or JNI array limit.");
    }

    TagLib::ByteVector value;
    const bool read = readDsdiffBytesAt(*stream_, static_cast<uint64_t>(record.offset),
            static_cast<size_t>(size), &value);
    const bool restored = restorePosition.restore();
    if (!restored) {
        verifyStream(operation);
        throw NativeFailure(kReadFailed, operation,
                "Unable to restore the stream position after reading a DSDIFF chunk payload.");
    }
    verifyStream(operation);
    if (!read || static_cast<uint64_t>(value.size()) != size) {
        throw NativeFailure(kParserIncomplete, operation,
                "TagLib's DSDIFF source returned an incomplete chunk payload.");
    }
    return value;
}

} // namespace taglib_android::internal
