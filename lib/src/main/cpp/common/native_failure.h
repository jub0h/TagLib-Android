#pragma once

#include <jni.h>

#include <stdexcept>
#include <string>
#include <utility>

#include "common/error_codes.h"

namespace taglib_android { class CheckedFdIOStream; }

namespace taglib_android::internal {

struct NativeFailure final : std::runtime_error {
    NativeFailure(
            jint errorCode,
            std::string operationName,
            std::string detail,
            jint posixError = 0,
            std::string budget = {},
            jlong actual = -1,
            jlong maximum = -1,
            bool mayModifyDestination = false
    )
            : std::runtime_error(std::move(detail)),
              code(errorCode),
              operation(std::move(operationName)),
              nativeErrno(posixError),
              resourceName(std::move(budget)),
              actualValue(actual),
              maximumValue(maximum),
              destinationMayBeModified(mayModifyDestination) {}

    jint code;
    std::string operation;
    jint nativeErrno;
    std::string resourceName;
    jlong actualValue;
    jlong maximumValue;
    bool destinationMayBeModified;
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
        bool destinationMayBeModified = false
);

void throwFailure(JNIEnv *environment, const NativeFailure &failure);
void throwCurrentException(JNIEnv *environment, const char *operation);

} // namespace taglib_android::internal
