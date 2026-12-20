#ifndef TAGLIB_ANDROID_COMPRESSION_BUDGET_H
#define TAGLIB_ANDROID_COMPRESSION_BUDGET_H

#include <cstdint>
#include <string>

#include "tbytevector.h"

namespace taglib_android {

struct CompressionBudgetLimits final {
    uint64_t maxCompressedInputBytesPerFrame = 64ULL * 1024ULL * 1024ULL;
    uint64_t maxExpandedBytesPerFrame = 64ULL * 1024ULL * 1024ULL;
    uint64_t maxCompressionRatio = 64ULL;
    uint64_t maxTotalCompressedInputBytes = 64ULL * 1024ULL * 1024ULL;
    uint64_t maxTotalExpandedBytes = 64ULL * 1024ULL * 1024ULL;
    uint64_t maxDecompressionOperations = 50000ULL;
};

enum class CompressionFailure {
    None,
    ResourceLimit,
    InvalidData
};

struct CompressionBudgetState final {
    CompressionBudgetLimits limits;
    uint64_t compressedInputBytes = 0ULL;
    uint64_t expandedOutputBytes = 0ULL;
    uint64_t operations = 0ULL;
    CompressionFailure failure = CompressionFailure::None;
    std::string resourceName;
    std::string detail;
    int64_t actualValue = -1;
    int64_t maximumValue = -1;
};

/**
 * Installs a session-owned decompression state during one TagLib parser
 * operation. ID3v2 frames are normally expanded during parser construction,
 * but the same cumulative state is reused for later lazy parsing. The
 * thread-local scope isolates concurrent sessions without changing TagLib's
 * process-wide frame-factory singleton.
 */
class ScopedCompressionBudget final {
public:
    explicit ScopedCompressionBudget(
            CompressionBudgetState &state
    ) noexcept;
    ~ScopedCompressionBudget();

    ScopedCompressionBudget(const ScopedCompressionBudget &) = delete;
    ScopedCompressionBudget &operator=(const ScopedCompressionBudget &) = delete;

    bool resourceLimitExceeded() const noexcept;
    bool invalidData() const noexcept;
    const char *resourceName() const noexcept;
    const char *detail() const noexcept;

private:
    CompressionBudgetState *state_;
    CompressionBudgetState *previous_;
};

/**
 * Strictly expands one ID3v2 compressed frame under the active session budget.
 *
 * The compressed payload is referenced in-place in the ID3v2 tag buffer, so
 * checking its length does not require another input-sized allocation.
 */
TagLib::ByteVector decompressId3Frame(
        const TagLib::ByteVector &frameData,
        uint64_t compressedDataOffset,
        uint64_t compressedDataBytes,
        uint64_t expectedOutputBytes
);

} // namespace taglib_android

#endif
