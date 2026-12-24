#pragma once

#include <cstddef>
#include <cstdint>
#include <sys/types.h>

#include "tiostream.h"

namespace taglib_android {

/**
 * Cumulative traversal budgets for one opened session.
 *
 * These limits bound the total work a parser may request from the stream during
 * the whole session lifetime, not only while the parser is being constructed.
 * They are separate controls from the per-read allocation ceiling and from the
 * source-size ceiling:
 *
 * - maxScanBytes bounds the bytes actually returned by readBlock().
 * - maxScanReadOperations bounds accepted readBlock() calls.
 * - maxScanSeekOperations bounds accepted seek() calls.
 *
 * TagLib's File::find() and File::rfind() traverse a source in 1 KiB blocks, so
 * an operation ceiling must stay far above the byte ceiling divided by 1 KiB to
 * avoid rejecting legitimate large sources. SAFE_DEFAULTS allow roughly one
 * full 1 GiB pass in worst-case block-sized steps; RELAXED raises the ceilings.
 * The values are captured from OpenOptions when the native session is opened.
 *
 * A zero value is rejected as an invalid configuration; a relaxed profile must
 * never mean "no traversal limit".
 */
struct ScanBudgetLimits final {
    uint64_t maxScanBytes = 1024ULL * 1024ULL * 1024ULL;
    uint64_t maxScanReadOperations = 1000000ULL;
    uint64_t maxScanSeekOperations = 1000000ULL;
};

/**
 * Checked TagLib stream backed by an owned POSIX file descriptor.
 *
 * The descriptor passed to the constructor must already be a duplicate owned
 * by this stream. All I/O uses positional syscalls, so TagLib's logical
 * position is independent from the descriptor's shared kernel offset.
 *
 * The first I/O failure is sticky and remains observable through errorNumber().
 * EOF is tracked separately and is not treated as an I/O failure. A rejected
 * resource budget is also sticky, is never reported as EOF, and records which
 * budget was exhausted through resourceLimitName().
 */
class CheckedFdIOStream final : public TagLib::IOStream {
public:
    explicit CheckedFdIOStream(
            int ownedDescriptor,
            bool readOnly,
            size_t maxSingleReadBytes,
            ScanBudgetLimits scanLimits = {}
    ) noexcept;
    ~CheckedFdIOStream() override;

    CheckedFdIOStream(const CheckedFdIOStream &) = delete;
    CheckedFdIOStream &operator=(const CheckedFdIOStream &) = delete;

    TagLib::FileName name() const override;
    TagLib::ByteVector readBlock(size_t length) override;
    void writeBlock(const TagLib::ByteVector &data) override;
    void insert(
            const TagLib::ByteVector &data,
            TagLib::offset_t start = 0,
            size_t replace = 0
    ) override;
    void removeBlock(
            TagLib::offset_t start = 0,
            size_t length = 0
    ) override;

    bool readOnly() const override;
    bool isOpen() const override;
    void seek(
            TagLib::offset_t offset,
            Position position = Beginning
    ) override;
    void clear() override;
    TagLib::offset_t tell() const override;
    TagLib::offset_t length() override;
    void truncate(TagLib::offset_t length) override;

    int closeDescriptor() noexcept;
    bool hasError() const noexcept;
    int errorNumber() const noexcept;
    bool eof() const noexcept;
    bool resourceLimitExceeded() const noexcept;
    const char *resourceLimitName() const noexcept;
    int64_t resourceLimitActualValue() const noexcept;
    int64_t resourceLimitMaximumValue() const noexcept;
    uint64_t bytesRead() const noexcept;
    uint64_t readCalls() const noexcept;
    uint64_t seekCalls() const noexcept;
    int descriptor() const noexcept;

private:
    static constexpr size_t kTransferBufferSize = 64U * 1024U;

    void setError(int errorNumber) noexcept;
    void setResourceLimit(const char *resourceName, int64_t actualValue = -1,
                          int64_t maximumValue = -1) noexcept;
    bool readExactAt(
            TagLib::offset_t offset,
            char *destination,
            size_t length
    ) noexcept;
    bool writeExactAt(
            TagLib::offset_t offset,
            const char *source,
            size_t length
    ) noexcept;
    bool checkedAdd(
            TagLib::offset_t left,
            TagLib::offset_t right,
            TagLib::offset_t *result
    ) noexcept;

    int descriptor_;
    bool readOnly_;
    TagLib::offset_t position_;
    TagLib::offset_t knownLength_;
    int errorNumber_;
    bool eof_;
    bool resourceLimitExceeded_;
    const char *resourceLimitName_;
    int64_t resourceLimitActualValue_;
    int64_t resourceLimitMaximumValue_;
    size_t maxSingleReadBytes_;
    ScanBudgetLimits scanLimits_;
    uint64_t bytesRead_;
    uint64_t readCalls_;
    uint64_t seekCalls_;
};

} // namespace taglib_android
