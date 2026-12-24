#pragma once

#include <cstdint>
#include <string>

namespace taglib_android::internal {

class NativeSession;

struct ComplexTransportBudget final {
    uint64_t totalBytes = 0U;
    uint64_t textFields = 0U;
    uint64_t totalItems = 0U;

    void addText(
            const std::string &value,
            const char *fieldName,
            const char *operation,
            const NativeSession &session
    );
    void addBytes(
            uint64_t count,
            const char *operation,
            const NativeSession &session
    );
    void addItems(
            uint64_t count,
            unsigned int depth,
            const char *operation,
            const NativeSession &session
    );
};

} // namespace taglib_android::internal
