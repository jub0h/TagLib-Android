#pragma once

#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>

namespace taglib_android::internal {

enum class ContentDescriptorAccessError {
    None,
    FlagsUnavailable,
    ReadOnly,
    AppendOnly
};

struct ContentDescriptorAccess final {
    ContentDescriptorAccessError error = ContentDescriptorAccessError::None;
    int nativeError = 0;
};

enum class ContentDestinationIdentity {
    Stable,
    Unstable
};

/**
 * Classifies identity only when a nonzero inode and its device/inode pair
 * match the captured destination snapshot. Synthetic or changing identities
 * must use the weaker size-only conflict check.
 */
inline ContentDestinationIdentity classifyContentDestinationIdentity(
        const struct stat &current,
        const struct stat &expected
) noexcept {
    if (current.st_ino == 0 || expected.st_ino == 0
            || current.st_dev != expected.st_dev
            || current.st_ino != expected.st_ino) {
        return ContentDestinationIdentity::Unstable;
    }
    return ContentDestinationIdentity::Stable;
}

/** Inspects overwrite suitability without changing the descriptor or file. */
inline ContentDescriptorAccess inspectContentDestinationDescriptor(int descriptor) noexcept {
    int flags;
    do {
        flags = ::fcntl(descriptor, F_GETFL);
    } while (flags < 0 && errno == EINTR);

    if (flags < 0) {
        return {ContentDescriptorAccessError::FlagsUnavailable, errno};
    }
    if ((flags & O_APPEND) != 0) {
        return {ContentDescriptorAccessError::AppendOnly, 0};
    }
    if ((flags & O_ACCMODE) == O_RDONLY) {
        return {ContentDescriptorAccessError::ReadOnly, 0};
    }
    return {};
}

using ContentTruncateOperation = int (*)(int, off_t);

/** Marks a destination as potentially modified before attempting a real truncate. */
inline int truncateContentDestination(
        int descriptor,
        off_t length,
        bool &destinationMayBeModified,
        ContentTruncateOperation operation
) noexcept {
    destinationMayBeModified = true;
    int result;
    do {
        result = operation(descriptor, length);
    } while (result != 0 && errno == EINTR);
    return result;
}

} // namespace taglib_android::internal
