#include "taglib_android_compression_budget.h"

#include <algorithm>
#include <limits>
#include <new>
#include <stdexcept>

#include <zlib.h>

namespace taglib_android {
namespace {

thread_local CompressionBudgetState *activeBudget = nullptr;

void setResourceFailure(
        CompressionBudgetState &state,
        const char *resourceName,
        const char *detail
) {
    if (state.failure != CompressionFailure::None) {
        return;
    }
    state.failure = CompressionFailure::ResourceLimit;
    state.resourceName = resourceName;
    state.detail = detail;
}

void setInvalidDataFailure(
        CompressionBudgetState &state,
        const char *detail
) {
    if (state.failure != CompressionFailure::None) {
        return;
    }
    state.failure = CompressionFailure::InvalidData;
    state.detail = detail;
}

} // namespace

ScopedCompressionBudget::ScopedCompressionBudget(
        CompressionBudgetLimits limits
) noexcept
        : state_{},
          previous_(activeBudget) {
    state_.limits = limits;
    activeBudget = &state_;
}

ScopedCompressionBudget::~ScopedCompressionBudget() {
    activeBudget = previous_;
}

bool ScopedCompressionBudget::resourceLimitExceeded() const noexcept {
    return state_.failure == CompressionFailure::ResourceLimit;
}

bool ScopedCompressionBudget::invalidData() const noexcept {
    return state_.failure == CompressionFailure::InvalidData;
}

const char *ScopedCompressionBudget::resourceName() const noexcept {
    return state_.resourceName.c_str();
}

const char *ScopedCompressionBudget::detail() const noexcept {
    return state_.detail.c_str();
}

TagLib::ByteVector decompressId3Frame(
        const TagLib::ByteVector &frameData,
        uint64_t compressedDataOffset,
        uint64_t compressedDataBytes,
        uint64_t expectedOutputBytes
) {
    if (activeBudget == nullptr) {
        throw std::logic_error(
                "ID3v2 decompression was requested without an active resource budget."
        );
    }

    CompressionBudgetState &state = *activeBudget;
    if (state.failure != CompressionFailure::None) {
        return {};
    }

    const CompressionBudgetLimits &limits = state.limits;
    ++state.operations;
    if (state.operations > limits.maxDecompressionOperations) {
        setResourceFailure(
                state,
                "maxDecompressionOperations",
                "ID3v2 metadata exceeded the decompression operation budget."
        );
        return {};
    }

    const uint64_t frameDataBytes = static_cast<uint64_t>(frameData.size());
    if (compressedDataOffset > frameDataBytes
            || compressedDataBytes > frameDataBytes - compressedDataOffset) {
        setInvalidDataFailure(
                state,
                "An ID3v2 compressed frame extends beyond the available tag data."
        );
        return {};
    }

    const uint64_t inputBytes = compressedDataBytes;
    if (inputBytes == 0ULL || expectedOutputBytes == 0ULL) {
        setInvalidDataFailure(
                state,
                "An ID3v2 compressed frame has an empty input or output length."
        );
        return {};
    }

    if (inputBytes > limits.maxCompressedInputBytesPerFrame) {
        setResourceFailure(
                state,
                "maxCompressedInputBytes",
                "An ID3v2 compressed frame exceeded its compressed-input limit."
        );
        return {};
    }

    if (inputBytes > limits.maxTotalCompressedInputBytes
            - std::min(
                    state.compressedInputBytes,
                    limits.maxTotalCompressedInputBytes
            )) {
        setResourceFailure(
                state,
                "maxTotalCompressedInputBytes",
                "ID3v2 metadata exceeded the cumulative compressed-input budget."
        );
        return {};
    }

    if (expectedOutputBytes > limits.maxExpandedBytesPerFrame
            || expectedOutputBytes > std::numeric_limits<unsigned int>::max()) {
        setResourceFailure(
                state,
                "maxCompressedOutputBytes",
                "An ID3v2 compressed frame exceeded its expanded-output limit."
        );
        return {};
    }

    if (expectedOutputBytes > limits.maxTotalExpandedBytes
            - std::min(
                    state.expandedOutputBytes,
                    limits.maxTotalExpandedBytes
            )) {
        setResourceFailure(
                state,
                "maxTotalCompressedOutputBytes",
                "ID3v2 metadata exceeded the cumulative expanded-output budget."
        );
        return {};
    }

    const bool ratioExceeded = limits.maxCompressionRatio == 0ULL
            || (inputBytes <= std::numeric_limits<uint64_t>::max()
                    / limits.maxCompressionRatio
                && expectedOutputBytes > inputBytes * limits.maxCompressionRatio);
    if (ratioExceeded) {
        setResourceFailure(
                state,
                "maxCompressionRatio",
                "An ID3v2 compressed frame exceeded the permitted expansion ratio."
        );
        return {};
    }

    if (inputBytes > std::numeric_limits<uInt>::max()) {
        setResourceFailure(
                state,
                "maxCompressedInputBytes",
                "An ID3v2 compressed frame exceeds zlib's supported input length."
        );
        return {};
    }

    state.compressedInputBytes += inputBytes;
    state.expandedOutputBytes += expectedOutputBytes;

    TagLib::ByteVector output;
    try {
        output.resize(static_cast<unsigned int>(expectedOutputBytes));
    } catch (const std::bad_alloc &) {
        setResourceFailure(
                state,
                "nativeCompressionAllocation",
                "The expanded ID3v2 frame could not be allocated."
        );
        return {};
    }

    z_stream stream{};
    const int initResult = inflateInit(&stream);
    if (initResult == Z_MEM_ERROR) {
        setResourceFailure(
                state,
                "nativeCompressionAllocation",
                "zlib could not allocate its decompression state."
        );
        return {};
    }
    if (initResult != Z_OK) {
        setInvalidDataFailure(
                state,
                "zlib could not initialize an ID3v2 compressed frame."
        );
        return {};
    }

    stream.next_in = reinterpret_cast<Bytef *>(
            const_cast<char *>(frameData.data()
                    + static_cast<size_t>(compressedDataOffset))
    );
    stream.avail_in = static_cast<uInt>(inputBytes);
    stream.next_out = reinterpret_cast<Bytef *>(output.data());
    stream.avail_out = static_cast<uInt>(expectedOutputBytes);

    const int inflateResult = inflate(&stream, Z_FINISH);
    const uint64_t actualOutputBytes = static_cast<uint64_t>(stream.total_out);
    (void) inflateEnd(&stream);

    if (inflateResult == Z_MEM_ERROR) {
        setResourceFailure(
                state,
                "nativeCompressionAllocation",
                "zlib could not allocate memory while expanding ID3v2 metadata."
        );
        return {};
    }

    if (inflateResult != Z_STREAM_END
            || actualOutputBytes != expectedOutputBytes) {
        setInvalidDataFailure(
                state,
                "An ID3v2 compressed frame is truncated or has an inconsistent expanded length."
        );
        return {};
    }

    return output;
}

} // namespace taglib_android
