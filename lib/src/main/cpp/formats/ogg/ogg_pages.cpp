#include "native_bridge_internal.h"

namespace taglib_android::internal {

bool NativeSession::oggContainerInfo(
        std::vector<NativeOggPageRecord> *pages,
        std::vector<NativeOggStreamRecord> *streams
) {
    const char *operation = "oggContainerInfo";
    ensureOpen(operation);
    taglib_android::ScopedContainerBudget containerScope(containerBudgetState());
    if (pages == nullptr || streams == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "Ogg result destinations must not be null.");
    }
    auto *ogg = dynamic_cast<TagLib::Ogg::File *>(file_.get());
    if (ogg == nullptr) {
        verifyStream(operation);
        return false;
    }
    if (oggPageCacheValid_) {
        *pages = oggPageCache_;
        *streams = oggStreamCache_;
        verifyStream(operation);
        return true;
    }

    pages->clear();
    streams->clear();
    const TagLib::offset_t fileLength = file_->length();

    auto readExact = [&](TagLib::offset_t position, size_t length,
                         TagLib::ByteVector *result) -> bool {
        result->clear();
        file_->seek(position);
        size_t remaining = length;
        const size_t chunkLimit = std::max<size_t>(1U, maxSingleReadBytes_);
        while (remaining > 0U) {
            const size_t chunkSize = std::min(remaining, chunkLimit);
            const TagLib::ByteVector chunk = file_->readBlock(chunkSize);
            if (chunk.size() != chunkSize) return false;
            result->append(chunk);
            remaining -= chunkSize;
        }
        return true;
    };

    TagLib::offset_t capture = -1;
    if (fileLength >= 4) {
        TagLib::ByteVector prefix;
        if (!readExact(0, 4U, &prefix)) {
            verifyStream(operation);
            throw NativeFailure(kParserIncomplete, operation,
                    "The Ogg capture-pattern prefix could not be read completely.");
        }
        if (prefix.startsWith("OggS")) capture = 0;
    }

    TagLib::offset_t scanOffset = 0;
    std::string overlap;
    const size_t scanChunkLimit = std::max<size_t>(1U, maxSingleReadBytes_);
    while (capture < 0 && scanOffset < fileLength) {
        const size_t chunkSize = static_cast<size_t>(std::min<TagLib::offset_t>(
                static_cast<TagLib::offset_t>(scanChunkLimit), fileLength - scanOffset));
        TagLib::ByteVector chunk;
        if (!readExact(scanOffset, chunkSize, &chunk)) {
            verifyStream(operation);
            throw NativeFailure(kParserIncomplete, operation,
                    "The Ogg capture-pattern scan reached an incomplete read.");
        }
        std::string window = overlap;
        if (!chunk.isEmpty()) {
            window.append(chunk.data(), chunk.size());
        }
        const size_t match = window.find("OggS");
        if (match != std::string::npos) {
            capture = scanOffset - static_cast<TagLib::offset_t>(overlap.size())
                    + static_cast<TagLib::offset_t>(match);
            break;
        }
        overlap = window.size() <= 3U ? window : window.substr(window.size() - 3U);
        scanOffset += static_cast<TagLib::offset_t>(chunkSize);
    }
    if (capture < 0) {
        verifyStream(operation);
        return true;
    }

    std::map<uint32_t, NativeOggStreamRecord> grouped;
    uint64_t snapshotBytes = 0U;
    TagLib::offset_t offset = capture;
    constexpr uint64_t maximumPageBytes = 65307ULL;
    while (offset < fileLength) {
        if (!taglib_android::containerBudgetCheckLevel(
                    static_cast<unsigned int>(pages->size() + 1U))
                || !taglib_android::containerBudgetCountTotal()) {
            verifyBudgetState(operation);
        }

        TagLib::ByteVector fixedHeader;
        if (fileLength - offset < 27) {
            throw NativeFailure(kParserIncomplete, operation,
                    "An Ogg page header is incomplete or invalid.");
        }
        if (!readExact(offset, 27U, &fixedHeader)) {
            verifyStream(operation);
            throw NativeFailure(kParserIncomplete, operation,
                    "An Ogg page header is incomplete or invalid.");
        }
        if (fixedHeader.size() != 27U || !fixedHeader.startsWith("OggS")) {
            throw NativeFailure(kParserIncomplete, operation,
                    "An Ogg page header is incomplete or invalid.");
        }

        const unsigned int segmentCount =
                static_cast<unsigned char>(fixedHeader[26]);
        if (segmentCount == 0U) {
            throw NativeFailure(kParserIncomplete, operation,
                    "An Ogg page has an empty lacing table.");
        }
        TagLib::ByteVector lacing;
        if (!readExact(offset + 27, segmentCount, &lacing)) {
            verifyStream(operation);
            throw NativeFailure(kParserIncomplete, operation,
                    "An Ogg page lacing table is incomplete.");
        }
        if (lacing.size() != segmentCount) {
            throw NativeFailure(kParserIncomplete, operation,
                    "An Ogg page lacing table is incomplete.");
        }

        const uint32_t headerSize = 27U + segmentCount;
        uint64_t dataSize = 0U;
        int packetSize = 0;
        std::vector<int> fragments;
        fragments.reserve(segmentCount);
        bool lastPacketCompleted = true;
        for (unsigned int index = 0; index < segmentCount; ++index) {
            const int lace = static_cast<unsigned char>(lacing[index]);
            dataSize += static_cast<uint64_t>(lace);
            packetSize += lace;
            if (lace < 255) {
                fragments.push_back(packetSize);
                packetSize = 0;
            }
        }
        if (packetSize > 0) {
            fragments.push_back(packetSize);
            lastPacketCompleted = false;
        }

        const uint64_t pageSize = static_cast<uint64_t>(headerSize) + dataSize;
        if (pageSize > maximumPageBytes
                || pageSize > static_cast<uint64_t>(fileLength - offset)) {
            throw NativeFailure(kParserIncomplete, operation,
                    "An Ogg page exceeds its format or file boundary.");
        }

        NativeOggPageRecord page;
        page.fileOffset = static_cast<uint64_t>(offset);
        page.headerSizeBytes = headerSize;
        page.dataSizeBytes = static_cast<uint32_t>(dataSize);
        page.pageSizeBytes = static_cast<uint32_t>(pageSize);
        page.streamSerialNumber = fixedHeader.toUInt(14, false);
        page.pageSequenceNumber = fixedHeader.toUInt(18, false);
        page.absoluteGranularPosition = fixedHeader.toLongLong(6, false);
        const unsigned int flags = static_cast<unsigned char>(fixedHeader[5]);
        page.firstPacketContinued = (flags & 0x01U) != 0U;
        page.firstPageOfStream = (flags & 0x02U) != 0U;
        page.lastPageOfStream = (flags & 0x04U) != 0U;
        page.lastPacketCompleted = lastPacketCompleted;
        page.packetFragmentSizes = std::move(fragments);

        const uint64_t pageInfoBytes = 96ULL
                + static_cast<uint64_t>(page.packetFragmentSizes.size()) * sizeof(jint);
        if (pageInfoBytes > maxMetadataBytes_
                || pageInfoBytes > maxMetadataBytes_ - std::min(snapshotBytes, maxMetadataBytes_)) {
            const uint64_t attempted = pageInfoBytes > std::numeric_limits<uint64_t>::max() - snapshotBytes
                    ? std::numeric_limits<uint64_t>::max() : snapshotBytes + pageInfoBytes;
            throw NativeFailure(kResourceLimit, operation,
                    "Ogg page metadata exceeds maxMetadataBytes.", 0,
                    "maxMetadataBytes", static_cast<jlong>(attempted),
                    static_cast<jlong>(maxMetadataBytes_));
        }
        snapshotBytes += pageInfoBytes;

        auto &stream = grouped[page.streamSerialNumber];
        if (stream.pageCount == 0U) {
            stream.serialNumber = page.streamSerialNumber;
            stream.firstPageSequenceNumber = page.pageSequenceNumber;
            stream.firstGranulePosition = page.absoluteGranularPosition;
        }
        if (stream.pageCount == std::numeric_limits<uint32_t>::max()) {
            throw NativeFailure(kResourceLimit, operation,
                    "An Ogg logical stream contains too many pages.");
        }
        ++stream.pageCount;
        stream.lastPageSequenceNumber = page.pageSequenceNumber;
        stream.lastGranulePosition = page.absoluteGranularPosition;
        stream.hasBeginningOfStream = stream.hasBeginningOfStream || page.firstPageOfStream;
        stream.hasEndOfStream = stream.hasEndOfStream || page.lastPageOfStream;
        pages->push_back(std::move(page));
        offset += static_cast<TagLib::offset_t>(pageSize);
    }

    const uint64_t streamInfoBytes = static_cast<uint64_t>(grouped.size()) * 64ULL;
    if (streamInfoBytes > maxMetadataBytes_
            || streamInfoBytes > maxMetadataBytes_ - std::min(snapshotBytes, maxMetadataBytes_)) {
        throw NativeFailure(kResourceLimit, operation,
                "Ogg logical-stream metadata exceeds maxMetadataBytes.", 0,
                "maxMetadataBytes",
                static_cast<jlong>(snapshotBytes + streamInfoBytes),
                static_cast<jlong>(maxMetadataBytes_));
    }
    streams->reserve(grouped.size());
    for (const auto &entry : grouped) streams->push_back(entry.second);
    oggPageCache_ = *pages;
    oggStreamCache_ = *streams;
    oggPageCacheValid_ = true;
    verifyStream(operation);
    return true;
}


bool NativeSession::readOggPage(int index, NativeOggPageRecord *page, TagLib::ByteVector *bytes) {
    const char *operation = "readOggPage";
    ensureOpen(operation);
    if (index < 0 || page == nullptr || bytes == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The Ogg page index and result destinations must be valid.");
    }
    std::vector<NativeOggPageRecord> pages;
    std::vector<NativeOggStreamRecord> streams;
    if (!oggContainerInfo(&pages, &streams)) return false;
    if (static_cast<size_t>(index) >= pages.size()) {
        throw NativeFailure(kInvalidArgument, operation,
                "The requested Ogg page index is out of range.");
    }
    *page = pages[static_cast<size_t>(index)];
    if (page->pageSizeBytes > maxMetadataBytes_) {
        throw NativeFailure(kResourceLimit, operation,
                "The Ogg page exceeds maxMetadataBytes.", 0,
                "maxMetadataBytes", page->pageSizeBytes,
                static_cast<jlong>(maxMetadataBytes_));
    }
    file_->seek(static_cast<TagLib::offset_t>(page->fileOffset));
    bytes->clear();
    size_t remaining = page->pageSizeBytes;
    const size_t chunkLimit = std::max<size_t>(1U, maxSingleReadBytes_);
    while (remaining > 0U) {
        const size_t chunkSize = std::min(remaining, chunkLimit);
        const TagLib::ByteVector chunk = file_->readBlock(chunkSize);
        if (chunk.size() != chunkSize) break;
        bytes->append(chunk);
        remaining -= chunkSize;
    }
    if (bytes->size() != page->pageSizeBytes) {
        verifyStream(operation);
        throw NativeFailure(kParserIncomplete, operation,
                "The original Ogg page could not be read completely.");
    }
    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
