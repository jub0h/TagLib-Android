#include "formats/mp4/mp4_atoms.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <utility>

namespace taglib_android::internal {
namespace {

uint32_t readBigEndian32(const uint8_t *bytes) {
    return (static_cast<uint32_t>(bytes[0]) << 24U)
            | (static_cast<uint32_t>(bytes[1]) << 16U)
            | (static_cast<uint32_t>(bytes[2]) << 8U)
            | static_cast<uint32_t>(bytes[3]);
}

uint64_t readBigEndian64(const uint8_t *bytes) {
    return (static_cast<uint64_t>(readBigEndian32(bytes)) << 32U)
            | static_cast<uint64_t>(readBigEndian32(bytes + 4U));
}

bool checkedAdd(uint64_t left, uint64_t right, uint64_t *result) {
    if (result == nullptr || right > std::numeric_limits<uint64_t>::max() - left) {
        return false;
    }
    *result = left + right;
    return true;
}

std::string hexBytes(const uint8_t *bytes, size_t length) {
    static constexpr char kHex[] = "0123456789ABCDEF";
    std::string result;
    result.reserve(length * 2U);
    for (size_t index = 0U; index < length; ++index) {
        result.push_back(kHex[(bytes[index] >> 4U) & 0x0FU]);
        result.push_back(kHex[bytes[index] & 0x0FU]);
    }
    return result;
}

std::string displayFourCc(const std::array<uint8_t, 4> &bytes) {
    bool printableAscii = true;
    for (uint8_t byte : bytes) {
        if (byte < 0x20U || byte > 0x7EU) {
            printableAscii = false;
            break;
        }
    }
    if (printableAscii) {
        return std::string(bytes.begin(), bytes.end());
    }

    // Apple metadata uses the copyright and registered symbols as single-byte
    // Latin-1 FourCC prefixes (for example, 0xA9 + "nam" for "©nam").
    if ((bytes[0] == 0xA9U || bytes[0] == 0xAEU)
            && bytes[1] >= 0x20U && bytes[1] <= 0x7EU
            && bytes[2] >= 0x20U && bytes[2] <= 0x7EU
            && bytes[3] >= 0x20U && bytes[3] <= 0x7EU) {
        std::string result;
        result.push_back(static_cast<char>(0xC0U | (bytes[0] >> 6U)));
        result.push_back(static_cast<char>(0x80U | (bytes[0] & 0x3FU)));
        result.append(reinterpret_cast<const char *>(bytes.data() + 1U), 3U);
        return result;
    }
    return "0x" + hexBytes(bytes.data(), bytes.size());
}

class StreamPositionGuard final {
public:
    explicit StreamPositionGuard(CheckedFdIOStream &stream)
            : stream_(stream), originalPosition_(stream.tell()) {}

    ~StreamPositionGuard() {
        if (!stream_.hasError() && stream_.isOpen() && originalPosition_ >= 0) {
            stream_.seek(originalPosition_, TagLib::IOStream::Beginning);
        }
    }

    StreamPositionGuard(const StreamPositionGuard &) = delete;
    StreamPositionGuard &operator=(const StreamPositionGuard &) = delete;

private:
    CheckedFdIOStream &stream_;
    TagLib::offset_t originalPosition_;
};

void readExactAt(
        CheckedFdIOStream &stream,
        uint64_t offset,
        uint8_t *destination,
        size_t length,
        size_t maxSingleReadBytes
) {
    if ((destination == nullptr && length != 0U)
            || maxSingleReadBytes == 0U
            || offset > static_cast<uint64_t>(std::numeric_limits<TagLib::offset_t>::max())) {
        throw Mp4AtomScanException("An MP4 atom read request is invalid.");
    }

    stream.seek(static_cast<TagLib::offset_t>(offset), TagLib::IOStream::Beginning);
    if (stream.hasError()) {
        throw Mp4AtomScanException("The MP4 atom stream rejected a seek.");
    }

    size_t copied = 0U;
    while (copied < length) {
        const size_t chunk = std::min(maxSingleReadBytes, length - copied);
        const TagLib::ByteVector block = stream.readBlock(chunk);
        if (block.size() != chunk) {
            throw Mp4AtomScanException("The MP4 atom structure is truncated.");
        }
        std::memcpy(destination + copied, block.data(), chunk);
        copied += chunk;
    }
}

struct ParsedHeader final {
    uint64_t offset = 0U;
    uint64_t size = 0U;
    uint64_t end = 0U;
    uint32_t headerSize = 0U;
    bool extendedSize = false;
    bool hasUserType = false;
    std::string type;
    std::string userTypeHex;
};

ParsedHeader readHeader(
        CheckedFdIOStream &stream,
        uint64_t offset,
        uint64_t parentEnd,
        size_t maxSingleReadBytes
) {
    if (offset > parentEnd || parentEnd - offset < 8U) {
        throw Mp4AtomScanException("An MP4 atom container has a truncated child header.");
    }

    std::array<uint8_t, 8> baseHeader{};
    readExactAt(stream, offset, baseHeader.data(), baseHeader.size(), maxSingleReadBytes);
    const uint32_t size32 = readBigEndian32(baseHeader.data());
    const std::array<uint8_t, 4> typeBytes{
            baseHeader[4], baseHeader[5], baseHeader[6], baseHeader[7]};

    ParsedHeader result;
    result.offset = offset;
    result.headerSize = 8U;
    result.extendedSize = size32 == 1U;
    result.type = displayFourCc(typeBytes);

    if (size32 == 1U) {
        if (parentEnd - offset < 16U) {
            throw Mp4AtomScanException("An extended-size MP4 atom has a truncated header.");
        }
        std::array<uint8_t, 8> extended{};
        readExactAt(stream, offset + 8U, extended.data(), extended.size(), maxSingleReadBytes);
        result.size = readBigEndian64(extended.data());
        result.headerSize += 8U;
    } else if (size32 == 0U) {
        result.size = parentEnd - offset;
    } else {
        result.size = size32;
    }

    if (result.type == "uuid") {
        uint64_t userTypeOffset = 0U;
        if (!checkedAdd(offset, result.headerSize, &userTypeOffset)
                || parentEnd - offset < static_cast<uint64_t>(result.headerSize) + 16U) {
            throw Mp4AtomScanException("A UUID MP4 atom has a truncated user-type header.");
        }
        std::array<uint8_t, 16> userType{};
        readExactAt(stream, userTypeOffset, userType.data(), userType.size(), maxSingleReadBytes);
        result.userTypeHex = hexBytes(userType.data(), userType.size());
        result.hasUserType = true;
        result.headerSize += 16U;
    }

    if (result.size < result.headerSize) {
        throw Mp4AtomScanException("An MP4 atom declares a size smaller than its header.");
    }
    if (!checkedAdd(offset, result.size, &result.end)
            || result.end > parentEnd || result.end <= offset) {
        throw Mp4AtomScanException("An MP4 atom extends beyond its containing region.");
    }
    return result;
}

bool isContainerType(const std::string &type) {
    static const std::array<const char *, 35> kContainers{
            "moov", "trak", "mdia", "minf", "stbl", "edts", "dinf", "mvex",
            "moof", "traf", "mfra", "udta", "meta", "ilst", "tref", "sinf",
            "schi", "iprp", "ipco", "iref", "grpl", "wave", "hnti",
            "hinf", "strk", "strd", "rmra", "rmda", "clip", "matt", "kmat",
            "tapt", "gmhd", "dref", "stsd"};
    return std::any_of(kContainers.begin(), kContainers.end(), [&](const char *candidate) {
        return type == candidate;
    });
}

uint64_t childPrefixBytes(const std::string &type) {
    if (type == "meta") {
        return 4U; // FullBox version and flags.
    }
    if (type == "stsd" || type == "dref") {
        return 8U; // FullBox header followed by entry_count.
    }
    if (type == "iref") {
        return 4U; // FullBox version and flags.
    }
    return 0U;
}

class Scanner final {
public:
    Scanner(CheckedFdIOStream &stream, const Mp4AtomScanLimits &limits)
            : stream_(stream), limits_(limits), totalItems_(0U) {}

    std::vector<NativeMp4AtomRecord> run() {
        const TagLib::offset_t rawLength = stream_.length();
        if (stream_.hasError()) {
            throw Mp4AtomScanException("Unable to determine the MP4 source length.");
        }
        if (rawLength < 8) {
            throw Mp4AtomScanException("The source is too small to contain an MP4 atom.");
        }
        const uint64_t length = static_cast<uint64_t>(rawLength);
        std::vector<jint> rootPath;
        parseChildren(0U, length, 0U, rootPath);
        return std::move(records_);
    }

private:
    void countItem(uint64_t parentCount) {
        if (parentCount > limits_.maxItemsPerLevel) {
            throw Mp4AtomScanException(
                    "An MP4 atom container exceeds maxContainerItemsPerLevel.",
                    "maxContainerItemsPerLevel", parentCount, limits_.maxItemsPerLevel);
        }
        if (totalItems_ >= limits_.maxTotalItems) {
            const uint64_t actual = totalItems_ == std::numeric_limits<uint64_t>::max()
                    ? totalItems_ : totalItems_ + 1U;
            throw Mp4AtomScanException(
                    "The MP4 atom count exceeds maxTotalContainerItems.",
                    "maxTotalContainerItems", actual, limits_.maxTotalItems);
        }
        if (totalItems_ >= limits_.maxTextFields) {
            const uint64_t actual = totalItems_ == std::numeric_limits<uint64_t>::max()
                    ? totalItems_ : totalItems_ + 1U;
            throw Mp4AtomScanException(
                    "The MP4 atom count exceeds maxTextFields.",
                    "maxTextFields", actual, limits_.maxTextFields);
        }
        ++totalItems_;
    }

    NativeMp4AtomRecord makeRecord(
            const ParsedHeader &header,
            unsigned int depth,
            const std::vector<jint> &path,
            bool container
    ) const {
        NativeMp4AtomRecord record;
        record.path = path;
        record.type = header.type;
        record.offsetBytes = header.offset;
        record.sizeBytes = header.size;
        record.headerSizeBytes = static_cast<jint>(header.headerSize);
        record.payloadSizeBytes = header.size - header.headerSize;
        record.depth = static_cast<jint>(depth);
        record.isContainer = container;
        record.usesExtendedSize = header.extendedSize;
        record.userTypeHex = header.userTypeHex;
        return record;
    }

    void parseSampleEntries(
            uint64_t start,
            uint64_t end,
            unsigned int depth,
            const std::vector<jint> &parentPath,
            uint32_t entryCount
    ) {
        if (depth > limits_.maxDepth) {
            throw Mp4AtomScanException("The MP4 atom tree exceeds maxContainerDepth.",
                    "maxContainerDepth", depth, limits_.maxDepth);
        }
        if (entryCount > limits_.maxItemsPerLevel) {
            throw Mp4AtomScanException("An MP4 sample-description table exceeds maxContainerItemsPerLevel.",
                    "maxContainerItemsPerLevel", entryCount, limits_.maxItemsPerLevel);
        }

        uint64_t cursor = start;
        for (uint32_t index = 0U; index < entryCount; ++index) {
            ParsedHeader header = readHeader(stream_, cursor, end, limits_.maxSingleReadBytes);
            countItem(static_cast<uint64_t>(index) + 1U);
            std::vector<jint> path = parentPath;
            path.push_back(static_cast<jint>(index));
            records_.push_back(makeRecord(header, depth, path, false));
            cursor = header.end;
        }
        if (cursor != end) {
            throw Mp4AtomScanException("An MP4 sample-description table has trailing or unaccounted bytes.");
        }
    }

    void parseChildren(
            uint64_t start,
            uint64_t end,
            unsigned int depth,
            const std::vector<jint> &parentPath
    ) {
        if (depth > limits_.maxDepth) {
            throw Mp4AtomScanException("The MP4 atom tree exceeds maxContainerDepth.",
                    "maxContainerDepth", depth, limits_.maxDepth);
        }

        uint64_t cursor = start;
        uint64_t childCount = 0U;
        while (cursor < end) {
            const uint64_t remaining = end - cursor;
            if (remaining < 8U) {
                throw Mp4AtomScanException("An MP4 atom container ends with an incomplete child header.");
            }
            if (childCount == std::numeric_limits<uint64_t>::max()) {
                throw Mp4AtomScanException("The MP4 child count overflowed.");
            }
            ++childCount;
            countItem(childCount);

            ParsedHeader header = readHeader(stream_, cursor, end, limits_.maxSingleReadBytes);
            std::vector<jint> path = parentPath;
            path.push_back(static_cast<jint>(childCount - 1U));
            const bool container = isContainerType(header.type);
            records_.push_back(makeRecord(header, depth, path, container));

            if (container) {
                const uint64_t prefix = childPrefixBytes(header.type);
                if (header.size - header.headerSize < prefix) {
                    throw Mp4AtomScanException("An MP4 container is smaller than its required prefix.");
                }
                uint64_t childStart = 0U;
                if (!checkedAdd(header.offset, header.headerSize + prefix, &childStart)
                        || childStart > header.end) {
                    throw Mp4AtomScanException("An MP4 container child offset overflowed.");
                }

                if (header.type == "stsd" || header.type == "dref") {
                    std::array<uint8_t, 4> entryCountBytes{};
                    readExactAt(stream_, header.offset + header.headerSize + 4U,
                            entryCountBytes.data(), entryCountBytes.size(), limits_.maxSingleReadBytes);
                    const uint32_t entryCount = readBigEndian32(entryCountBytes.data());
                    const std::vector<jint> containerPath = path;
                    parseSampleEntries(childStart, header.end, depth + 1U,
                            containerPath, entryCount);
                } else {
                    parseChildren(childStart, header.end, depth + 1U, path);
                }
            }
            cursor = header.end;
        }
    }

    CheckedFdIOStream &stream_;
    const Mp4AtomScanLimits &limits_;
    uint64_t totalItems_;
    std::vector<NativeMp4AtomRecord> records_;
};

void readSequential(
        CheckedFdIOStream &stream,
        uint8_t *destination,
        size_t length,
        size_t maxSingleReadBytes
) {
    size_t copied = 0U;
    while (copied < length) {
        const size_t chunk = std::min(maxSingleReadBytes, length - copied);
        const TagLib::ByteVector block = stream.readBlock(chunk);
        if (block.size() != chunk) {
            throw Mp4AtomScanException("The requested MP4 atom payload is truncated.");
        }
        std::memcpy(destination + copied, block.data(), chunk);
        copied += chunk;
    }
}

} // namespace

Mp4AtomScanException::Mp4AtomScanException(std::string detail)
        : std::runtime_error(std::move(detail)), actualValue_(0U), maximumValue_(0U) {}

Mp4AtomScanException::Mp4AtomScanException(
        std::string detail,
        std::string resourceName,
        uint64_t actualValue,
        uint64_t maximumValue
)
        : std::runtime_error(std::move(detail)),
          resourceName_(std::move(resourceName)),
          actualValue_(actualValue),
          maximumValue_(maximumValue) {}

bool Mp4AtomScanException::isResourceLimit() const noexcept {
    return !resourceName_.empty();
}

const std::string &Mp4AtomScanException::resourceName() const noexcept {
    return resourceName_;
}

uint64_t Mp4AtomScanException::actualValue() const noexcept {
    return actualValue_;
}

uint64_t Mp4AtomScanException::maximumValue() const noexcept {
    return maximumValue_;
}

std::vector<NativeMp4AtomRecord> scanMp4Atoms(
        CheckedFdIOStream &stream,
        const Mp4AtomScanLimits &limits
) {
    if (limits.maxDepth == 0U || limits.maxItemsPerLevel == 0U
            || limits.maxTotalItems == 0U || limits.maxTextFields == 0U
            || limits.maxSingleReadBytes == 0U) {
        throw Mp4AtomScanException("The MP4 atom scan limits are invalid.");
    }

    StreamPositionGuard positionGuard(stream);
    Scanner scanner(stream, limits);
    return scanner.run();
}

std::vector<uint8_t> readMp4AtomPayload(
        CheckedFdIOStream &stream,
        const NativeMp4AtomRecord &atom,
        uint64_t maximumBytes,
        size_t maxSingleReadBytes
) {
    if (atom.isContainer || atom.type == "mdat") {
        throw Mp4AtomScanException("Payload reads are not supported for MP4 containers or mdat.");
    }
    if (atom.payloadSizeBytes > maximumBytes) {
        throw Mp4AtomScanException(
                "The MP4 atom payload exceeds maxMetadataBytes.",
                "maxMetadataBytes", atom.payloadSizeBytes, maximumBytes);
    }
    if (atom.payloadSizeBytes > static_cast<uint64_t>(std::numeric_limits<size_t>::max())
            || atom.payloadSizeBytes > static_cast<uint64_t>(std::numeric_limits<jint>::max())
            || maxSingleReadBytes == 0U) {
        throw Mp4AtomScanException("The MP4 atom payload cannot be represented by the public byte-array API.");
    }

    std::vector<uint8_t> result(static_cast<size_t>(atom.payloadSizeBytes));
    StreamPositionGuard positionGuard(stream);
    uint64_t payloadOffset = 0U;
    if (!checkedAdd(atom.offsetBytes, static_cast<uint64_t>(atom.headerSizeBytes), &payloadOffset)
            || payloadOffset > static_cast<uint64_t>(std::numeric_limits<TagLib::offset_t>::max())) {
        throw Mp4AtomScanException("The MP4 atom payload offset overflowed.");
    }
    stream.seek(static_cast<TagLib::offset_t>(payloadOffset), TagLib::IOStream::Beginning);
    if (stream.hasError()) {
        throw Mp4AtomScanException("The MP4 atom payload seek failed.");
    }
    if (!result.empty()) {
        readSequential(stream, result.data(), result.size(), maxSingleReadBytes);
    }
    return result;
}

} // namespace taglib_android::internal
