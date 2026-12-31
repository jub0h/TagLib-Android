#include "native_bridge_internal.h"
#include "common/source_file_version.h"

using namespace taglib_android::internal;

extern "C" JNIEXPORT jint JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeLockFile(
        JNIEnv *environment,
        jclass bridgeClass,
        jint fileDescriptor,
        jboolean nonBlocking
) {
    (void) environment;
    (void) bridgeClass;

    if (fileDescriptor < 0) {
        return EBADF;
    }

    int operation = LOCK_EX;
    if (nonBlocking == JNI_TRUE) {
        operation |= LOCK_NB;
    }

    int result;
    do {
        result = ::flock(fileDescriptor, operation);
    } while (result != 0 && errno == EINTR);

    return result == 0 ? 0 : errno;
}

extern "C" JNIEXPORT jint JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeUnlockFile(
        JNIEnv *environment,
        jclass bridgeClass,
        jint fileDescriptor
) {
    (void) environment;
    (void) bridgeClass;

    if (fileDescriptor < 0) {
        return EBADF;
    }

    int result;
    do {
        result = ::flock(fileDescriptor, LOCK_UN);
    } while (result != 0 && errno == EINTR);

    return result == 0 ? 0 : errno;
}

extern "C" JNIEXPORT jlongArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetSourceFileVersion(
        JNIEnv *environment,
        jclass bridgeClass,
        jint fileDescriptor
) {
    (void) bridgeClass;

    try {
        if (environment->ExceptionCheck()) return nullptr;
        if (fileDescriptor < 0) {
            throw NativeFailure(kInvalidArgument, "sourceFileVersion",
                    "The source file descriptor is invalid.");
        }

        struct stat status {};
        if (::fstat(fileDescriptor, &status) != 0) {
            const int error = errno;
            throw NativeFailure(error == EACCES || error == EPERM
                            ? kSourcePermissionDenied : kSourceOpenFailed,
                    "sourceFileVersion",
                    "Unable to inspect the source file descriptor.", error);
        }
        if (!S_ISREG(status.st_mode) || status.st_size < 0) {
            throw NativeFailure(kSourceOpenFailed, "sourceFileVersion",
                    "The source must be a regular file with a non-negative size.");
        }

        const auto snapshot = sourceFileVersionFromStat(status);
        const std::array<jlong, 7> values = {
                static_cast<jlong>(snapshot.device),
                static_cast<jlong>(snapshot.inode),
                static_cast<jlong>(snapshot.size),
                static_cast<jlong>(snapshot.modificationSeconds),
                static_cast<jlong>(snapshot.modificationNanoseconds),
                static_cast<jlong>(snapshot.changeSeconds),
                static_cast<jlong>(snapshot.changeNanoseconds)
        };
        jlongArray result = environment->NewLongArray(static_cast<jsize>(values.size()));
        if (result == nullptr || environment->ExceptionCheck()) {
            return nullptr;
        }
        environment->SetLongArrayRegion(
                result, 0, static_cast<jsize>(values.size()), values.data());
        if (environment->ExceptionCheck()) {
            return nullptr;
        }
        return result;
    } catch (...) {
        throwCurrentException(environment, "sourceFileVersion");
        return nullptr;
    }
}

extern "C" JNIEXPORT jlong JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeOpen(
        JNIEnv *environment,
        jclass bridgeClass,
        jint borrowedSourceDescriptor,
        jint borrowedWorkingCopyDescriptor,
        jboolean readOnly,
        jlongArray expectedSourceVersion,
        jlong maxFileSizeBytes,
        jint maxSingleReadBytes,
        jlong maxMetadataBytes,
        jint maxTextFieldBytes,
        jint maxTextFields,
        jlong maxArtworkBytes,
        jint maxArtworkCount,
        jlong maxTotalArtworkBytes,
        jint maxArtworkMimeBytes,
        jint maxArtworkDescriptionBytes,
        jobject resourceBudgets,
        jint matroskaReadStyle,
        jint audioPropertiesReadStyle
) {
    (void) bridgeClass;

    try {
        if (environment->ExceptionCheck()) return 0;
        if (borrowedSourceDescriptor < 0
                || borrowedWorkingCopyDescriptor < -1
                || (readOnly == JNI_TRUE && borrowedWorkingCopyDescriptor != -1)
                || (readOnly == JNI_FALSE && borrowedWorkingCopyDescriptor < 0)
                || (readOnly == JNI_TRUE && expectedSourceVersion != nullptr)
                || (readOnly == JNI_FALSE && expectedSourceVersion == nullptr)
                || (readOnly != JNI_TRUE && readOnly != JNI_FALSE)
                || maxFileSizeBytes < 0
                || maxFileSizeBytes > 64LL * 1024LL * 1024LL * 1024LL
                || maxSingleReadBytes <= 0
                || maxSingleReadBytes > 256 * 1024 * 1024
                || maxMetadataBytes <= 0
                || maxMetadataBytes > 512LL * 1024LL * 1024LL
                || maxTextFieldBytes <= 0
                || maxTextFieldBytes > 16 * 1024 * 1024
                || maxTextFields <= 0
                || maxTextFields > 250000
                || maxArtworkBytes <= 0
                || maxArtworkBytes > 32LL * 1024LL * 1024LL
                || maxArtworkCount <= 0
                || maxArtworkCount > 256
                || maxTotalArtworkBytes <= 0
                || maxTotalArtworkBytes > 64LL * 1024LL * 1024LL
                || maxArtworkMimeBytes <= 0
                || maxArtworkMimeBytes > 1024
                || maxArtworkDescriptionBytes <= 0
                || maxArtworkDescriptionBytes > 1024 * 1024
                || matroskaReadStyle < 0 || matroskaReadStyle > 2
                || audioPropertiesReadStyle < 0 || audioPropertiesReadStyle > 2) {
            throw NativeFailure(
                    kInvalidArgument,
                    "open",
                    "The native open arguments are invalid."
            );
        }

        constexpr jsize kSourceVersionFieldCount = 7;
        std::array<jlong, static_cast<size_t>(kSourceVersionFieldCount)> expectedSourceVersionValues{};
        if (expectedSourceVersion != nullptr) {
            if (environment->GetArrayLength(expectedSourceVersion) != kSourceVersionFieldCount) {
                throw NativeFailure(kInvalidArgument, "open",
                        "The expected source-version snapshot has an invalid field count.");
            }
            environment->GetLongArrayRegion(
                    expectedSourceVersion,
                    0,
                    kSourceVersionFieldCount,
                    expectedSourceVersionValues.data());
            if (environment->ExceptionCheck()) return 0;
        }

        if (resourceBudgets == nullptr) {
            throw NativeFailure(kInvalidArgument, "open", "The resource-budget DTO is required.");
        }
        jclass budgetClass = environment->GetObjectClass(resourceBudgets);
        if (budgetClass == nullptr || environment->ExceptionCheck()) return 0;
        auto readInt = [&](const char *name) -> jint {
            jfieldID field = getFieldIdCached(environment, budgetClass, name, "I");
            if (field == nullptr || environment->ExceptionCheck()) {
                throw NativeFailure(kInvalidArgument, "open", "A resource-budget field is unavailable.");
            }
            return environment->GetIntField(resourceBudgets, field);
        };
        auto readLong = [&](const char *name) -> jlong {
            jfieldID field = getFieldIdCached(environment, budgetClass, name, "J");
            if (field == nullptr || environment->ExceptionCheck()) {
                throw NativeFailure(kInvalidArgument, "open", "A resource-budget field is unavailable.");
            }
            return environment->GetLongField(resourceBudgets, field);
        };
        const jint containerDepth = readInt("maxContainerDepth");
        const jint containerLevel = readInt("maxContainerItemsPerLevel");
        const jint containerTotal = readInt("maxTotalContainerItems");
        const jlong compressedFrame = readLong("maxCompressedInputBytesPerFrame");
        const jlong expandedFrame = readLong("maxExpandedBytesPerFrame");
        const jint compressionRatio = readInt("maxCompressionRatio");
        const jlong compressedTotal = readLong("maxTotalCompressedInputBytes");
        const jlong expandedTotal = readLong("maxTotalExpandedBytes");
        const jint decompressionOperations = readInt("maxDecompressionOperations");
        const jlong scanBytes = readLong("maxScanBytes");
        const jlong scanReadOperations = readLong("maxScanReadOperations");
        const jlong scanSeekOperations = readLong("maxScanSeekOperations");
        const jlong maxAttachmentBytes = readLong("maxAttachmentBytes");
        const jint maxAttachmentCount = readInt("maxAttachmentCount");
        const jlong maxTotalAttachmentBytes = readLong("maxTotalAttachmentBytes");
        environment->DeleteLocalRef(budgetClass);
        if (environment->ExceptionCheck()) return 0;
        constexpr jlong kMiB = 1024LL * 1024LL;
        constexpr jlong kGiB = 1024LL * kMiB;
        if (maxAttachmentBytes <= 0 || maxAttachmentBytes > 32LL * kMiB
                || maxAttachmentCount <= 0 || maxAttachmentCount > 256
                || maxTotalAttachmentBytes <= 0 || maxTotalAttachmentBytes > 64LL * kMiB
                || maxAttachmentBytes > maxTotalAttachmentBytes) {
            throw NativeFailure(kInvalidArgument, "open",
                    "The Matroska attachment resource budgets are invalid.");
        }

        if (containerDepth < 1 || containerDepth > 256
                || containerLevel < 1 || containerLevel > 65536
                || containerTotal < 1 || containerTotal > 1000000
                || containerLevel > containerTotal
                || compressedFrame <= 0 || compressedFrame > 256LL * kMiB
                || expandedFrame <= 0 || expandedFrame > 256LL * kMiB
                || compressionRatio < 1 || compressionRatio > 1024
                || compressedTotal <= 0 || compressedTotal > kGiB
                || expandedTotal <= 0 || expandedTotal > kGiB
                || compressedFrame > compressedTotal || expandedFrame > expandedTotal
                || decompressionOperations < 1 || decompressionOperations > 1000000
                || scanBytes <= 0 || scanBytes > 8LL * kGiB
                || scanReadOperations <= 0 || scanReadOperations > 16000000LL
                || scanSeekOperations <= 0 || scanSeekOperations > 16000000LL) {
            throw NativeFailure(kInvalidArgument, "open", "The resource-budget configuration is outside the supported range.");
        }
        taglib_android::ContainerBudgetState containerState;
        containerState.limits.maxContainerDepth = static_cast<unsigned int>(containerDepth);
        containerState.limits.maxContainerItemsPerLevel = static_cast<unsigned int>(containerLevel);
        containerState.limits.maxTotalContainerItems = static_cast<unsigned int>(containerTotal);
        taglib_android::CompressionBudgetState compressionState;
        compressionState.limits.maxCompressedInputBytesPerFrame = static_cast<uint64_t>(compressedFrame);
        compressionState.limits.maxExpandedBytesPerFrame = static_cast<uint64_t>(expandedFrame);
        compressionState.limits.maxCompressionRatio = static_cast<uint64_t>(compressionRatio);
        compressionState.limits.maxTotalCompressedInputBytes = static_cast<uint64_t>(compressedTotal);
        compressionState.limits.maxTotalExpandedBytes = static_cast<uint64_t>(expandedTotal);
        compressionState.limits.maxDecompressionOperations = static_cast<uint64_t>(decompressionOperations);
        taglib_android::ScanBudgetLimits scanLimits;
        scanLimits.maxScanBytes = static_cast<uint64_t>(scanBytes);
        scanLimits.maxScanReadOperations = static_cast<uint64_t>(scanReadOperations);
        scanLimits.maxScanSeekOperations = static_cast<uint64_t>(scanSeekOperations);

        const int sourceFlags = getDescriptorFlags(borrowedSourceDescriptor);
        if (sourceFlags < 0) {
            const int error = errno;
            throw NativeFailure(
                    kSourceOpenFailed,
                    "open",
                    "Unable to inspect the source descriptor access mode.",
                    error
            );
        }
        if ((sourceFlags & O_ACCMODE) != O_RDONLY) {
            throw NativeFailure(
                    kReadOnly,
                    "open",
                    "The original source descriptor must be opened read-only."
            );
        }

        int parserBorrowedDescriptor = borrowedSourceDescriptor;
        if (readOnly == JNI_FALSE) {
            const int workingCopyFlags = getDescriptorFlags(borrowedWorkingCopyDescriptor);
            if (workingCopyFlags < 0) {
                const int error = errno;
                throw NativeFailure(
                        kSourceOpenFailed,
                        "open",
                        "Unable to inspect the working-copy descriptor access mode.",
                        error
                );
            }
            if ((workingCopyFlags & O_ACCMODE) != O_RDWR) {
                throw NativeFailure(
                        kReadOnly,
                        "open",
                        "The working-copy descriptor must be opened for read and write."
                );
            }
            parserBorrowedDescriptor = borrowedWorkingCopyDescriptor;
        }

        const int sourceDuplicate = duplicateDescriptor(borrowedSourceDescriptor);
        if (sourceDuplicate < 0) {
            const int error = errno;
            throw NativeFailure(
                    error == EACCES || error == EPERM
                            ? kSourcePermissionDenied
                            : kSourceOpenFailed,
                    "open",
                    "Unable to duplicate the original source descriptor.",
                    error
            );
        }
        ScopedFd sourceGuard(sourceDuplicate);

        struct stat initialStatus {};
        if (::fstat(sourceGuard.get(), &initialStatus) != 0) {
            const int error = errno;
            throw NativeFailure(
                    error == EACCES || error == EPERM
                            ? kSourcePermissionDenied
                            : kSourceOpenFailed,
                    "open",
                    "Unable to inspect the original source descriptor.",
                    error
            );
        }

        if (!S_ISREG(initialStatus.st_mode)) {
            throw NativeFailure(
                    kSourceOpenFailed,
                    "open",
                    "The original source must be a seekable regular file."
            );
        }

        if (initialStatus.st_size < 0) {
            throw NativeFailure(
                    kSourceOpenFailed,
                    "open",
                    "The original source reports an invalid size."
            );
        }

        if (readOnly == JNI_FALSE) {
            const SourceFileVersionSnapshot expectedVersion = {
                    static_cast<std::uint64_t>(expectedSourceVersionValues[0]),
                    static_cast<std::uint64_t>(expectedSourceVersionValues[1]),
                    static_cast<std::int64_t>(expectedSourceVersionValues[2]),
                    static_cast<std::int64_t>(expectedSourceVersionValues[3]),
                    static_cast<std::int64_t>(expectedSourceVersionValues[4]),
                    static_cast<std::int64_t>(expectedSourceVersionValues[5]),
                    static_cast<std::int64_t>(expectedSourceVersionValues[6])
            };
            if (!matchesSourceFileVersion(initialStatus, expectedVersion)) {
                throw NativeFailure(kSourceChanged, "open",
                        "The original source changed after its private Working Copy was created.");
            }
        }

        if (maxFileSizeBytes > 0
                && static_cast<uint64_t>(initialStatus.st_size)
                        > static_cast<uint64_t>(maxFileSizeBytes)) {
            throw NativeFailure(
                    kResourceLimit,
                    "open",
                    "The original source exceeds maxFileSizeBytes.",
                    0,
                    "maxFileSizeBytes",
                    static_cast<jlong>(initialStatus.st_size),
                    maxFileSizeBytes
            );
        }

        if (readOnly == JNI_FALSE) {
            struct stat workingCopyStatus {};
            if (::fstat(borrowedWorkingCopyDescriptor, &workingCopyStatus) != 0) {
                const int error = errno;
                throw NativeFailure(
                        kSourceOpenFailed,
                        "open",
                        "Unable to inspect the working-copy descriptor.",
                        error
                );
            }
            if (!S_ISREG(workingCopyStatus.st_mode)
                    || workingCopyStatus.st_nlink != 1
                    || workingCopyStatus.st_size != initialStatus.st_size
                    || (workingCopyStatus.st_dev == initialStatus.st_dev
                            && workingCopyStatus.st_ino == initialStatus.st_ino)) {
                throw NativeFailure(
                        kInvalidArgument,
                        "open",
                        "The working copy must be a distinct regular file with the source size."
                );
            }
        }

        const int streamDuplicate = duplicateDescriptor(parserBorrowedDescriptor);
        if (streamDuplicate < 0) {
            const int error = errno;
            throw NativeFailure(
                    error == EACCES || error == EPERM
                            ? kSourcePermissionDenied
                            : kSourceOpenFailed,
                    "open",
                    "Unable to duplicate the parser stream descriptor.",
                    error
            );
        }
        ScopedFd streamGuard(streamDuplicate);

        auto stream = std::make_unique<taglib_android::CheckedFdIOStream>(
                streamGuard.get(),
                readOnly == JNI_TRUE,
                static_cast<size_t>(maxSingleReadBytes),
                scanLimits
        );
        (void) streamGuard.release();

        if (!stream->isOpen() || stream->hasError()) {
            const int error = stream->errorNumber();
            stream.reset();
            throw NativeFailure(
                    kSourceOpenFailed,
                    "open",
                    "The selected parser descriptor is not suitable for random-access parsing.",
                    error
            );
        }

        Format format = Format::MPEG;
        std::unique_ptr<TagLib::File> parser;
        {
            taglib_android::ScopedCompressionBudget compressionBudget(compressionState);
            taglib_android::ScopedContainerBudget containerBudget(containerState);
            parser = createParser(
                    stream.get(), &format, matroskaReadStyle, audioPropertiesReadStyle);
        }
        if (containerState.resourceLimitExceeded) {
            throw NativeFailure(kResourceLimit, "open", containerState.detail, 0,
                    containerState.resourceName, containerState.actualValue,
                    containerState.maximumValue);
        }
        if (compressionState.failure == taglib_android::CompressionFailure::ResourceLimit) {
            throw NativeFailure(kResourceLimit, "open", compressionState.detail, 0,
                    compressionState.resourceName, compressionState.actualValue,
                    compressionState.maximumValue);
        }
        if (compressionState.failure == taglib_android::CompressionFailure::InvalidData) {
            throw NativeFailure(kParserIncomplete, "open", compressionState.detail);
        }

        if (parser == nullptr) {
            throw NativeFailure(
                    kUnsupportedFormat,
                    "open",
                    "The source format is not supported by this parser build."
            );
        }

        if (!parser->isOpen() || !parser->isValid()) {
            if (stream->hasError() || stream->resourceLimitExceeded()) {
                throwStreamFailure("open", *stream);
            }
            throw NativeFailure(
                    kInvalidFile,
                    "open",
                    "The source has a recognized signature but is not a valid audio file."
            );
        }

        TagLib::AudioProperties *audioProperties = nullptr;
        {
            taglib_android::ScopedContainerBudget containerBudget(containerState);
            taglib_android::ScopedCompressionBudget compressionBudget(compressionState);
            audioProperties = parser->audioProperties();
        }
        if (containerState.resourceLimitExceeded) {
            throw NativeFailure(kResourceLimit, "open", containerState.detail, 0,
                    containerState.resourceName, containerState.actualValue, containerState.maximumValue);
        }
        if (compressionState.failure == taglib_android::CompressionFailure::ResourceLimit) {
            throw NativeFailure(kResourceLimit, "open", compressionState.detail, 0,
                    compressionState.resourceName, compressionState.actualValue, compressionState.maximumValue);
        }
        if (compressionState.failure == taglib_android::CompressionFailure::InvalidData) {
            throw NativeFailure(kParserIncomplete, "open", compressionState.detail);
        }
        if (stream->hasError() || stream->resourceLimitExceeded()) {
            throwStreamFailure("open", *stream);
        }
        if (audioProperties == nullptr) {
            throw NativeFailure(
                    kInvalidFile,
                    "open",
                    "The recognized container does not expose an audio stream."
            );
        }

        auto session = std::make_shared<NativeSession>(
                std::move(sourceGuard),
                std::move(stream),
                std::move(parser),
                format,
                initialStatus,
                maxMetadataBytes,
                maxTextFieldBytes,
                maxTextFields,
                maxArtworkBytes,
                maxArtworkCount,
                maxTotalArtworkBytes,
                maxArtworkMimeBytes,
                maxArtworkDescriptionBytes,
                maxAttachmentBytes,
                maxAttachmentCount,
                maxTotalAttachmentBytes,
                std::move(containerState),
                std::move(compressionState),
                scanLimits,
                static_cast<size_t>(maxSingleReadBytes),
                matroskaReadStyle,
                audioPropertiesReadStyle
        );
        session->verifySourceUnchanged("open");
        return registerSession(std::move(session));
    } catch (...) {
        throwCurrentException(environment, "open");
        return 0;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetFormatInfo(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::unique_lock<std::mutex> guard(session->mutex());
        session->ensureOpen("formatInfo");
        taglib_android::ScopedContainerBudget containerScope(session->containerBudgetState());
        taglib_android::ScopedCompressionBudget compressionScope(session->compressionBudgetState());
        NativeFormatInfoSnapshot snapshot = session->formatInfoSnapshot();
        session->verifyStream("formatInfo");
        guard.unlock();
        return newFormatInfo(environment, snapshot);
    } catch (...) {
        throwCurrentException(environment, "formatInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetIoMetrics(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::unique_lock<std::mutex> guard(session->mutex());
        session->ensureOpen("ioMetrics");

        const jlong ioBytesRead = static_cast<jlong>(session->ioBytesRead());
        const jlong ioReadCalls = static_cast<jlong>(session->ioReadCalls());
        const jlong ioSeekCalls = static_cast<jlong>(session->ioSeekCalls());
        const jlong containerElements = static_cast<jlong>(session->containerElements());
        const jlong maxContainerDepth = static_cast<jlong>(session->maxContainerDepthReached());
        const jlong decompressionOperations = static_cast<jlong>(session->decompressionOperations());
        const jlong compressedInputBytes = static_cast<jlong>(session->compressedInputBytes());
        const jlong expandedOutputBytes = static_cast<jlong>(session->expandedOutputBytes());
        const jlong artworkCount = static_cast<jlong>(session->artworkCount());
        const jlong artworkBytesTransferred = static_cast<jlong>(session->artworkBytesTransferred());
        guard.unlock();

        jclass dtoClass = findClassCached(environment,
                "io/github/jub0h/taglib/android/internal/NativeIoMetrics"
        );
        if (dtoClass == nullptr || environment->ExceptionCheck()) {
            return nullptr;
        }

        jmethodID constructor = getMethodIdCached(environment,
                dtoClass,
                "<init>",
                "(JJJJJJJJJJ)V"
        );
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }

        jobject result = environment->NewObject(
                dtoClass,
                constructor,
                ioBytesRead,
                ioReadCalls,
                ioSeekCalls,
                containerElements,
                maxContainerDepth,
                decompressionOperations,
                compressedInputBytes,
                expandedOutputBytes,
                artworkCount,
                artworkBytesTransferred
        );
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "ioMetrics");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeClose(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        if (handle <= 0) return;

        std::shared_ptr<NativeSession> session = removeSession(handle);
        if (session == nullptr) return;

        std::lock_guard<std::mutex> guard(session->mutex());
        const jint closeError = session->closeResources();
        if (closeError != 0) {
            throw NativeFailure(
                    kCleanupFailed,
                    "close",
                    "Failed to close the native session descriptors.",
                    closeError
            );
        }
    } catch (...) {
        throwCurrentException(environment, "close");
    }
}
