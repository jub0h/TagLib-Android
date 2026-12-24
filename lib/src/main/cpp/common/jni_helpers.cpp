#include "common/jni_helpers.h"

#include <limits>

#include "common/native_failure.h"

namespace taglib_android::internal {

bool utf8ToUtf16(const std::string &input, std::vector<jchar> *output) {
    output->clear();
    output->reserve(input.size());

    size_t index = 0U;
    while (index < input.size()) {
        const auto first = static_cast<unsigned char>(input[index]);
        uint32_t codePoint = 0U;
        size_t sequenceLength = 0U;

        if (first <= 0x7FU) {
            codePoint = first;
            sequenceLength = 1U;
        } else if ((first & 0xE0U) == 0xC0U) {
            codePoint = first & 0x1FU;
            sequenceLength = 2U;
        } else if ((first & 0xF0U) == 0xE0U) {
            codePoint = first & 0x0FU;
            sequenceLength = 3U;
        } else if ((first & 0xF8U) == 0xF0U) {
            codePoint = first & 0x07U;
            sequenceLength = 4U;
        } else {
            return false;
        }

        if (index + sequenceLength > input.size()) {
            return false;
        }

        for (size_t offset = 1U; offset < sequenceLength; ++offset) {
            const auto continuation =
                    static_cast<unsigned char>(input[index + offset]);
            if ((continuation & 0xC0U) != 0x80U) {
                return false;
            }
            codePoint = (codePoint << 6U) | (continuation & 0x3FU);
        }

        if ((sequenceLength == 2U && codePoint < 0x80U)
                || (sequenceLength == 3U && codePoint < 0x800U)
                || (sequenceLength == 4U && codePoint < 0x10000U)
                || codePoint > 0x10FFFFU
                || (codePoint >= 0xD800U && codePoint <= 0xDFFFU)) {
            return false;
        }

        if (codePoint <= 0xFFFFU) {
            output->push_back(static_cast<jchar>(codePoint));
        } else {
            codePoint -= 0x10000U;
            output->push_back(static_cast<jchar>(
                    0xD800U + (codePoint >> 10U)
            ));
            output->push_back(static_cast<jchar>(
                    0xDC00U + (codePoint & 0x3FFU)
            ));
        }

        index += sequenceLength;
    }

    return true;
}

bool utf16ToUtf8(const jchar *input, jsize length, std::string *output) {
    output->clear();
    output->reserve(static_cast<size_t>(length));

    for (jsize index = 0; index < length; ++index) {
        uint32_t codePoint = input[index];
        if (codePoint == 0U) {
            return false;
        }
        if (codePoint >= 0xD800U && codePoint <= 0xDBFFU) {
            if (index + 1 >= length) {
                return false;
            }
            const uint32_t low = input[++index];
            if (low < 0xDC00U || low > 0xDFFFU) {
                return false;
            }
            codePoint = 0x10000U
                    + ((codePoint - 0xD800U) << 10U)
                    + (low - 0xDC00U);
        } else if (codePoint >= 0xDC00U && codePoint <= 0xDFFFU) {
            return false;
        }

        if (codePoint <= 0x7FU) {
            output->push_back(static_cast<char>(codePoint));
        } else if (codePoint <= 0x7FFU) {
            output->push_back(static_cast<char>(0xC0U | (codePoint >> 6U)));
            output->push_back(static_cast<char>(0x80U | (codePoint & 0x3FU)));
        } else if (codePoint <= 0xFFFFU) {
            output->push_back(static_cast<char>(0xE0U | (codePoint >> 12U)));
            output->push_back(static_cast<char>(0x80U | ((codePoint >> 6U) & 0x3FU)));
            output->push_back(static_cast<char>(0x80U | (codePoint & 0x3FU)));
        } else {
            output->push_back(static_cast<char>(0xF0U | (codePoint >> 18U)));
            output->push_back(static_cast<char>(0x80U | ((codePoint >> 12U) & 0x3FU)));
            output->push_back(static_cast<char>(0x80U | ((codePoint >> 6U) & 0x3FU)));
            output->push_back(static_cast<char>(0x80U | (codePoint & 0x3FU)));
        }
    }

    return true;
}

std::string readJavaString(
        JNIEnv *environment,
        jstring value,
        const char *fieldName,
        const char *operation,
        uint64_t maxTextFieldBytes
) {
    if (value == nullptr) {
        throw NativeFailure(
                kInvalidArgument,
                operation,
                std::string(fieldName) + " must not be null."
        );
    }

    const jsize length = environment->GetStringLength(value);
    if (environment->ExceptionCheck()) {
        throw NativeFailure(kNativeException, operation, "Unable to inspect a Java metadata string.");
    }
    if (static_cast<uint64_t>(length) > maxTextFieldBytes) {
        throw NativeFailure(
                kResourceLimit,
                operation,
                std::string(fieldName) + " exceeds maxTextFieldBytes.",
                0,
                "maxTextFieldBytes",
                static_cast<jlong>(length),
                static_cast<jlong>(maxTextFieldBytes)
        );
    }
    const jchar *characters = environment->GetStringChars(value, nullptr);
    if (characters == nullptr) {
        throw NativeFailure(kNativeException, operation, "Unable to access a Java metadata string.");
    }

    std::string result;
    const bool valid = utf16ToUtf8(characters, length, &result);
    environment->ReleaseStringChars(value, characters);
    if (!valid) {
        throw NativeFailure(
                kInvalidArgument,
                operation,
                std::string(fieldName) + " contains malformed Unicode or a NUL character."
        );
    }
    return result;
}

jstring newUtf8String(JNIEnv *environment, const std::string &value) {
    std::vector<jchar> utf16;
    if (!utf8ToUtf16(value, &utf16)) {
        return nullptr;
    }

    if (utf16.size() > static_cast<size_t>(
            std::numeric_limits<jsize>::max())) {
        return nullptr;
    }

    static const jchar emptyString[] = {0};
    return environment->NewString(
            utf16.empty() ? emptyString : utf16.data(),
            static_cast<jsize>(utf16.size())
    );
}

jobjectArray newStringArray(
        JNIEnv *environment,
        const std::vector<std::string> &values
) {
    if (values.size() > static_cast<size_t>(
            std::numeric_limits<jsize>::max())) {
        throw NativeFailure(
                kResourceLimit,
                "snapshot",
                "The metadata collection exceeds the JNI array limit.",
                0,
                "maxTextFields"
        );
    }

    jclass stringClass = environment->FindClass("java/lang/String");
    if (stringClass == nullptr || environment->ExceptionCheck()) {
        return nullptr;
    }

    jobjectArray array = environment->NewObjectArray(
            static_cast<jsize>(values.size()),
            stringClass,
            nullptr
    );
    environment->DeleteLocalRef(stringClass);

    if (array == nullptr || environment->ExceptionCheck()) {
        return nullptr;
    }

    for (size_t index = 0U; index < values.size(); ++index) {
        jstring value = newUtf8String(environment, values[index]);
        if (value == nullptr || environment->ExceptionCheck()) {
            if (value != nullptr) {
                environment->DeleteLocalRef(value);
            }
            environment->DeleteLocalRef(array);
            return nullptr;
        }

        environment->SetObjectArrayElement(
                array,
                static_cast<jsize>(index),
                value
        );
        environment->DeleteLocalRef(value);

        if (environment->ExceptionCheck()) {
            environment->DeleteLocalRef(array);
            return nullptr;
        }
    }

    return array;
}

} // namespace taglib_android::internal
