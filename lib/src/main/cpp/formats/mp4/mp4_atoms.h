#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "common/checked_fd_io_stream.h"
#include "transport/native_dtos.h"

namespace taglib_android::internal {

struct Mp4AtomScanLimits final {
    unsigned int maxDepth = 0U;
    unsigned int maxItemsPerLevel = 0U;
    uint64_t maxTotalItems = 0U;
    uint64_t maxTextFields = 0U;
    size_t maxSingleReadBytes = 0U;
};

class Mp4AtomScanException final : public std::runtime_error {
public:
    explicit Mp4AtomScanException(std::string detail);

    Mp4AtomScanException(
            std::string detail,
            std::string resourceName,
            uint64_t actualValue,
            uint64_t maximumValue
    );

    bool isResourceLimit() const noexcept;
    const std::string &resourceName() const noexcept;
    uint64_t actualValue() const noexcept;
    uint64_t maximumValue() const noexcept;

private:
    std::string resourceName_;
    uint64_t actualValue_;
    uint64_t maximumValue_;
};

std::vector<NativeMp4AtomRecord> scanMp4Atoms(
        taglib_android::CheckedFdIOStream &stream,
        const Mp4AtomScanLimits &limits
);

std::vector<uint8_t> readMp4AtomPayload(
        taglib_android::CheckedFdIOStream &stream,
        const NativeMp4AtomRecord &atom,
        uint64_t maximumBytes,
        size_t maxSingleReadBytes
);

} // namespace taglib_android::internal
