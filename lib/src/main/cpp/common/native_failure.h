#pragma once

#include <jni.h>

#include <stdexcept>
#include <string>
#include <utility>

#include "common/error_codes.h"

namespace taglib_android { class CheckedFdIOStream; }

namespace taglib_android::internal {

enum class NativeFailureStage : jint {
    Unknown = 0,
    Prevalidation = 1,
    Writer = 2,
    StreamIo = 3,
    Reopen = 4,
    ResourceLimit = 5
};

inline bool isPublicationOperation(const std::string &operation) noexcept {
    return operation == "publish" || operation == "publishContentUri";
}

inline NativeFailureStage inferNativeFailureStage(
        jint errorCode,
        const std::string &operation
) noexcept {
    if (errorCode == kResourceLimit) return NativeFailureStage::ResourceLimit;
    if (isPublicationOperation(operation)) return NativeFailureStage::Prevalidation;
    if (operation == "save") {
        if (errorCode == kInvalidArgument || errorCode == kReadOnly
                || errorCode == kSaveRejected || errorCode == kInvalidFile
                || errorCode == kSourceChanged || errorCode == kSessionClosed) {
            return NativeFailureStage::Prevalidation;
        }
        if (errorCode == kWriteFailed) return NativeFailureStage::Writer;
        return NativeFailureStage::Unknown;
    }
    if (operation == "validateSavedCopy") return NativeFailureStage::Reopen;
    return NativeFailureStage::Unknown;
}

struct NativeFailure final : std::runtime_error {
    NativeFailure(
            jint errorCode,
            std::string operationName,
            std::string detail,
            jint posixError = 0,
            std::string budget = {},
            jlong actual = -1,
            jlong maximum = -1,
            bool mayModifyDestination = false,
            NativeFailureStage stage = NativeFailureStage::Unknown,
            jlong writtenBytes = -1
    )
            : std::runtime_error(std::move(detail)),
              code(errorCode),
              operation(std::move(operationName)),
              nativeErrno(posixError),
              resourceName(std::move(budget)),
              actualValue(actual),
              maximumValue(maximum),
              destinationMayBeModified(mayModifyDestination),
              failureStage(errorCode == kResourceLimit
                      ? NativeFailureStage::ResourceLimit
                      : (stage == NativeFailureStage::Unknown
                              ? inferNativeFailureStage(errorCode, operation) : stage)),
              bytesWritten(writtenBytes >= 0
                      ? writtenBytes : (isPublicationOperation(operation) ? 0 : -1)) {}

    jint code;
    std::string operation;
    jint nativeErrno;
    std::string resourceName;
    jlong actualValue;
    jlong maximumValue;
    bool destinationMayBeModified;
    NativeFailureStage failureStage;
    jlong bytesWritten;
};

[[noreturn]] void throwStreamFailure(
        const char *operation,
        const taglib_android::CheckedFdIOStream &stream
);

void throwNativeException(
        JNIEnv *environment,
        jint code,
        const std::string &operation,
        const std::string &message,
        jint nativeErrno = 0,
        const std::string &resourceName = {},
        jlong actualValue = -1,
        jlong maximumValue = -1,
        bool destinationMayBeModified = false,
        jint failureStage = 0,
        jlong bytesWritten = -1
);

void throwFailure(JNIEnv *environment, const NativeFailure &failure);
void throwCurrentException(JNIEnv *environment, const char *operation);

} // namespace taglib_android::internal
