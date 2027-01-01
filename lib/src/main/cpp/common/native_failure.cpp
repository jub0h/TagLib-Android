#include "common/native_failure.h"

#include <cerrno>
#include <string>

#include "common/checked_fd_io_stream.h"
#include "common/jni_helpers.h"

namespace taglib_android::internal {

jint writeFailureCode(int error) {
    if (error == ENOSPC) return kNoSpace;
    if (error == EACCES || error == EPERM) return kSourcePermissionDenied;
    return kWriteFailed;
}
[[noreturn]] void throwStreamFailure(
        const char *operation,
        const taglib_android::CheckedFdIOStream &stream
) {
    if (stream.resourceLimitExceeded()) {
        const std::string resourceName = stream.resourceLimitName();
        throw NativeFailure(
                kResourceLimit,
                operation,
                "The audio source exceeded the session stream budget: "
                        + (resourceName.empty()
                                ? std::string("unknown")
                                : resourceName)
                        + ".",
                EFBIG,
                resourceName,
                stream.resourceLimitActualValue(),
                stream.resourceLimitMaximumValue()
        );
    }

    const int error = stream.errorNumber();
    const NativeFailureStage ioStage = std::string(operation) == "validateSavedCopy"
            ? NativeFailureStage::Reopen : NativeFailureStage::StreamIo;
    if (std::string(operation) == "save") {
        throw NativeFailure(
                writeFailureCode(error),
                operation,
                "The saved Working Copy could not be written completely.",
                error, {}, -1, -1, false, ioStage
        );
    }
    if (error == EACCES || error == EPERM) {
        throw NativeFailure(
                kSourcePermissionDenied,
                operation,
                "Access to the audio source was denied.",
                error, {}, -1, -1, false, ioStage
        );
    }
    if (error == ENOMEM) {
        throw NativeFailure(
                kResourceLimit,
                operation,
                "A native stream allocation could not be satisfied.",
                error,
                "nativeAllocation"
        );
    }
    if (error == EINVAL || error == EOVERFLOW) {
        throw NativeFailure(
                kParserIncomplete,
                operation,
                "The parser requested an invalid or out-of-range source position.",
                error, {}, -1, -1, false, ioStage
        );
    }

    throw NativeFailure(
            kReadFailed,
            operation,
            "The audio source could not be read.",
            error, {}, -1, -1, false, ioStage
    );
}
void throwNativeException(
        JNIEnv *environment,
        jint code,
        const std::string &operation,
        const std::string &message,
        jint nativeErrno,
        const std::string &resourceName,
        jlong actualValue,
        jlong maximumValue,
        bool destinationMayBeModified,
        jint failureStage,
        jlong bytesWritten
) {
    if (environment == nullptr || environment->ExceptionCheck()) {
        return;
    }
    const jint effectiveFailureStage = code == kResourceLimit
            ? static_cast<jint>(NativeFailureStage::ResourceLimit)
            : failureStage;
    const jlong effectiveBytesWritten = bytesWritten;

    jclass exceptionClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeTagLibException"
    );
    if (exceptionClass == nullptr || environment->ExceptionCheck()) {
        return;
    }

    jmethodID constructor = getMethodIdCached(environment,
            exceptionClass,
            "<init>",
            "(ILjava/lang/String;Ljava/lang/String;ILjava/lang/String;JJZIJ)V"
    );
    if (constructor == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(exceptionClass);
        return;
    }

    jstring operationString = nullptr;
    jstring messageString = nullptr;
    jstring resourceString = nullptr;
    try {
        operationString = newUtf8StringOrThrow(environment, operation);
        messageString = newUtf8StringOrThrow(environment, message);
        resourceString = resourceName.empty()
                ? nullptr
                : newUtf8StringOrThrow(environment, resourceName);
    } catch (...) {
        if (operationString != nullptr) environment->DeleteLocalRef(operationString);
        if (messageString != nullptr) environment->DeleteLocalRef(messageString);
        if (resourceString != nullptr) environment->DeleteLocalRef(resourceString);
        environment->DeleteLocalRef(exceptionClass);
        if (!environment->ExceptionCheck()) {
            jclass oomClass = findClassCached(environment, "java/lang/OutOfMemoryError");
            if (oomClass != nullptr) {
                environment->ThrowNew(oomClass, "Unable to allocate a JNI error.");
                environment->DeleteLocalRef(oomClass);
            }
        }
        return;
    }

    if (environment->ExceptionCheck()
            || operationString == nullptr
            || messageString == nullptr
            || (!resourceName.empty() && resourceString == nullptr)) {
        if (operationString != nullptr) {
            environment->DeleteLocalRef(operationString);
        }
        if (messageString != nullptr) {
            environment->DeleteLocalRef(messageString);
        }
        if (resourceString != nullptr) {
            environment->DeleteLocalRef(resourceString);
        }
        environment->DeleteLocalRef(exceptionClass);
        if (!environment->ExceptionCheck()) {
            jclass oomClass = findClassCached(environment, "java/lang/OutOfMemoryError");
            if (oomClass != nullptr) {
                environment->ThrowNew(oomClass, "Unable to allocate a JNI error.");
                environment->DeleteLocalRef(oomClass);
            }
        }
        return;
    }

    jobject exception = environment->NewObject(
            exceptionClass,
            constructor,
            code,
            operationString,
            messageString,
            nativeErrno,
            resourceString,
            actualValue,
            maximumValue,
            static_cast<jboolean>(destinationMayBeModified),
            effectiveFailureStage,
            effectiveBytesWritten
    );

    if (!environment->ExceptionCheck() && exception != nullptr) {
        environment->Throw(static_cast<jthrowable>(exception));
    }

    if (exception != nullptr) {
        environment->DeleteLocalRef(exception);
    }
    environment->DeleteLocalRef(operationString);
    environment->DeleteLocalRef(messageString);
    if (resourceString != nullptr) {
        environment->DeleteLocalRef(resourceString);
    }
    environment->DeleteLocalRef(exceptionClass);
}

void throwFailure(JNIEnv *environment, const NativeFailure &failure) {
    throwNativeException(
            environment,
            failure.code,
            failure.operation,
            failure.what(),
            failure.nativeErrno,
            failure.resourceName,
            failure.actualValue,
            failure.maximumValue,
            failure.destinationMayBeModified,
            static_cast<jint>(failure.failureStage),
            failure.bytesWritten
    );
}

void throwCurrentException(JNIEnv *environment, const char *operation) {
    try {
        throw;
    } catch (const NativeFailure &failure) {
        throwFailure(environment, failure);
    } catch (const std::bad_alloc &) {
        if (!environment->ExceptionCheck()) {
            jclass errorClass = findClassCached(environment, "java/lang/OutOfMemoryError");
            if (errorClass != nullptr) {
                environment->ThrowNew(errorClass, "Native allocation failed.");
                environment->DeleteLocalRef(errorClass);
            }
        }
    } catch (const std::exception &failure) {
        throwNativeException(
                environment,
                kNativeException,
                operation,
                failure.what()
        );
    } catch (...) {
        throwNativeException(
                environment,
                kNativeUnknown,
                operation,
                "An unknown native error occurred."
        );
    }
}

} // namespace taglib_android::internal
