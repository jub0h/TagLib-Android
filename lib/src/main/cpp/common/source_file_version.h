#pragma once

#include <cstdint>
#include <sys/stat.h>

namespace taglib_android::internal {

struct SourceFileVersionSnapshot final {
    std::uint64_t device = 0;
    std::uint64_t inode = 0;
    std::int64_t size = -1;
    std::int64_t modificationSeconds = 0;
    std::int64_t modificationNanoseconds = 0;
    std::int64_t changeSeconds = 0;
    std::int64_t changeNanoseconds = 0;
};

inline SourceFileVersionSnapshot sourceFileVersionFromStat(
        const struct stat &status
) noexcept {
    return {
            static_cast<std::uint64_t>(status.st_dev),
            static_cast<std::uint64_t>(status.st_ino),
            static_cast<std::int64_t>(status.st_size),
            static_cast<std::int64_t>(status.st_mtim.tv_sec),
            static_cast<std::int64_t>(status.st_mtim.tv_nsec),
            static_cast<std::int64_t>(status.st_ctim.tv_sec),
            static_cast<std::int64_t>(status.st_ctim.tv_nsec)
    };
}

inline bool matchesSourceFileVersion(
        const struct stat &status,
        const SourceFileVersionSnapshot &expected
) noexcept {
    return static_cast<std::uint64_t>(status.st_dev) == expected.device
            && static_cast<std::uint64_t>(status.st_ino) == expected.inode
            && static_cast<std::int64_t>(status.st_size) == expected.size
            && static_cast<std::int64_t>(status.st_mtim.tv_sec) == expected.modificationSeconds
            && static_cast<std::int64_t>(status.st_mtim.tv_nsec) == expected.modificationNanoseconds
            && static_cast<std::int64_t>(status.st_ctim.tv_sec) == expected.changeSeconds
            && static_cast<std::int64_t>(status.st_ctim.tv_nsec) == expected.changeNanoseconds;
}

} // namespace taglib_android::internal
