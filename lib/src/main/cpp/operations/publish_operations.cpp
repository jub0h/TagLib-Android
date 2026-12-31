#include "native_bridge_internal.h"
#include "common/content_publication_descriptor.h"

namespace taglib_android::internal {

jint NativeSession::publishLocal(
        int directoryDescriptor,
        const std::string &destinationName,
        const std::string &temporaryName,
        const std::shared_ptr<std::mutex> &resourceMutex
) {
    ensureWritable("publish", false);
    if (!saved_) {
        throw NativeFailure(kInvalidArgument, "publish",
                "The working copy must be saved and validated before publication.");
    }
    if (directoryDescriptor < 0 || destinationName.empty() || temporaryName.empty()
            || destinationName == "." || destinationName == ".."
            || temporaryName == "." || temporaryName == ".."
            || destinationName.find('/') != std::string::npos
            || temporaryName.find('/') != std::string::npos
            || destinationName.size() > 255U || temporaryName.size() > 255U
            || destinationName.find('\0') != std::string::npos
            || temporaryName.find('\0') != std::string::npos) {
        throw NativeFailure(kInvalidArgument, "publish", "Invalid local publication target.");
    }

    struct stat directoryStatus {};
    if (::fstat(directoryDescriptor, &directoryStatus) != 0
            || !S_ISDIR(directoryStatus.st_mode)) {
        const int error = errno == 0 ? ENOTDIR : errno;
        throw NativeFailure(kWriteFailed, "publish",
                "The publication directory descriptor is invalid.", error);
    }
    verifySourceUnchanged("publish");

    struct stat targetStatus {};
    if (::fstatat(directoryDescriptor, destinationName.c_str(), &targetStatus,
                  AT_SYMLINK_NOFOLLOW) != 0) {
        const int error = errno;
        throw NativeFailure(error == EACCES || error == EPERM ? kSourcePermissionDenied : kSourceChanged,
                "publish", "Unable to inspect the original publication target.", error);
    }
    if (!S_ISREG(targetStatus.st_mode) || targetStatus.st_nlink != 1
            || targetStatus.st_dev != initialStatus_.st_dev
            || targetStatus.st_ino != initialStatus_.st_ino
            || targetStatus.st_size != initialStatus_.st_size
            || targetStatus.st_mtim.tv_sec != initialStatus_.st_mtim.tv_sec
            || targetStatus.st_mtim.tv_nsec != initialStatus_.st_mtim.tv_nsec
            || targetStatus.st_ctim.tv_sec != initialStatus_.st_ctim.tv_sec
            || targetStatus.st_ctim.tv_nsec != initialStatus_.st_ctim.tv_nsec) {
        throw NativeFailure(kSourceChanged, "publish",
                "The destination was replaced or modified after the session was opened.");
    }

    struct stat workingStatus {};
    if (::fstat(stream_->descriptor(), &workingStatus) != 0 || !S_ISREG(workingStatus.st_mode)) {
        const int error = errno;
        throw NativeFailure(kWriteFailed, "publish",
                "Unable to inspect the saved working copy.", error);
    }
    int syncResult;
    do { syncResult = ::fsync(stream_->descriptor()); }
    while (syncResult != 0 && errno == EINTR);
    if (syncResult != 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publish",
                "Unable to synchronize the saved working copy before publication.", error);
    }

    const int temporaryDescriptor = ::openat(
            directoryDescriptor, temporaryName.c_str(),
            O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (temporaryDescriptor < 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publish",
                "Unable to create an exclusive publication temporary file.", error);
    }
    ScopedFd temporaryGuard(temporaryDescriptor);
    bool temporaryExists = true;
    auto cleanupTemporary = [&]() {
        if (temporaryExists) {
            (void) ::unlinkat(directoryDescriptor, temporaryName.c_str(), 0);
            temporaryExists = false;
        }
    };

    std::array<char, 64U * 1024U> buffer{};
    off_t offset = 0;
    while (offset < workingStatus.st_size) {
        const size_t requested = static_cast<size_t>(std::min<off_t>(
                static_cast<off_t>(buffer.size()), workingStatus.st_size - offset));
        ssize_t count;
        do { count = ::pread(stream_->descriptor(), buffer.data(), requested, offset); }
        while (count < 0 && errno == EINTR);
        if (count <= 0) {
            const int error = count == 0 ? EIO : errno;
            cleanupTemporary();
            throw NativeFailure(writeFailureCode(error), "publish",
                    "Unable to read the complete saved working copy.", error);
        }
        ssize_t written = 0;
        while (written < count) {
            ssize_t result;
            do {
                result = ::write(temporaryDescriptor, buffer.data() + written,
                                 static_cast<size_t>(count - written));
            } while (result < 0 && errno == EINTR);
            if (result <= 0) {
                const int error = result == 0 ? EIO : errno;
                cleanupTemporary();
                throw NativeFailure(writeFailureCode(error), "publish",
                        "Unable to write the complete publication temporary file.", error);
            }
            written += result;
        }
        offset += count;
    }

    struct stat workingStatusAfterCopy {};
    if (::fstat(stream_->descriptor(), &workingStatusAfterCopy) != 0
            || workingStatusAfterCopy.st_size != workingStatus.st_size
            || workingStatusAfterCopy.st_mtim.tv_sec != workingStatus.st_mtim.tv_sec
            || workingStatusAfterCopy.st_mtim.tv_nsec != workingStatus.st_mtim.tv_nsec
            || workingStatusAfterCopy.st_ctim.tv_sec != workingStatus.st_ctim.tv_sec
            || workingStatusAfterCopy.st_ctim.tv_nsec != workingStatus.st_ctim.tv_nsec) {
        const int error = errno;
        cleanupTemporary();
        throw NativeFailure(kSourceChanged, "publish",
                "The Working Copy changed while it was being copied for publication.", error);
    }

    if (::fchmod(temporaryDescriptor, targetStatus.st_mode & 0777) != 0) {
        const int error = errno;
        cleanupTemporary();
        throw NativeFailure(writeFailureCode(error), "publish",
                "Unable to preserve the original file permission bits.", error);
    }
    do { syncResult = ::fsync(temporaryDescriptor); }
    while (syncResult != 0 && errno == EINTR);
    if (syncResult != 0) {
        const int error = errno;
        cleanupTemporary();
        throw NativeFailure(writeFailureCode(error), "publish",
                "Unable to synchronize the publication temporary file.", error);
    }

    struct stat finalTargetStatus {};
    if (::fstatat(directoryDescriptor, destinationName.c_str(), &finalTargetStatus,
                  AT_SYMLINK_NOFOLLOW) != 0
            || finalTargetStatus.st_dev != targetStatus.st_dev
            || finalTargetStatus.st_ino != targetStatus.st_ino
            || finalTargetStatus.st_size != targetStatus.st_size
            || finalTargetStatus.st_mtim.tv_sec != targetStatus.st_mtim.tv_sec
            || finalTargetStatus.st_mtim.tv_nsec != targetStatus.st_mtim.tv_nsec
            || finalTargetStatus.st_ctim.tv_sec != targetStatus.st_ctim.tv_sec
            || finalTargetStatus.st_ctim.tv_nsec != targetStatus.st_ctim.tv_nsec) {
        const int error = errno;
        cleanupTemporary();
        throw NativeFailure(kSourceChanged, "publish",
                "The original destination changed immediately before publication.", error);
    }

    const int publishedDescriptor = ::openat(
            directoryDescriptor, temporaryName.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (publishedDescriptor < 0) {
        const int error = errno;
        cleanupTemporary();
        throw NativeFailure(kWriteFailed, "publish",
                "Unable to retain a read-only descriptor for the publication file.", error);
    }
    ScopedFd publishedGuard(publishedDescriptor);
    struct stat publishedStatus {};
    if (::fstat(publishedDescriptor, &publishedStatus) != 0
            || !S_ISREG(publishedStatus.st_mode)
            || publishedStatus.st_nlink != 1
            || publishedStatus.st_size != workingStatus.st_size) {
        const int error = errno;
        cleanupTemporary();
        throw NativeFailure(kWriteFailed, "publish",
                "The publication temporary file could not be verified.", error);
    }

    // Register the new inode before rename exposes it to newly opened sessions.
    registerResourceMutexAlias(publishedStatus, resourceMutex);

    if (::renameat(directoryDescriptor, temporaryName.c_str(),
                   directoryDescriptor, destinationName.c_str()) != 0) {
        const int error = errno;
        cleanupTemporary();
        throw NativeFailure(writeFailureCode(error), "publish",
                "Atomic replacement of the original destination failed.", error);
    }
    temporaryExists = false;
    sourceDescriptor_ = std::move(publishedGuard);
    struct stat committedStatus {};
    if (::fstat(sourceDescriptor_.get(), &committedStatus) == 0) {
        publishedStatus = committedStatus;
    }
    initialStatus_ = publishedStatus;

    do { syncResult = ::fsync(directoryDescriptor); }
    while (syncResult != 0 && errno == EINTR);
    return syncResult == 0 ? 0 : 1;
}

jint NativeSession::publishContentUri(int destinationDescriptor) {
    ensureWritable("publishContentUri", false);
    if (!saved_) {
        throw NativeFailure(kInvalidArgument, "publishContentUri",
                "The working copy must be saved and validated before publication.");
    }
    if (destinationDescriptor < 0
            || destinationDescriptor == sourceDescriptor_.get()
            || destinationDescriptor == stream_->descriptor()) {
        throw NativeFailure(kInvalidArgument, "publishContentUri",
                "The content destination descriptor is invalid or aliases a session-owned descriptor.");
    }

    verifySourceUnchanged("publishContentUri");

    struct stat destinationStatus {};
    if (::fstat(destinationDescriptor, &destinationStatus) != 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publishContentUri",
                "Unable to inspect the content destination before publication.", error);
    }
    if (!S_ISREG(destinationStatus.st_mode) || destinationStatus.st_size < 0) {
        throw NativeFailure(kWriteFailed, "publishContentUri",
                "The content provider did not expose a seekable regular-file destination.");
    }

    const ContentDescriptorAccess destinationAccess =
            inspectContentDestinationDescriptor(destinationDescriptor);
    if (destinationAccess.error == ContentDescriptorAccessError::FlagsUnavailable) {
        throw NativeFailure(writeFailureCode(destinationAccess.nativeError), "publishContentUri",
                "Unable to inspect the content destination access mode.",
                destinationAccess.nativeError);
    }
    if (destinationAccess.error == ContentDescriptorAccessError::ReadOnly) {
        throw NativeFailure(kReadOnly, "publishContentUri",
                "The content provider returned a read-only destination descriptor.");
    }
    if (destinationAccess.error == ContentDescriptorAccessError::AppendOnly) {
        throw NativeFailure(kWriteFailed, "publishContentUri",
                "The content provider returned an O_APPEND descriptor; safe overwrite is not possible.",
                0, {}, -1, -1, false);
    }

    const struct stat &expectedDestinationStatus = contentPublished_
            ? contentPublicationStatus_ : initialStatus_;
    if (destinationStatus.st_size != expectedDestinationStatus.st_size) {
        throw NativeFailure(kSourceChanged, "publishContentUri",
                "The content destination size changed since it was opened or last published.");
    }
    const ContentDestinationIdentity destinationIdentity =
            classifyContentDestinationIdentity(destinationStatus, expectedDestinationStatus);
    if (destinationIdentity == ContentDestinationIdentity::Stable
            && (destinationStatus.st_mtim.tv_sec != expectedDestinationStatus.st_mtim.tv_sec
                || destinationStatus.st_mtim.tv_nsec != expectedDestinationStatus.st_mtim.tv_nsec
                || destinationStatus.st_ctim.tv_sec != expectedDestinationStatus.st_ctim.tv_sec
                || destinationStatus.st_ctim.tv_nsec != expectedDestinationStatus.st_ctim.tv_nsec)) {
        throw NativeFailure(kSourceChanged, "publishContentUri",
                "The content destination changed since it was opened or last published.");
    }

    // Check random-access positioning without issuing a potentially mutating truncation probe.
    off_t currentOffset;
    do { currentOffset = ::lseek(destinationDescriptor, 0, SEEK_CUR); }
    while (currentOffset < 0 && errno == EINTR);
    if (currentOffset < 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publishContentUri",
                "The content provider does not support random-access positioning.", error);
    }
    struct stat preWriteStatus {};
    if (::fstat(destinationDescriptor, &preWriteStatus) != 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publishContentUri",
                "Unable to recheck the content destination before publication.", error);
    }
    if (preWriteStatus.st_size != destinationStatus.st_size
            || preWriteStatus.st_dev != destinationStatus.st_dev
            || preWriteStatus.st_ino != destinationStatus.st_ino) {
        throw NativeFailure(kSourceChanged, "publishContentUri",
                "The content destination changed during capability validation.");
    }
    off_t resetOffset;
    do { resetOffset = ::lseek(destinationDescriptor, 0, SEEK_SET); }
    while (resetOffset < 0 && errno == EINTR);
    if (resetOffset < 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publishContentUri",
                "Unable to position the content destination at its beginning.", error);
    }

    struct stat workingStatus {};
    if (::fstat(stream_->descriptor(), &workingStatus) != 0
            || !S_ISREG(workingStatus.st_mode) || workingStatus.st_size < 0) {
        const int error = errno;
        throw NativeFailure(kWriteFailed, "publishContentUri",
                "Unable to inspect the saved working copy.", error);
    }
    int syncResult;
    do { syncResult = ::fsync(stream_->descriptor()); }
    while (syncResult != 0 && errno == EINTR);
    if (syncResult != 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publishContentUri",
                "Unable to synchronize the saved working copy before publication.", error);
    }

    struct stat destinationBeforeWrite {};
    if (::fstat(destinationDescriptor, &destinationBeforeWrite) != 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publishContentUri",
                "Unable to verify the content destination immediately before writing.", error);
    }
    if (destinationBeforeWrite.st_dev == workingStatus.st_dev
            && destinationBeforeWrite.st_ino == workingStatus.st_ino) {
        throw NativeFailure(kInvalidArgument, "publishContentUri",
                "The content provider returned the session's private Working Copy instead of the original destination.");
    }

    if (destinationBeforeWrite.st_size != preWriteStatus.st_size
            || destinationBeforeWrite.st_dev != preWriteStatus.st_dev
            || destinationBeforeWrite.st_ino != preWriteStatus.st_ino
            || destinationBeforeWrite.st_mtim.tv_sec != preWriteStatus.st_mtim.tv_sec
            || destinationBeforeWrite.st_mtim.tv_nsec != preWriteStatus.st_mtim.tv_nsec
            || destinationBeforeWrite.st_ctim.tv_sec != preWriteStatus.st_ctim.tv_sec
            || destinationBeforeWrite.st_ctim.tv_nsec != preWriteStatus.st_ctim.tv_nsec) {
        throw NativeFailure(kSourceChanged, "publishContentUri",
                "The content destination changed immediately before publication.");
    }

    std::array<char, 64U * 1024U> buffer{};
    off_t offset = 0;
    bool destinationMayBeModified = false;
    while (offset < workingStatus.st_size) {
        const size_t requested = static_cast<size_t>(std::min<off_t>(
                static_cast<off_t>(buffer.size()), workingStatus.st_size - offset));
        ssize_t count;
        do { count = ::pread(stream_->descriptor(), buffer.data(), requested, offset); }
        while (count < 0 && errno == EINTR);
        if (count <= 0) {
            const int error = count == 0 ? EIO : errno;
            throw NativeFailure(writeFailureCode(error), "publishContentUri",
                    "Unable to read the complete saved working copy.", error,
                    {}, -1, -1, destinationMayBeModified);
        }

        ssize_t written = 0;
        while (written < count) {
            destinationMayBeModified = true;
            ssize_t result;
            do {
                result = ::write(destinationDescriptor, buffer.data() + written,
                                 static_cast<size_t>(count - written));
            } while (result < 0 && errno == EINTR);
            if (result <= 0) {
                const int error = result == 0 ? EIO : errno;
                throw NativeFailure(writeFailureCode(error), "publishContentUri",
                        "The content provider failed while writing the saved audio file.", error,
                        {}, -1, -1, destinationMayBeModified);
            }
            written += result;
        }
        offset += count;
    }

    if (workingStatus.st_size < destinationStatus.st_size) {
        const int truncateResult = truncateContentDestination(
                destinationDescriptor,
                workingStatus.st_size,
                destinationMayBeModified,
                ::ftruncate);
        if (truncateResult != 0) {
            const int error = errno;
            throw NativeFailure(writeFailureCode(error), "publishContentUri",
                    "The content provider failed to truncate the previous trailing bytes.", error,
                    {}, -1, -1, destinationMayBeModified);
        }
    }

    do { syncResult = ::fsync(destinationDescriptor); }
    while (syncResult != 0 && errno == EINTR);
    const int syncError = syncResult == 0 ? 0 : errno;
    const bool durabilityUnsupported = syncError == EINVAL || syncError == ENOTSUP
            || syncError == EOPNOTSUPP;
    if (syncResult != 0 && !durabilityUnsupported) {
        throw NativeFailure(writeFailureCode(syncError), "publishContentUri",
                "The content provider could not synchronize the published destination.",
                syncError, {}, -1, -1, destinationMayBeModified);
    }

    struct stat finalDestinationStatus {};
    if (::fstat(destinationDescriptor, &finalDestinationStatus) != 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publishContentUri",
                "Unable to verify the content provider's published destination.",
                error, {}, -1, -1, destinationMayBeModified);
    }
    if (finalDestinationStatus.st_size != workingStatus.st_size) {
        throw NativeFailure(kWriteFailed, "publishContentUri",
                "The content provider did not expose the complete published file size.",
                EIO, {}, -1, -1, destinationMayBeModified);
    }

    contentPublicationStatus_ = finalDestinationStatus;
    contentPublished_ = true;

    struct stat refreshedSourceStatus {};
    if (::fstat(sourceDescriptor_.get(), &refreshedSourceStatus) == 0) {
        initialStatus_ = refreshedSourceStatus;
    }

    return syncResult == 0 ? 0 : 1;
}

} // namespace taglib_android::internal
