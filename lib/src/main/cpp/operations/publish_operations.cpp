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
                "Unable to inspect the saved working copy.", error,
                {}, -1, -1, false, NativeFailureStage::StreamIo);
    }
    int syncResult;
    do { syncResult = ::fsync(stream_->descriptor()); }
    while (syncResult != 0 && errno == EINTR);
    if (syncResult != 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publish",
                "Unable to synchronize the saved working copy before publication.", error,
                {}, -1, -1, false, NativeFailureStage::StreamIo);
    }

    const int temporaryDescriptor = ::openat(
            directoryDescriptor, temporaryName.c_str(),
            O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (temporaryDescriptor < 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publish",
                "Unable to create an exclusive publication temporary file.", error,
                {}, -1, -1, false, NativeFailureStage::StreamIo);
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
                    "Unable to read the complete saved working copy.", error,
                    {}, -1, -1, false, NativeFailureStage::StreamIo);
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
                        "Unable to write the complete publication temporary file.", error,
                        {}, -1, -1, false, NativeFailureStage::StreamIo);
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
                "Unable to preserve the original file permission bits.", error,
                {}, -1, -1, false, NativeFailureStage::StreamIo);
    }
    do { syncResult = ::fsync(temporaryDescriptor); }
    while (syncResult != 0 && errno == EINTR);
    if (syncResult != 0) {
        const int error = errno;
        cleanupTemporary();
        throw NativeFailure(writeFailureCode(error), "publish",
                "Unable to synchronize the publication temporary file.", error,
                {}, -1, -1, false, NativeFailureStage::StreamIo);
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
                "Unable to retain a read-only descriptor for the publication file.", error,
                {}, -1, -1, false, NativeFailureStage::Reopen);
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
                "The publication temporary file could not be verified.", error,
                {}, -1, -1, false, NativeFailureStage::Reopen);
    }

    // Register the new inode before rename exposes it to newly opened sessions.
    registerResourceMutexAlias(publishedStatus, resourceMutex);

    if (::renameat(directoryDescriptor, temporaryName.c_str(),
                   directoryDescriptor, destinationName.c_str()) != 0) {
        const int error = errno;
        cleanupTemporary();
        throw NativeFailure(writeFailureCode(error), "publish",
                "Atomic replacement of the original destination failed.", error,
                {}, -1, -1, false, NativeFailureStage::StreamIo);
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

    const ContentDestinationPreflight preflight =
            preflightContentDestination(destinationDescriptor);
    switch (preflight.error) {
        case ContentDestinationPreflightError::None:
            break;
        case ContentDestinationPreflightError::StatFailed:
        case ContentDestinationPreflightError::FlagsUnavailable:
        case ContentDestinationPreflightError::NotSeekable:
        case ContentDestinationPreflightError::ResetPositionFailed:
            throw NativeFailure(writeFailureCode(preflight.nativeError), "publishContentUri",
                    "The content destination failed non-mutating descriptor prevalidation.",
                    preflight.nativeError);
        case ContentDestinationPreflightError::NotRegular:
            throw NativeFailure(kWriteFailed, "publishContentUri",
                    "The content provider did not expose a seekable regular-file destination.");
        case ContentDestinationPreflightError::ReadOnly:
            throw NativeFailure(kReadOnly, "publishContentUri",
                    "The content provider returned a read-only destination descriptor.");
        case ContentDestinationPreflightError::AppendOnly:
            throw NativeFailure(kWriteFailed, "publishContentUri",
                    "The content provider returned an O_APPEND descriptor; safe overwrite is not possible.",
                    0, {}, -1, -1, false);
        case ContentDestinationPreflightError::ChangedDuringPreflight:
            throw NativeFailure(kSourceChanged, "publishContentUri",
                    "The content destination changed during non-mutating descriptor prevalidation.");
    }

    const struct stat destinationStatus = preflight.status;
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

    // The preflight left the non-append regular-file descriptor positioned at byte zero.
    const struct stat preWriteStatus = destinationStatus;

    struct stat workingStatus {};
    if (::fstat(stream_->descriptor(), &workingStatus) != 0
            || !S_ISREG(workingStatus.st_mode) || workingStatus.st_size < 0) {
        const int error = errno;
        throw NativeFailure(kWriteFailed, "publishContentUri",
                "Unable to inspect the saved working copy.", error,
                {}, -1, -1, false, NativeFailureStage::StreamIo);
    }
    int syncResult;
    do { syncResult = ::fsync(stream_->descriptor()); }
    while (syncResult != 0 && errno == EINTR);
    if (syncResult != 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publishContentUri",
                "Unable to synchronize the saved working copy before publication.", error,
                {}, -1, -1, false, NativeFailureStage::StreamIo);
    }

    struct stat destinationBeforeWrite {};
    if (::fstat(destinationDescriptor, &destinationBeforeWrite) != 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publishContentUri",
                "Unable to verify the content destination immediately before writing.", error,
                {}, -1, -1, false, NativeFailureStage::StreamIo);
    }
    if (destinationBeforeWrite.st_dev == workingStatus.st_dev
            && destinationBeforeWrite.st_ino == workingStatus.st_ino) {
        throw NativeFailure(kInvalidArgument, "publishContentUri",
                "The content provider returned the session's private Working Copy instead of the original destination.");
    }

    const bool destinationSizeChanged =
            destinationBeforeWrite.st_size != preWriteStatus.st_size;
    const ContentDestinationIdentity preWriteIdentity =
            classifyContentDestinationIdentity(destinationBeforeWrite, preWriteStatus);
    const bool destinationMetadataChanged =
            preWriteIdentity == ContentDestinationIdentity::Stable
            && (destinationBeforeWrite.st_mtim.tv_sec != preWriteStatus.st_mtim.tv_sec
                || destinationBeforeWrite.st_mtim.tv_nsec != preWriteStatus.st_mtim.tv_nsec
                || destinationBeforeWrite.st_ctim.tv_sec != preWriteStatus.st_ctim.tv_sec
                || destinationBeforeWrite.st_ctim.tv_nsec != preWriteStatus.st_ctim.tv_nsec);
    if (destinationSizeChanged || destinationMetadataChanged) {
        throw NativeFailure(kSourceChanged, "publishContentUri",
                "The content destination changed immediately before publication.");
    }

    std::array<char, 64U * 1024U> buffer{};
    off_t offset = 0;
    bool destinationMayBeModified = false;
    jlong destinationBytesWritten = 0;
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
                    {}, -1, -1, destinationMayBeModified,
                    NativeFailureStage::StreamIo, destinationBytesWritten);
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
                        {}, -1, -1, destinationMayBeModified,
                        NativeFailureStage::StreamIo, destinationBytesWritten);
            }
            written += result;
            destinationBytesWritten += static_cast<jlong>(result);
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
                    {}, -1, -1, destinationMayBeModified,
                    NativeFailureStage::StreamIo, destinationBytesWritten);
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
                syncError, {}, -1, -1, destinationMayBeModified,
                NativeFailureStage::StreamIo, destinationBytesWritten);
    }

    struct stat finalDestinationStatus {};
    if (::fstat(destinationDescriptor, &finalDestinationStatus) != 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publishContentUri",
                "Unable to verify the content provider's published destination.",
                error, {}, -1, -1, destinationMayBeModified,
                NativeFailureStage::StreamIo, destinationBytesWritten);
    }
    if (finalDestinationStatus.st_size != workingStatus.st_size) {
        throw NativeFailure(kWriteFailed, "publishContentUri",
                "The content provider did not expose the complete published file size.",
                EIO, {}, -1, -1, destinationMayBeModified,
                NativeFailureStage::StreamIo, destinationBytesWritten);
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
