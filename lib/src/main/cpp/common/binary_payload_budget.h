#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

namespace taglib_android::internal {

enum class BinaryPayloadBudgetError {
    None,
    SinglePayloadExceeded,
    AggregateExceeded
};

/** Tracks binary payload bytes retained by one transport operation. */
class BinaryPayloadBudget final {
public:
    explicit BinaryPayloadBudget(uint64_t maxTotalBytes) noexcept
            : maxTotalBytes_(maxTotalBytes) {}

    BinaryPayloadBudgetError reserve(size_t size,
                                     uint64_t maxSingleBytes,
                                     uint64_t *requestedTotal = nullptr) noexcept {
        const uint64_t byteCount = static_cast<uint64_t>(size);
        if (byteCount > maxSingleBytes) {
            if (requestedTotal != nullptr) *requestedTotal = byteCount;
            return BinaryPayloadBudgetError::SinglePayloadExceeded;
        }
        if (usedBytes_ > maxTotalBytes_ || byteCount > maxTotalBytes_ - usedBytes_) {
            if (requestedTotal != nullptr) {
                *requestedTotal = byteCount > std::numeric_limits<uint64_t>::max() - usedBytes_
                        ? std::numeric_limits<uint64_t>::max() : usedBytes_ + byteCount;
            }
            return BinaryPayloadBudgetError::AggregateExceeded;
        }
        usedBytes_ += byteCount;
        if (requestedTotal != nullptr) *requestedTotal = usedBytes_;
        return BinaryPayloadBudgetError::None;
    }

    uint64_t usedBytes() const noexcept { return usedBytes_; }
    uint64_t maxTotalBytes() const noexcept { return maxTotalBytes_; }

private:
    uint64_t maxTotalBytes_;
    uint64_t usedBytes_ = 0U;
};

} // namespace taglib_android::internal
