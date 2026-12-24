#include "common/checked_fd_io_stream.h"

#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstdint>
#include <limits>
#include <new>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

#include "tbytevector.h"

namespace taglib_android {

static_assert(sizeof(off_t) >= sizeof(int64_t),
              "TagLib-Android requires 64-bit file offsets on every ABI.");

CheckedFdIOStream::CheckedFdIOStream(
        int ownedDescriptor,
        bool readOnly,
        size_t maxSingleReadBytes,
        ScanBudgetLimits scanLimits
) noexcept
        : descriptor_(ownedDescriptor),
          readOnly_(readOnly),
          position_(0),
          knownLength_(0),
          errorNumber_(0),
          eof_(false),
          resourceLimitExceeded_(false),
          resourceLimitName_(""),
          resourceLimitActualValue_(-1),
          resourceLimitMaximumValue_(-1),
          maxSingleReadBytes_(maxSingleReadBytes),
          scanLimits_(scanLimits),
          bytesRead_(0U),
          readCalls_(0U),
          seekCalls_(0U) {
    if (maxSingleReadBytes_ == 0U
            || maxSingleReadBytes_ > static_cast<size_t>(UINT_MAX)) {
        setError(EINVAL);
    }

    if (scanLimits_.maxScanBytes == 0U
            || scanLimits_.maxScanReadOperations == 0U
            || scanLimits_.maxScanSeekOperations == 0U) {
        setError(EINVAL);
    }

    if (descriptor_ < 0) {
        setError(EBADF);
        return;
    }

    struct stat status {};
    if (::fstat(descriptor_, &status) != 0) {
        setError(errno);
        return;
    }

    if (status.st_size < 0
            || static_cast<uintmax_t>(status.st_size)
                    > static_cast<uintmax_t>(
                            std::numeric_limits<TagLib::offset_t>::max())) {
        setError(EOVERFLOW);
        return;
    }
    knownLength_ = static_cast<TagLib::offset_t>(status.st_size);

    off_t currentOffset;
    do {
        currentOffset = ::lseek(descriptor_, 0, SEEK_CUR);
    } while (currentOffset < 0 && errno == EINTR);

    if (currentOffset < 0) {
        setError(errno);
    }
}

CheckedFdIOStream::~CheckedFdIOStream() {
    (void) closeDescriptor();
}

int CheckedFdIOStream::closeDescriptor() noexcept {
    if (descriptor_ < 0) {
        return 0;
    }

    const int descriptor = descriptor_;
    descriptor_ = -1;

    // Do not retry close() after EINTR: on Linux the descriptor may already
    // have been released and reused by another thread.
    if (::close(descriptor) != 0) {
        const int closeError = errno;
        setError(closeError);
        return closeError;
    }

    return 0;
}

TagLib::FileName CheckedFdIOStream::name() const {
    return "taglib-android-fd";
}

TagLib::ByteVector CheckedFdIOStream::readBlock(size_t requestedLength) {
    if (!isOpen() || hasError() || requestedLength == 0U) {
        return {};
    }

    ++readCalls_;
    if (requestedLength > maxSingleReadBytes_) {
        const uint64_t measuredLength = static_cast<uint64_t>(requestedLength);
        const int64_t actualLength = measuredLength > static_cast<uint64_t>(std::numeric_limits<int64_t>::max())
                ? std::numeric_limits<int64_t>::max() : static_cast<int64_t>(measuredLength);
        setResourceLimit("maxSingleReadBytes", actualLength,
                         static_cast<int64_t>(maxSingleReadBytes_));
        return {};
    }

    if (readCalls_ > scanLimits_.maxScanReadOperations) {
        setResourceLimit("maxScanReadOperations", static_cast<int64_t>(readCalls_), static_cast<int64_t>(scanLimits_.maxScanReadOperations));
        return {};
    }

    if (position_ < 0) {
        setError(EINVAL);
        return {};
    }

    if (position_ >= knownLength_) {
        eof_ = true;
        return {};
    }

    const uint64_t availableBytes = static_cast<uint64_t>(
            knownLength_ - position_
    );
    const size_t boundedLength = static_cast<size_t>(std::min<uint64_t>(
            static_cast<uint64_t>(requestedLength),
            availableBytes
    ));
    if (boundedLength == 0U) {
        eof_ = true;
        return {};
    }

    // Reject before allocating when this read would exhaust the cumulative
    // scan budget. Returning a short block here would look like a truncated
    // source instead of an exhausted resource policy.
    if (static_cast<uint64_t>(boundedLength) > scanLimits_.maxScanBytes
            || bytesRead_
                    > scanLimits_.maxScanBytes
                            - static_cast<uint64_t>(boundedLength)) {
        setResourceLimit("maxScanBytes",
                static_cast<int64_t>(bytesRead_ + static_cast<uint64_t>(boundedLength)),
                static_cast<int64_t>(scanLimits_.maxScanBytes));
        return {};
    }

    TagLib::offset_t endPosition = 0;
    if (!checkedAdd(
            position_,
            static_cast<TagLib::offset_t>(boundedLength),
            &endPosition
    ) || endPosition < position_) {
        return {};
    }

    try {
        TagLib::ByteVector buffer(static_cast<unsigned int>(boundedLength));
        size_t totalRead = 0U;

        while (totalRead < boundedLength) {
            const size_t remaining = boundedLength - totalRead;
            const size_t chunk = std::min(
                    remaining,
                    static_cast<size_t>(SSIZE_MAX)
            );

            const ssize_t result = ::pread(
                    descriptor_,
                    buffer.data() + totalRead,
                    chunk,
                    static_cast<off_t>(position_)
            );

            if (result > 0) {
                const size_t bytesRead = static_cast<size_t>(result);
                totalRead += bytesRead;
                bytesRead_ += static_cast<uint64_t>(bytesRead);
                position_ += static_cast<TagLib::offset_t>(bytesRead);
                continue;
            }

            if (result == 0) {
                eof_ = true;
                break;
            }

            if (errno == EINTR) {
                continue;
            }

            setError(errno);
            break;
        }

        if (totalRead < requestedLength) {
            eof_ = true;
        }
        buffer.resize(static_cast<unsigned int>(totalRead));
        return buffer;
    } catch (const std::bad_alloc &) {
        setError(ENOMEM);
        return {};
    } catch (...) {
        setError(EIO);
        return {};
    }
}

void CheckedFdIOStream::writeBlock(const TagLib::ByteVector &data) {
    if (!isOpen() || hasError()) {
        return;
    }

    if (readOnly_) {
        setError(EBADF);
        return;
    }

    const unsigned int dataLength = data.size();
    if (dataLength == 0U) {
        return;
    }

    TagLib::offset_t nextPosition = 0;
    if (!checkedAdd(
            position_,
            static_cast<TagLib::offset_t>(dataLength),
            &nextPosition
    )) {
        return;
    }

    (void) writeExactAt(
            position_,
            data.data(),
            static_cast<size_t>(dataLength)
    );

    if (!hasError()) {
        position_ = nextPosition;
        if (position_ > knownLength_) {
            knownLength_ = position_;
        }
        eof_ = false;
    }
}

void CheckedFdIOStream::insert(
        const TagLib::ByteVector &data,
        TagLib::offset_t start,
        size_t replace
) {
    if (!isOpen() || hasError()) {
        return;
    }

    if (readOnly_) {
        setError(EBADF);
        return;
    }

    if (start < 0 || replace > static_cast<size_t>(
            std::numeric_limits<TagLib::offset_t>::max())) {
        setError(EINVAL);
        return;
    }

    const TagLib::offset_t oldLength = length();
    if (hasError()) {
        return;
    }

    const TagLib::offset_t replaceLength =
            static_cast<TagLib::offset_t>(replace);

    if (start > oldLength || replaceLength > oldLength - start) {
        setError(EINVAL);
        return;
    }

    const TagLib::offset_t dataLength =
            static_cast<TagLib::offset_t>(data.size());

    const TagLib::offset_t delta = dataLength - replaceLength;
    TagLib::offset_t newLength = 0;

    if (!checkedAdd(oldLength, delta, &newLength) || newLength < 0) {
        setError(EOVERFLOW);
        return;
    }

    if (delta == 0 && dataLength == 0) {
        return;
    }

    const TagLib::offset_t tailStart = start + replaceLength;
    const TagLib::offset_t tailLength = oldLength - tailStart;

    try {
        std::vector<char> buffer(kTransferBufferSize);

        if (delta > 0) {
            TagLib::offset_t remaining = tailLength;

            while (remaining > 0) {
                const size_t chunk = static_cast<size_t>(
                        std::min(
                                remaining,
                                static_cast<TagLib::offset_t>(buffer.size())
                        )
                );
                const TagLib::offset_t sourceOffset =
                        tailStart + remaining - static_cast<TagLib::offset_t>(chunk);
                TagLib::offset_t destinationOffset = 0;

                if (!checkedAdd(sourceOffset, delta, &destinationOffset)
                        || !readExactAt(sourceOffset, buffer.data(), chunk)
                        || !writeExactAt(destinationOffset, buffer.data(), chunk)) {
                    return;
                }

                remaining -= static_cast<TagLib::offset_t>(chunk);
            }
        } else if (delta < 0) {
            TagLib::offset_t copied = 0;

            while (copied < tailLength) {
                const size_t chunk = static_cast<size_t>(
                        std::min(
                                tailLength - copied,
                                static_cast<TagLib::offset_t>(buffer.size())
                        )
                );
                const TagLib::offset_t sourceOffset = tailStart + copied;
                const TagLib::offset_t destinationOffset = sourceOffset + delta;

                if (!readExactAt(sourceOffset, buffer.data(), chunk)
                        || !writeExactAt(destinationOffset, buffer.data(), chunk)) {
                    return;
                }

                copied += static_cast<TagLib::offset_t>(chunk);
            }
        }

        if (dataLength > 0) {
            if (!writeExactAt(start, data.data(), static_cast<size_t>(dataLength))) {
                return;
            }
        }

        truncate(newLength);
        if (!hasError() && position_ > newLength) {
            position_ = newLength;
        }
    } catch (const std::bad_alloc &) {
        setError(ENOMEM);
    } catch (...) {
        setError(EIO);
    }
}

void CheckedFdIOStream::removeBlock(
        TagLib::offset_t start,
        size_t removeLength
) {
    insert(TagLib::ByteVector(), start, removeLength);
}

bool CheckedFdIOStream::readOnly() const {
    return readOnly_;
}

bool CheckedFdIOStream::isOpen() const {
    return descriptor_ >= 0;
}

void CheckedFdIOStream::seek(
        TagLib::offset_t offset,
        Position origin
) {
    ++seekCalls_;
    if (!isOpen() || hasError()) {
        return;
    }

    if (seekCalls_ > scanLimits_.maxScanSeekOperations) {
        setResourceLimit("maxScanSeekOperations", static_cast<int64_t>(seekCalls_), static_cast<int64_t>(scanLimits_.maxScanSeekOperations));
        return;
    }

    TagLib::offset_t base = 0;

    switch (origin) {
        case Beginning:
            base = 0;
            break;
        case Current:
            base = position_;
            break;
        case End:
            base = length();
            if (hasError()) {
                return;
            }
            break;
        default:
            setError(EINVAL);
            return;
    }

    TagLib::offset_t target = 0;
    if (!checkedAdd(base, offset, &target) || target < 0) {
        setError(EINVAL);
        return;
    }

    position_ = target;
    eof_ = false;
}

void CheckedFdIOStream::clear() {
    // TagLib calls clear() after reaching EOF while scanning. Preserve sticky
    // I/O failures so a later save() cannot mistake a failed stream for success.
    eof_ = false;
}

TagLib::offset_t CheckedFdIOStream::tell() const {
    return position_;
}

TagLib::offset_t CheckedFdIOStream::length() {
    if (!isOpen() || hasError()) {
        return 0;
    }

    struct stat status {};
    if (::fstat(descriptor_, &status) != 0) {
        setError(errno);
        return 0;
    }

    if (status.st_size < 0
            || static_cast<uintmax_t>(status.st_size)
                    > static_cast<uintmax_t>(
                            std::numeric_limits<TagLib::offset_t>::max())) {
        setError(EOVERFLOW);
        return 0;
    }

    return static_cast<TagLib::offset_t>(status.st_size);
}

void CheckedFdIOStream::truncate(TagLib::offset_t newLength) {
    if (!isOpen() || hasError()) {
        return;
    }

    if (readOnly_) {
        setError(EBADF);
        return;
    }

    if (newLength < 0) {
        setError(EINVAL);
        return;
    }

    int result;
    do {
        result = ::ftruncate(descriptor_, static_cast<off_t>(newLength));
    } while (result != 0 && errno == EINTR);

    if (result != 0) {
        setError(errno);
        return;
    }

    knownLength_ = newLength;
    eof_ = false;
    if (position_ > newLength) {
        position_ = newLength;
    }
}

bool CheckedFdIOStream::hasError() const noexcept {
    return errorNumber_ != 0;
}

int CheckedFdIOStream::errorNumber() const noexcept {
    return errorNumber_;
}

bool CheckedFdIOStream::eof() const noexcept {
    return eof_;
}

bool CheckedFdIOStream::resourceLimitExceeded() const noexcept {
    return resourceLimitExceeded_;
}

const char *CheckedFdIOStream::resourceLimitName() const noexcept {
    return resourceLimitName_;
}

int64_t CheckedFdIOStream::resourceLimitActualValue() const noexcept { return resourceLimitActualValue_; }
int64_t CheckedFdIOStream::resourceLimitMaximumValue() const noexcept { return resourceLimitMaximumValue_; }

uint64_t CheckedFdIOStream::bytesRead() const noexcept {
    return bytesRead_;
}

uint64_t CheckedFdIOStream::readCalls() const noexcept {
    return readCalls_;
}

uint64_t CheckedFdIOStream::seekCalls() const noexcept {
    return seekCalls_;
}

int CheckedFdIOStream::descriptor() const noexcept {
    return descriptor_;
}

void CheckedFdIOStream::setError(int errorNumber) noexcept {
    if (errorNumber_ == 0) {
        errorNumber_ = errorNumber != 0 ? errorNumber : EIO;
    }
}

void CheckedFdIOStream::setResourceLimit(const char *resourceName, int64_t actualValue,
                                          int64_t maximumValue) noexcept {
    if (!resourceLimitExceeded_) {
        resourceLimitExceeded_ = true;
        resourceLimitName_ = resourceName != nullptr ? resourceName : "";
        resourceLimitActualValue_ = actualValue;
        resourceLimitMaximumValue_ = maximumValue;
    }
    setError(EFBIG);
}

bool CheckedFdIOStream::readExactAt(
        TagLib::offset_t offset,
        char *destination,
        size_t requestedLength
) noexcept {
    size_t totalRead = 0U;

    while (totalRead < requestedLength) {
        const size_t remaining = requestedLength - totalRead;
        const size_t chunk = std::min(
                remaining,
                static_cast<size_t>(SSIZE_MAX)
        );

        const ssize_t result = ::pread(
                descriptor_,
                destination + totalRead,
                chunk,
                static_cast<off_t>(offset)
        );

        if (result > 0) {
            const size_t bytesRead = static_cast<size_t>(result);
            totalRead += bytesRead;
            offset += static_cast<TagLib::offset_t>(bytesRead);
            continue;
        }

        if (result < 0 && errno == EINTR) {
            continue;
        }

        setError(result == 0 ? EIO : errno);
        return false;
    }

    return true;
}

bool CheckedFdIOStream::writeExactAt(
        TagLib::offset_t offset,
        const char *source,
        size_t requestedLength
) noexcept {
    size_t totalWritten = 0U;

    while (totalWritten < requestedLength) {
        const size_t remaining = requestedLength - totalWritten;
        const size_t chunk = std::min(
                remaining,
                static_cast<size_t>(SSIZE_MAX)
        );

        const ssize_t result = ::pwrite(
                descriptor_,
                source + totalWritten,
                chunk,
                static_cast<off_t>(offset)
        );

        if (result > 0) {
            const size_t bytesWritten = static_cast<size_t>(result);
            totalWritten += bytesWritten;
            offset += static_cast<TagLib::offset_t>(bytesWritten);
            continue;
        }

        if (result < 0 && errno == EINTR) {
            continue;
        }

        setError(result == 0 ? EIO : errno);
        return false;
    }

    return true;
}

bool CheckedFdIOStream::checkedAdd(
        TagLib::offset_t left,
        TagLib::offset_t right,
        TagLib::offset_t *result
) noexcept {
    if (result == nullptr) {
        setError(EINVAL);
        return false;
    }

    const TagLib::offset_t maximum =
            std::numeric_limits<TagLib::offset_t>::max();
    const TagLib::offset_t minimum =
            std::numeric_limits<TagLib::offset_t>::min();

    if ((right > 0 && left > maximum - right)
            || (right < 0 && left < minimum - right)) {
        setError(EOVERFLOW);
        return false;
    }

    *result = left + right;
    return true;
}

} // namespace taglib_android
