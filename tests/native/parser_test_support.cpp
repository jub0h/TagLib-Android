#include "parser_test_support.h"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cstdint>
#include <memory>
#include <limits>
#include <new>
#include <string>
#include <unistd.h>
#include <vector>

#include <fcntl.h>
#include <sys/stat.h>

#include "checked_fd_io_stream.h"
#include "taglib_android_compression_budget.h"
#include "taglib_android_container_budget.h"
#include "apefile.h"
#include "asffile.h"
#include "aifffile.h"
#include "dsdifffile.h"
#include "dsffile.h"
#include "flacfile.h"
#include "itfile.h"
#include "matroskafile.h"
#include "modfile.h"
#include "mpcfile.h"
#include "mpegfile.h"
#include "mp4file.h"
#include "oggflacfile.h"
#include "opusfile.h"
#include "s3mfile.h"
#include "shortenfile.h"
#include "speexfile.h"
#include "trueaudiofile.h"
#include "vorbisfile.h"
#include "wavfile.h"
#include "wavpackfile.h"
#include "xmfile.h"

namespace taglib_android::testing {
namespace {

int createInputFile(const uint8_t *data, size_t size) {
    char path[] = "/tmp/taglib-android-fuzz-XXXXXX";
    const int descriptor = ::mkstemp(path);
    if (descriptor < 0) {
        return -1;
    }
    (void) ::unlink(path);

    size_t offset = 0;
    while (offset < size) {
        const ssize_t written = ::write(descriptor, data + offset, size - offset);
        if (written > 0) {
            offset += static_cast<size_t>(written);
            continue;
        }
        if (written < 0 && errno == EINTR) {
            continue;
        }
        (void) ::close(descriptor);
        return -1;
    }

    if (::lseek(descriptor, 0, SEEK_SET) < 0) {
        (void) ::close(descriptor);
        return -1;
    }
    return descriptor;
}

class FaultInjectingIOStream final : public TagLib::IOStream {
public:
    FaultInjectingIOStream(const uint8_t *data, size_t size,
                           size_t maxReadChunk, size_t failAfterBytes)
            : position_(0U), maxReadChunk_(maxReadChunk == 0U ? 1U : maxReadChunk),
              failAfterBytes_(failAfterBytes), bytesRead_(0U), readCalls_(0U),
              inRangeReadCalls_(0U), injectedErrorObserved_(false), error_(false) {
        if (size > 0U) {
            data_.assign(data, data + size);
        }
    }

    TagLib::FileName name() const override { return "taglib-android-fault-stream"; }

    TagLib::ByteVector readBlock(size_t requestedLength) override {
        ++readCalls_;
        if (error_ || requestedLength == 0U || position_ >= data_.size()) {
            return {};
        }
        ++inRangeReadCalls_;
        if (position_ >= failAfterBytes_) {
            injectedErrorObserved_ = true;
            error_ = true;
            return {};
        }
        const size_t available = data_.size() - position_;
        const size_t beforeFailure = failAfterBytes_ - position_;
        const size_t count = std::min({requestedLength, maxReadChunk_, available, beforeFailure});
        if (count == 0U) {
            injectedErrorObserved_ = true;
            error_ = true;
            return {};
        }
        TagLib::ByteVector result(data_.data() + position_, static_cast<unsigned int>(count));
        position_ += count;
        bytesRead_ += count;
        return result;
    }

    void writeBlock(const TagLib::ByteVector &) override { error_ = true; }
    void insert(const TagLib::ByteVector &, TagLib::offset_t, size_t) override { error_ = true; }
    void removeBlock(TagLib::offset_t, size_t) override { error_ = true; }
    bool readOnly() const override { return true; }
    bool isOpen() const override { return true; }

    void seek(TagLib::offset_t offset, Position origin) override {
        if (error_) return;
        TagLib::offset_t base = 0;
        if (origin == Current) base = static_cast<TagLib::offset_t>(position_);
        else if (origin == End) base = static_cast<TagLib::offset_t>(data_.size());
        else if (origin != Beginning) { error_ = true; return; }
        if ((offset < 0 && offset < -base)
                || (offset > 0 && base > std::numeric_limits<TagLib::offset_t>::max() - offset)) {
            error_ = true;
            return;
        }
        const TagLib::offset_t target = base + offset;
        if (target < 0) { error_ = true; return; }
        position_ = static_cast<size_t>(target);
    }

    TagLib::offset_t tell() const override { return static_cast<TagLib::offset_t>(position_); }
    TagLib::offset_t length() override { return static_cast<TagLib::offset_t>(data_.size()); }
    void truncate(TagLib::offset_t) override { error_ = true; }
    bool injectedErrorObserved() const { return injectedErrorObserved_; }
    bool hasError() const { return error_; }
    uint64_t bytesRead() const { return bytesRead_; }
    uint64_t readCalls() const { return readCalls_; }
    uint64_t inRangeReadCalls() const { return inRangeReadCalls_; }

private:
    std::vector<char> data_;
    size_t position_;
    size_t maxReadChunk_;
    size_t failAfterBytes_;
    uint64_t bytesRead_;
    uint64_t readCalls_;
    uint64_t inRangeReadCalls_;
    bool injectedErrorObserved_;
    bool error_;
};

bool runParser(ParserFormat format, TagLib::IOStream *stream) {
    switch (format) {
        case ParserFormat::Id3: {
            TagLib::MPEG::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::Flac: {
            TagLib::FLAC::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::OggVorbis: {
            TagLib::Ogg::Vorbis::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::OggFlac: {
            TagLib::Ogg::FLAC::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::OggOpus: {
            TagLib::Ogg::Opus::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::OggSpeex: {
            TagLib::Ogg::Speex::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::Mp4: {
            TagLib::MP4::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::Ape: {
            TagLib::APE::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::Asf: {
            TagLib::ASF::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::Wav: {
            TagLib::RIFF::WAV::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::Aiff: {
            TagLib::RIFF::AIFF::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::Dsf: {
            TagLib::DSF::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::Dsdiff: {
            TagLib::DSDIFF::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::Mpc: {
            TagLib::MPC::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::Shorten: {
            TagLib::Shorten::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::TrueAudio: {
            TagLib::TrueAudio::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::WavPack: {
            TagLib::WavPack::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::Matroska: {
            TagLib::Matroska::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::Mod: {
            TagLib::Mod::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::It: {
            TagLib::IT::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::S3m: {
            TagLib::S3M::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
        case ParserFormat::Xm: {
            TagLib::XM::File parser(stream, false, TagLib::AudioProperties::Fast);
            return parser.isValid();
        }
    }
    return false;
}

} // namespace

ParseResult parseBytes(ParserFormat format, const uint8_t *data, size_t size,
                       uint64_t maxScanBytes, unsigned int maxContainerItems,
                       uint64_t maxCompressionRatio, unsigned int maxContainerDepth,
                       unsigned int maxContainerItemsPerLevel) {
    ParseResult result;
    if ((data == nullptr && size != 0U) || size > 16U * 1024U * 1024U) {
        return result;
    }

    const int descriptor = createInputFile(data, size);
    if (descriptor < 0) {
        result.ioError = true;
        return result;
    }

    auto stream = std::make_unique<taglib_android::CheckedFdIOStream>(
            descriptor, true, 1024U * 1024U,
            taglib_android::ScanBudgetLimits{maxScanBytes, 100000U, 100000U});

    taglib_android::ContainerBudgetState containerState;
    containerState.limits.maxTotalContainerItems = maxContainerItems;
    containerState.limits.maxContainerDepth = maxContainerDepth;
    containerState.limits.maxContainerItemsPerLevel = maxContainerItemsPerLevel;
    taglib_android::ScopedContainerBudget containerScope(containerState);
    taglib_android::CompressionBudgetState compressionState;
    compressionState.limits.maxCompressionRatio = maxCompressionRatio;
    taglib_android::ScopedCompressionBudget compressionScope(compressionState);

    try {
        result.parserValid = runParser(format, stream.get());
    } catch (const std::bad_alloc &) {
        throw;
    } catch (...) {
        // Parser exceptions are recorded as a failed parse, not treated as valid input.
        result.parserException = true;
    }

    result.ioError = stream->hasError();
    result.ioErrorNumber = stream->errorNumber();
    result.resourceLimitExceeded = stream->resourceLimitExceeded()
            || containerState.resourceLimitExceeded
            || compressionState.failure == taglib_android::CompressionFailure::ResourceLimit;
    if (stream->resourceLimitExceeded()) {
        result.resourceLimitName = stream->resourceLimitName();
    } else if (containerState.resourceLimitExceeded) {
        result.resourceLimitName = containerState.resourceName;
    } else if (compressionState.failure == taglib_android::CompressionFailure::ResourceLimit) {
        result.resourceLimitName = compressionState.resourceName;
    }
    result.containerItems = containerState.totalItems;
    result.maxContainerDepth = containerState.maxDepthReached;
    result.decompressionOperations = compressionState.operations;
    result.bytesRead = stream->bytesRead();
    result.readCalls = stream->readCalls();
    result.seekCalls = stream->seekCalls();
    return result;
}

FaultParseResult parseWithInjectedFault(ParserFormat format, const uint8_t *data,
                                               size_t size, size_t maxReadChunk,
                                               size_t failAfterBytes) {
    FaultParseResult result;
    if ((data == nullptr && size != 0U) || size > 16U * 1024U * 1024U) {
        return result;
    }
    FaultInjectingIOStream stream(data, size, maxReadChunk, failAfterBytes);
    taglib_android::ContainerBudgetState containerState;
    taglib_android::ScopedContainerBudget containerScope(containerState);
    taglib_android::CompressionBudgetState compressionState;
    taglib_android::ScopedCompressionBudget compressionScope(compressionState);
    try {
        result.parserValid = runParser(format, &stream);
    } catch (const std::bad_alloc &) {
        throw;
    } catch (...) {
        result.parserException = true;
    }
    result.injectedErrorObserved = stream.injectedErrorObserved();
    result.bytesRead = stream.bytesRead();
    result.readCalls = stream.readCalls();
    result.inRangeReadCalls = stream.inRangeReadCalls();
    return result;
}

bool runStreamBudgetRegression() {
    const uint8_t bytes[] = {'T', 'A', 'G', 'L', 'I', 'B'};
    const int invalidBudgetDescriptor = createInputFile(bytes, sizeof(bytes));
    if (invalidBudgetDescriptor < 0) {
        return false;
    }
    taglib_android::CheckedFdIOStream invalidBudget(
            invalidBudgetDescriptor, true, sizeof(bytes),
            taglib_android::ScanBudgetLimits{0U, 1U, 1U});
    if (invalidBudget.errorNumber() != EINVAL) {
        return false;
    }

    const int invalidReadCeilingDescriptor = createInputFile(bytes, sizeof(bytes));
    if (invalidReadCeilingDescriptor < 0) {
        return false;
    }
    taglib_android::CheckedFdIOStream invalidReadCeiling(
            invalidReadCeilingDescriptor, true, 0U,
            taglib_android::ScanBudgetLimits{sizeof(bytes), 1U, 1U});
    if (invalidReadCeiling.errorNumber() != EINVAL) {
        return false;
    }

    const int exactDescriptor = createInputFile(bytes, sizeof(bytes));
    if (exactDescriptor < 0) {
        return false;
    }
    taglib_android::CheckedFdIOStream exact(
            exactDescriptor, true, sizeof(bytes),
            taglib_android::ScanBudgetLimits{sizeof(bytes), 2U, 2U});
    const TagLib::ByteVector exactRead = exact.readBlock(sizeof(bytes));
    if (exactRead.size() != sizeof(bytes) || exact.hasError()
            || exact.resourceLimitExceeded() || exact.bytesRead() != sizeof(bytes)) {
        return false;
    }

    const int belowDescriptor = createInputFile(bytes, sizeof(bytes));
    if (belowDescriptor < 0) {
        return false;
    }
    taglib_android::CheckedFdIOStream below(
            belowDescriptor, true, sizeof(bytes),
            taglib_android::ScanBudgetLimits{sizeof(bytes), 2U, 2U});
    const TagLib::ByteVector belowRead = below.readBlock(sizeof(bytes) - 1U);
    if (belowRead.size() != sizeof(bytes) - 1U || below.hasError()
            || below.resourceLimitExceeded() || below.bytesRead() != sizeof(bytes) - 1U) {
        return false;
    }

    const int singleReadDescriptor = createInputFile(bytes, sizeof(bytes));
    if (singleReadDescriptor < 0) {
        return false;
    }
    taglib_android::CheckedFdIOStream singleRead(
            singleReadDescriptor, true, sizeof(bytes) - 1U,
            taglib_android::ScanBudgetLimits{sizeof(bytes), 2U, 2U});
    (void) singleRead.readBlock(sizeof(bytes));
    if (!singleRead.resourceLimitExceeded()
            || std::string(singleRead.resourceLimitName()) != "maxSingleReadBytes"
            || singleRead.bytesRead() != 0U) {
        return false;
    }

    const int overDescriptor = createInputFile(bytes, sizeof(bytes));
    if (overDescriptor < 0) {
        return false;
    }
    taglib_android::CheckedFdIOStream over(
            overDescriptor, true, sizeof(bytes),
            taglib_android::ScanBudgetLimits{sizeof(bytes) - 1U, 2U, 2U});
    (void) over.readBlock(sizeof(bytes));
    if (!over.resourceLimitExceeded()
            || std::string(over.resourceLimitName()) != "maxScanBytes"
            || over.bytesRead() != 0U) {
        return false;
    }

    const int operationsDescriptor = createInputFile(bytes, sizeof(bytes));
    if (operationsDescriptor < 0) {
        return false;
    }
    taglib_android::CheckedFdIOStream operations(
            operationsDescriptor, true, 2U,
            taglib_android::ScanBudgetLimits{sizeof(bytes), 1U, 2U});
    (void) operations.readBlock(2U);
    (void) operations.readBlock(2U);
    if (!operations.resourceLimitExceeded()
            || std::string(operations.resourceLimitName()) != "maxScanReadOperations"
            || operations.bytesRead() != 2U) {
        return false;
    }

    const int changedSourceDescriptor = createInputFile(bytes, sizeof(bytes));
    if (changedSourceDescriptor < 0) {
        return false;
    }
    taglib_android::CheckedFdIOStream changedSource(
            changedSourceDescriptor, true, sizeof(bytes),
            taglib_android::ScanBudgetLimits{sizeof(bytes), 2U, 2U});
    if (::ftruncate(changedSource.descriptor(), 3) != 0) {
        return false;
    }
    const TagLib::ByteVector shortRead = changedSource.readBlock(sizeof(bytes));
    if (shortRead.size() != 3U || !changedSource.eof()
            || changedSource.hasError() || changedSource.bytesRead() != 3U) {
        return false;
    }

    const int readOnlyDescriptor = createInputFile(bytes, sizeof(bytes));
    if (readOnlyDescriptor < 0) {
        return false;
    }
    taglib_android::CheckedFdIOStream readOnly(
            readOnlyDescriptor, true, sizeof(bytes),
            taglib_android::ScanBudgetLimits{sizeof(bytes), 2U, 2U});
    readOnly.writeBlock(TagLib::ByteVector("X", 1U));
    char originalFirstByte = 0;
    if (readOnly.errorNumber() != EBADF
            || ::pread(readOnly.descriptor(), &originalFirstByte, 1U, 0) != 1
            || originalFirstByte != static_cast<char>(bytes[0])) {
        return false;
    }

    const int seekDescriptor = createInputFile(bytes, sizeof(bytes));
    if (seekDescriptor < 0) {
        return false;
    }
    taglib_android::CheckedFdIOStream seeks(
            seekDescriptor, true, sizeof(bytes),
            taglib_android::ScanBudgetLimits{sizeof(bytes), 2U, 1U});
    seeks.seek(1, TagLib::IOStream::Beginning);
    seeks.seek(2, TagLib::IOStream::Beginning);
    if (!seeks.resourceLimitExceeded()
            || std::string(seeks.resourceLimitName()) != "maxScanSeekOperations"
            || seeks.seekCalls() != 2U) {
        return false;
    }

    const int overflowSeekDescriptor = createInputFile(bytes, sizeof(bytes));
    if (overflowSeekDescriptor < 0) {
        return false;
    }
    taglib_android::CheckedFdIOStream overflowSeek(
            overflowSeekDescriptor, true, sizeof(bytes),
            taglib_android::ScanBudgetLimits{sizeof(bytes), 2U, 2U});
    overflowSeek.seek(std::numeric_limits<TagLib::offset_t>::max(), TagLib::IOStream::Beginning);
    if (overflowSeek.hasError() || overflowSeek.tell()
            != std::numeric_limits<TagLib::offset_t>::max()) {
        return false;
    }
    overflowSeek.seek(1, TagLib::IOStream::Current);
    if (overflowSeek.errorNumber() != EOVERFLOW
            || overflowSeek.tell()
                    != std::numeric_limits<TagLib::offset_t>::max()) {
        return false;
    }

    const int negativeSeekDescriptor = createInputFile(bytes, sizeof(bytes));
    if (negativeSeekDescriptor < 0) {
        return false;
    }
    taglib_android::CheckedFdIOStream negativeSeek(
            negativeSeekDescriptor, true, sizeof(bytes),
            taglib_android::ScanBudgetLimits{sizeof(bytes), 2U, 2U});
    negativeSeek.seek(-1, TagLib::IOStream::Beginning);
    if (negativeSeek.errorNumber() != EINVAL || negativeSeek.tell() != 0) {
        return false;
    }

    taglib_android::ContainerBudgetState containerState;
    containerState.limits.maxTotalContainerItems = 1U;
    taglib_android::ScopedContainerBudget containerScope(containerState);
    if (!taglib_android::containerBudgetCountTotal()
            || taglib_android::containerBudgetCountTotal()
            || !containerState.resourceLimitExceeded
            || containerState.resourceName != "maxTotalContainerItems") {
        return false;
    }

    taglib_android::ContainerBudgetState depthState;
    depthState.limits.maxContainerDepth = 2U;
    taglib_android::ScopedContainerBudget depthScope(depthState);
    if (!taglib_android::containerBudgetCheckDepth(1U)
            || !taglib_android::containerBudgetCheckDepth(2U)
            || taglib_android::containerBudgetCheckDepth(3U)
            || !depthState.resourceLimitExceeded
            || depthState.resourceName != "maxContainerDepth") {
        return false;
    }

    taglib_android::ContainerBudgetState levelState;
    levelState.limits.maxContainerItemsPerLevel = 1U;
    taglib_android::ScopedContainerBudget levelScope(levelState);
    if (!taglib_android::containerBudgetCheckLevel(1U)
            || taglib_android::containerBudgetCheckLevel(2U)
            || !levelState.resourceLimitExceeded
            || levelState.resourceName != "maxContainerItemsPerLevel") {
        return false;
    }

    taglib_android::ContainerBudgetState declaredBoundaryState;
    declaredBoundaryState.limits.maxTotalContainerItems = 2U;
    taglib_android::ScopedContainerBudget declaredBoundaryScope(declaredBoundaryState);
    if (!taglib_android::containerBudgetCheckDeclared(2U)
            || taglib_android::containerBudgetCheckDeclared(3U)
            || !declaredBoundaryState.resourceLimitExceeded
            || declaredBoundaryState.resourceName != "maxTotalContainerItems"
            || declaredBoundaryState.actualValue != 3
            || declaredBoundaryState.maximumValue != 2) {
        return false;
    }

    taglib_android::ContainerBudgetState exactDepthState;
    exactDepthState.limits.maxContainerDepth = 2U;
    taglib_android::ScopedContainerBudget exactDepthScope(exactDepthState);
    if (!taglib_android::containerBudgetCheckDepth(2U)
            || taglib_android::containerBudgetCheckDepth(3U)
            || !exactDepthState.resourceLimitExceeded
            || exactDepthState.resourceName != "maxContainerDepth"
            || exactDepthState.maxDepthReached != 3U) {
        return false;
    }

    taglib_android::ContainerBudgetState exactLevelState;
    exactLevelState.limits.maxContainerItemsPerLevel = 2U;
    taglib_android::ScopedContainerBudget exactLevelScope(exactLevelState);
    if (!taglib_android::containerBudgetCheckLevel(2U)
            || taglib_android::containerBudgetCheckLevel(3U)
            || !exactLevelState.resourceLimitExceeded
            || exactLevelState.resourceName != "maxContainerItemsPerLevel") {
        return false;
    }

    taglib_android::CompressionBudgetState operationState;
    operationState.limits.maxDecompressionOperations = 0U;
    taglib_android::ScopedCompressionBudget operationScope(operationState);
    const TagLib::ByteVector operationInput("a", 1U);
    (void) taglib_android::decompressId3Frame(operationInput, 0U, 1U, 1U);
    if (operationState.failure != taglib_android::CompressionFailure::ResourceLimit
            || operationState.resourceName != "maxDecompressionOperations") {
        return false;
    }

    taglib_android::CompressionBudgetState compressionState;
    compressionState.limits.maxCompressionRatio = 2U;
    taglib_android::ScopedCompressionBudget compressionScope(compressionState);
    const TagLib::ByteVector compressedInput("abc", 3U);
    const TagLib::ByteVector expanded = taglib_android::decompressId3Frame(
            compressedInput, 0U, 1U, 3U);
    if (!expanded.isEmpty()
            || compressionState.failure != taglib_android::CompressionFailure::ResourceLimit
            || compressionState.resourceName != "maxCompressionRatio") {
        return false;
    }
    return true;
}

} // namespace taglib_android::testing
