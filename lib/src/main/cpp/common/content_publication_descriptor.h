#pragma once

#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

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

enum class ContentDestinationPreflightError {
    None,
    StatFailed,
    NotRegular,
    FlagsUnavailable,
    ReadOnly,
    AppendOnly,
    NotSeekable,
    ChangedDuringPreflight,
    ResetPositionFailed
};

struct ContentDestinationPreflight final {
    ContentDestinationPreflightError error = ContentDestinationPreflightError::None;
    int nativeError = 0;
    struct stat status {};
};

inline bool contentDescriptorUnchangedForPreflight(const struct stat &left,
                                                   const struct stat &right) noexcept {
    if (left.st_size != right.st_size) return false;
    if (classifyContentDestinationIdentity(left, right)
            == ContentDestinationIdentity::Unstable) {
        return true;
    }
    return left.st_mtim.tv_sec == right.st_mtim.tv_sec
            && left.st_mtim.tv_nsec == right.st_mtim.tv_nsec
            && left.st_ctim.tv_sec == right.st_ctim.tv_sec
            && left.st_ctim.tv_nsec == right.st_ctim.tv_nsec;
}

/**
 * Performs a non-mutating overwrite preflight. It verifies a regular file,
 * writable non-append access, and seekability, then leaves the descriptor at
 * offset zero. It deliberately does not probe truncation or issue writes.
 */
inline ContentDestinationPreflight preflightContentDestination(int descriptor) noexcept {
    ContentDestinationPreflight result;
    struct stat initialStatus {};
    if (::fstat(descriptor, &initialStatus) != 0) {
        result.error = ContentDestinationPreflightError::StatFailed;
        result.nativeError = errno;
        return result;
    }
    if (!S_ISREG(initialStatus.st_mode) || initialStatus.st_size < 0) {
        result.error = ContentDestinationPreflightError::NotRegular;
        return result;
    }

    const ContentDescriptorAccess access = inspectContentDestinationDescriptor(descriptor);
    if (access.error == ContentDescriptorAccessError::FlagsUnavailable) {
        result.error = ContentDestinationPreflightError::FlagsUnavailable;
        result.nativeError = access.nativeError;
        return result;
    }
    if (access.error == ContentDescriptorAccessError::ReadOnly) {
        result.error = ContentDestinationPreflightError::ReadOnly;
        return result;
    }
    if (access.error == ContentDescriptorAccessError::AppendOnly) {
        result.error = ContentDestinationPreflightError::AppendOnly;
        return result;
    }

    off_t currentOffset;
    do { currentOffset = ::lseek(descriptor, 0, SEEK_CUR); }
    while (currentOffset < 0 && errno == EINTR);
    if (currentOffset < 0) {
        result.error = ContentDestinationPreflightError::NotSeekable;
        result.nativeError = errno;
        return result;
    }

    struct stat checkedStatus {};
    if (::fstat(descriptor, &checkedStatus) != 0) {
        result.error = ContentDestinationPreflightError::StatFailed;
        result.nativeError = errno;
        return result;
    }
    if (!contentDescriptorUnchangedForPreflight(initialStatus, checkedStatus)) {
        result.error = ContentDestinationPreflightError::ChangedDuringPreflight;
        return result;
    }

    off_t resetOffset;
    do { resetOffset = ::lseek(descriptor, 0, SEEK_SET); }
    while (resetOffset < 0 && errno == EINTR);
    if (resetOffset != 0) {
        result.error = ContentDestinationPreflightError::ResetPositionFailed;
        result.nativeError = resetOffset < 0 ? errno : EIO;
        return result;
    }

    result.status = checkedStatus;
    return result;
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
