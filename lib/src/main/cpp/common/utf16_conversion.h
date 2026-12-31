#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <type_traits>

namespace taglib_android::internal {

enum class Utf16ToUtf8Status : uint8_t {
    Success,
    InvalidUnicode,
    ExceedsLimit,
};

namespace utf16_conversion_detail {

template <typename Utf16Unit>
bool decodeNextCodePoint(
        const Utf16Unit *input,
        size_t length,
        size_t *index,
        uint32_t *codePoint
) noexcept {
    static_assert(std::is_integral<Utf16Unit>::value,
            "UTF-16 input units must be integral.");
    static_assert(sizeof(Utf16Unit) == sizeof(uint16_t),
            "UTF-16 input units must be 16 bits.");

    if (input == nullptr || index == nullptr || codePoint == nullptr || *index >= length) {
        return false;
    }

    uint32_t value = static_cast<uint16_t>(input[(*index)++]);
    if (value == 0U) {
        return false;
    }

    if (value >= 0xD800U && value <= 0xDBFFU) {
        if (*index >= length) {
            return false;
        }
        const uint32_t low = static_cast<uint16_t>(input[(*index)++]);
        if (low < 0xDC00U || low > 0xDFFFU) {
            return false;
        }
        value = 0x10000U
                + ((value - 0xD800U) << 10U)
                + (low - 0xDC00U);
    } else if (value >= 0xDC00U && value <= 0xDFFFU) {
        return false;
    }

    *codePoint = value;
    return true;
}

inline uint64_t encodedLength(uint32_t codePoint) noexcept {
    if (codePoint <= 0x7FU) return 1U;
    if (codePoint <= 0x7FFU) return 2U;
    if (codePoint <= 0xFFFFU) return 3U;
    return 4U;
}

inline void appendCodePoint(uint32_t codePoint, std::string *output) {
    if (codePoint <= 0x7FU) {
        output->push_back(static_cast<char>(codePoint));
    } else if (codePoint <= 0x7FFU) {
        output->push_back(static_cast<char>(0xC0U | (codePoint >> 6U)));
        output->push_back(static_cast<char>(0x80U | (codePoint & 0x3FU)));
    } else if (codePoint <= 0xFFFFU) {
        output->push_back(static_cast<char>(0xE0U | (codePoint >> 12U)));
        output->push_back(static_cast<char>(0x80U | ((codePoint >> 6U) & 0x3FU)));
        output->push_back(static_cast<char>(0x80U | (codePoint & 0x3FU)));
    } else {
        output->push_back(static_cast<char>(0xF0U | (codePoint >> 18U)));
        output->push_back(static_cast<char>(0x80U | ((codePoint >> 12U) & 0x3FU)));
        output->push_back(static_cast<char>(0x80U | ((codePoint >> 6U) & 0x3FU)));
        output->push_back(static_cast<char>(0x80U | (codePoint & 0x3FU)));
    }
}

} // namespace utf16_conversion_detail

/**
 * Converts UTF-16 to UTF-8 while enforcing a limit on encoded bytes.
 *
 * The first pass validates Unicode and measures the exact UTF-8 size without
 * allocating the output string. The second pass runs only after the complete
 * value is known to fit within maxOutputBytes. observedBytes receives the
 * exact size on success or the first prefix size that exceeds the limit.
 */
template <typename Utf16Unit>
Utf16ToUtf8Status utf16ToUtf8Bounded(
        const Utf16Unit *input,
        size_t length,
        uint64_t maxOutputBytes,
        std::string *output,
        uint64_t *observedBytes = nullptr
) {
    static_assert(std::is_integral<Utf16Unit>::value,
            "UTF-16 input units must be integral.");
    static_assert(sizeof(Utf16Unit) == sizeof(uint16_t),
            "UTF-16 input units must be 16 bits.");

    if (observedBytes != nullptr) {
        *observedBytes = 0U;
    }
    if (output == nullptr || (input == nullptr && length != 0U)) {
        return Utf16ToUtf8Status::InvalidUnicode;
    }

    output->clear();

    uint64_t byteCount = 0U;
    size_t index = 0U;
    while (index < length) {
        uint32_t codePoint = 0U;
        if (!utf16_conversion_detail::decodeNextCodePoint(
                    input, length, &index, &codePoint)) {
            return Utf16ToUtf8Status::InvalidUnicode;
        }

        const uint64_t byteLength =
                utf16_conversion_detail::encodedLength(codePoint);
        if (byteLength > maxOutputBytes - byteCount) {
            if (observedBytes != nullptr) {
                *observedBytes = byteCount > std::numeric_limits<uint64_t>::max() - byteLength
                        ? std::numeric_limits<uint64_t>::max()
                        : byteCount + byteLength;
            }
            return Utf16ToUtf8Status::ExceedsLimit;
        }
        byteCount += byteLength;
    }

    if (byteCount > static_cast<uint64_t>(std::numeric_limits<size_t>::max())) {
        if (observedBytes != nullptr) {
            *observedBytes = byteCount;
        }
        return Utf16ToUtf8Status::ExceedsLimit;
    }

    output->reserve(static_cast<size_t>(byteCount));
    index = 0U;
    while (index < length) {
        uint32_t codePoint = 0U;
        if (!utf16_conversion_detail::decodeNextCodePoint(
                    input, length, &index, &codePoint)) {
            output->clear();
            return Utf16ToUtf8Status::InvalidUnicode;
        }
        utf16_conversion_detail::appendCodePoint(codePoint, output);
    }

    if (observedBytes != nullptr) {
        *observedBytes = byteCount;
    }
    return Utf16ToUtf8Status::Success;
}

} // namespace taglib_android::internal
