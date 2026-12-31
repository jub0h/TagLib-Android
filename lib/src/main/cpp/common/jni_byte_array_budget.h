#pragma once

#include <jni.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>

#include "common/binary_payload_budget.h"
#include "common/native_failure.h"

namespace taglib_android::internal {

/**
 * Accounts for byte-array payloads materialized by one JNI operation.
 * The individual ceiling and aggregate ceiling are supplied from the
 * session's existing resource limits; this is a transport-side backstop.
 */
class JniByteArrayBudget final {
public:
    JniByteArrayBudget(
            const char *operation,
            uint64_t maxSingleBytes,
            uint64_t maxTotalBytes
    )
            : operation_(operation == nullptr ? "jniByteArray" : operation),
              maxSingleBytes_(maxSingleBytes),
              payloadBudget_(maxTotalBytes) {}

    void reserve(size_t size) {
        reserve(size, maxSingleBytes_, "maxJniByteArrayPayloadBytes");
    }

    void reserve(size_t size, uint64_t maxSingleBytes, const char *singleLimitName) {
        const uint64_t byteCount = static_cast<uint64_t>(size);
        const uint64_t jniMaximum = static_cast<uint64_t>(std::numeric_limits<jsize>::max());
        if (byteCount > jniMaximum) {
            throw NativeFailure(kResourceLimit, operation_,
                    "A binary payload exceeds the JNI byte-array length limit.", 0,
                    "jniByteArrayLength", toDiagnosticValue(byteCount),
                    toDiagnosticValue(jniMaximum));
        }
        uint64_t requestedTotal = 0U;
        const BinaryPayloadBudgetError budgetError =
                payloadBudget_.reserve(size, maxSingleBytes, &requestedTotal);
        if (budgetError == BinaryPayloadBudgetError::SinglePayloadExceeded) {
            throw NativeFailure(kResourceLimit, operation_,
                    "A binary payload exceeds its individual JNI transport budget.", 0,
                    singleLimitName == nullptr ? "maxJniByteArrayPayloadBytes" : singleLimitName,
                    toDiagnosticValue(byteCount), toDiagnosticValue(maxSingleBytes));
        }
        if (budgetError == BinaryPayloadBudgetError::AggregateExceeded) {
            throw NativeFailure(kResourceLimit, operation_,
                    "Binary payloads exceed the aggregate JNI transport budget for this operation.", 0,
                    "maxJniByteArrayBytesPerOperation", toDiagnosticValue(requestedTotal),
                    toDiagnosticValue(payloadBudget_.maxTotalBytes()));
        }
    }

    uint64_t usedBytes() const noexcept { return payloadBudget_.usedBytes(); }

private:
    static jlong toDiagnosticValue(uint64_t value) noexcept {
        return value > static_cast<uint64_t>(std::numeric_limits<jlong>::max())
                ? std::numeric_limits<jlong>::max() : static_cast<jlong>(value);
    }

    std::string operation_;
    uint64_t maxSingleBytes_;
    BinaryPayloadBudget payloadBudget_;
};

inline JniByteArrayBudget *&activeJniByteArrayBudget() noexcept {
    static thread_local JniByteArrayBudget *active = nullptr;
    return active;
}

/** Installs the per-operation JNI binary budget and restores any outer scope. */
class ScopedJniByteArrayBudget final {
public:
    ScopedJniByteArrayBudget(
            const char *operation,
            uint64_t maxSingleBytes,
            uint64_t maxTotalBytes
    )
            : budget_(operation, maxSingleBytes, maxTotalBytes),
              previous_(activeJniByteArrayBudget()) {
        activeJniByteArrayBudget() = &budget_;
    }

    ~ScopedJniByteArrayBudget() {
        activeJniByteArrayBudget() = previous_;
    }

    ScopedJniByteArrayBudget(const ScopedJniByteArrayBudget &) = delete;
    ScopedJniByteArrayBudget &operator=(const ScopedJniByteArrayBudget &) = delete;

    JniByteArrayBudget &budget() noexcept { return budget_; }

private:
    JniByteArrayBudget budget_;
    JniByteArrayBudget *previous_;
};

inline uint64_t combinedJniByteArrayBudget(uint64_t first, uint64_t second) noexcept {
    return second > std::numeric_limits<uint64_t>::max() - first
            ? std::numeric_limits<uint64_t>::max() : first + second;
}

inline jbyteArray newJniByteArray(
        JNIEnv *environment,
        const void *bytes,
        size_t size
) {
    JniByteArrayBudget *budget = activeJniByteArrayBudget();
    if (budget == nullptr) {
        throw NativeFailure(kNativeUnknown, "jniByteArray",
                "A JNI byte array was created outside an operation budget scope.");
    }
    budget->reserve(size);
    if (environment == nullptr || environment->ExceptionCheck()) return nullptr;
    if (size > 0U && bytes == nullptr) {
        throw NativeFailure(kInvalidArgument, "jniByteArray",
                "A non-empty JNI byte array requires a payload address.");
    }
    jbyteArray result = environment->NewByteArray(static_cast<jsize>(size));
    if (result == nullptr) return nullptr;
    if (environment->ExceptionCheck()) {
        environment->DeleteLocalRef(result);
        return nullptr;
    }
    if (size > 0U) {
        environment->SetByteArrayRegion(result, 0, static_cast<jsize>(size),
                static_cast<const jbyte *>(bytes));
        if (environment->ExceptionCheck()) {
            environment->DeleteLocalRef(result);
            return nullptr;
        }
    }
    return result;
}

inline jbyteArray newJniByteArrayWithLimit(
        JNIEnv *environment,
        const void *bytes,
        size_t size,
        uint64_t maxSingleBytes,
        const char *singleLimitName
) {
    JniByteArrayBudget *budget = activeJniByteArrayBudget();
    if (budget == nullptr) {
        throw NativeFailure(kNativeUnknown, "jniByteArray",
                "A JNI byte array was created outside an operation budget scope.");
    }
    budget->reserve(size, maxSingleBytes, singleLimitName);
    if (environment == nullptr || environment->ExceptionCheck()) return nullptr;
    if (size > 0U && bytes == nullptr) {
        throw NativeFailure(kInvalidArgument, "jniByteArray",
                "A non-empty JNI byte array requires a payload address.");
    }
    jbyteArray result = environment->NewByteArray(static_cast<jsize>(size));
    if (result == nullptr) return nullptr;
    if (environment->ExceptionCheck()) {
        environment->DeleteLocalRef(result);
        return nullptr;
    }
    if (size > 0U) {
        environment->SetByteArrayRegion(result, 0, static_cast<jsize>(size),
                static_cast<const jbyte *>(bytes));
        if (environment->ExceptionCheck()) {
            environment->DeleteLocalRef(result);
            return nullptr;
        }
    }
    return result;
}

} // namespace taglib_android::internal
