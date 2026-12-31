#include "common/jni_helpers.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <mutex>
#include <unordered_map>

#include "common/native_failure.h"

namespace taglib_android::internal {

namespace {

std::mutex cachedClassesMutex;
std::unordered_map<std::string, jclass> cachedClasses;

struct CachedMemberKey final {
    std::string classBinaryName;
    std::string name;
    std::string signature;

    bool operator==(const CachedMemberKey &other) const noexcept {
        return classBinaryName == other.classBinaryName
                && name == other.name
                && signature == other.signature;
    }
};

struct CachedMemberKeyHash final {
    size_t operator()(const CachedMemberKey &key) const noexcept {
        const std::hash<std::string> hash;
        size_t result = hash(key.classBinaryName);
        result ^= hash(key.name) + 0x9E3779B9U + (result << 6U) + (result >> 2U);
        result ^= hash(key.signature) + 0x9E3779B9U + (result << 6U) + (result >> 2U);
        return result;
    }
};

std::unordered_map<CachedMemberKey, jmethodID, CachedMemberKeyHash> cachedMethods;
std::unordered_map<CachedMemberKey, jfieldID, CachedMemberKeyHash> cachedFields;

std::mutex classNameMethodMutex;
jmethodID classGetNameMethod = nullptr;

std::string classBinaryName(JNIEnv *environment, jclass clazz) {
    if (clazz == nullptr) {
        throw NativeFailure(kInvalidArgument, "jniMemberLookup",
                "JNI class reference must not be null.");
    }

    jmethodID getNameMethod = nullptr;
    {
        std::lock_guard<std::mutex> guard(classNameMethodMutex);
        if (classGetNameMethod == nullptr) {
            jclass classClass = environment->GetObjectClass(clazz);
            if (classClass == nullptr || environment->ExceptionCheck()) {
                return {};
            }
            classGetNameMethod = environment->GetMethodID(
                    classClass, "getName", "()Ljava/lang/String;");
            environment->DeleteLocalRef(classClass);
            if (classGetNameMethod == nullptr || environment->ExceptionCheck()) {
                return {};
            }
        }
        getNameMethod = classGetNameMethod;
    }

    jstring javaName = static_cast<jstring>(
            environment->CallObjectMethod(clazz, getNameMethod));
    if (javaName == nullptr || environment->ExceptionCheck()) {
        if (javaName != nullptr) environment->DeleteLocalRef(javaName);
        return {};
    }

    const char *characters = environment->GetStringUTFChars(javaName, nullptr);
    if (characters == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(javaName);
        return {};
    }
    std::string result;
    try {
        result.assign(characters);
    } catch (...) {
        environment->ReleaseStringUTFChars(javaName, characters);
        environment->DeleteLocalRef(javaName);
        throw;
    }
    environment->ReleaseStringUTFChars(javaName, characters);
    environment->DeleteLocalRef(javaName);
    std::replace(result.begin(), result.end(), '.', '/');
    return result;
}

} // namespace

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

jclass findClassCached(JNIEnv *environment, const char *binaryName) {
    if (binaryName == nullptr) {
        throw NativeFailure(kInvalidArgument, "jniClassLookup", "Class name must not be null.");
    }

    const std::string name(binaryName);
    {
        std::lock_guard<std::mutex> guard(cachedClassesMutex);
        const auto cached = cachedClasses.find(name);
        if (cached != cachedClasses.end()) {
            jclass local = static_cast<jclass>(environment->NewLocalRef(cached->second));
            if (local == nullptr || environment->ExceptionCheck()) {
                throw NativeFailure(kNativeException, "jniClassLookup",
                        "Unable to create a local reference to a cached JNI class.");
            }
            return local;
        }
    }

    jclass local = environment->FindClass(binaryName);
    if (local == nullptr || environment->ExceptionCheck()) {
        return nullptr;
    }

    jclass global = static_cast<jclass>(environment->NewGlobalRef(local));
    if (global == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(local);
        return nullptr;
    }

    {
        std::lock_guard<std::mutex> guard(cachedClassesMutex);
        std::pair<std::unordered_map<std::string, jclass>::iterator, bool> entry;
        try {
            entry = cachedClasses.emplace(name, global);
        } catch (...) {
            environment->DeleteGlobalRef(global);
            environment->DeleteLocalRef(local);
            throw;
        }
        const auto [it, inserted] = entry;
        if (!inserted) {
            environment->DeleteGlobalRef(global);
            global = it->second;
        }
        jclass result = static_cast<jclass>(environment->NewLocalRef(global));
        if (result == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(local);
            throw NativeFailure(kNativeException, "jniClassLookup",
                    "Unable to create a local reference to a JNI class.");
        }
        environment->DeleteLocalRef(local);
        return result;
    }
}

jmethodID getMethodIdCached(
        JNIEnv *environment,
        jclass clazz,
        const char *name,
        const char *signature
) {
    if (clazz == nullptr || name == nullptr || signature == nullptr) {
        throw NativeFailure(kInvalidArgument, "jniMethodLookup",
                "JNI method lookup arguments must not be null.");
    }

    const std::string binaryName = classBinaryName(environment, clazz);
    if (binaryName.empty() || environment->ExceptionCheck()) return nullptr;
    const CachedMemberKey key{binaryName, name, signature};

    {
        std::lock_guard<std::mutex> guard(cachedClassesMutex);
        const auto cached = cachedMethods.find(key);
        if (cached != cachedMethods.end()) return cached->second;
    }

    jmethodID id = environment->GetMethodID(clazz, name, signature);
    if (id == nullptr || environment->ExceptionCheck()) return nullptr;

    std::lock_guard<std::mutex> guard(cachedClassesMutex);
    const auto [cached, inserted] = cachedMethods.emplace(key, id);
    (void) inserted;
    return cached->second;
}

jfieldID getFieldIdCached(
        JNIEnv *environment,
        jclass clazz,
        const char *name,
        const char *signature
) {
    if (clazz == nullptr || name == nullptr || signature == nullptr) {
        throw NativeFailure(kInvalidArgument, "jniFieldLookup",
                "JNI field lookup arguments must not be null.");
    }

    const std::string binaryName = classBinaryName(environment, clazz);
    if (binaryName.empty() || environment->ExceptionCheck()) return nullptr;
    const CachedMemberKey key{binaryName, name, signature};

    {
        std::lock_guard<std::mutex> guard(cachedClassesMutex);
        const auto cached = cachedFields.find(key);
        if (cached != cachedFields.end()) return cached->second;
    }

    jfieldID id = environment->GetFieldID(clazz, name, signature);
    if (id == nullptr || environment->ExceptionCheck()) return nullptr;

    std::lock_guard<std::mutex> guard(cachedClassesMutex);
    const auto [cached, inserted] = cachedFields.emplace(key, id);
    (void) inserted;
    return cached->second;
}

void releaseCachedClasses(JNIEnv *environment) {
    std::lock_guard<std::mutex> guard(cachedClassesMutex);
    cachedMethods.clear();
    cachedFields.clear();
    for (const auto &entry : cachedClasses) {
        environment->DeleteGlobalRef(entry.second);
    }
    cachedClasses.clear();
}

ScopedJniLocalFrame::ScopedJniLocalFrame(JNIEnv *environment, jint capacity) noexcept
        : environment_(environment),
          active_(environment != nullptr && capacity > 0
                  && environment->PushLocalFrame(capacity) == JNI_OK) {}

ScopedJniLocalFrame::~ScopedJniLocalFrame() {
    if (active_) {
        environment_->PopLocalFrame(nullptr);
    }
}

bool ScopedJniLocalFrame::isActive() const noexcept {
    return active_;
}

jobject ScopedJniLocalFrame::pop(jobject result) noexcept {
    if (!active_) return result;
    active_ = false;
    return environment_->PopLocalFrame(result);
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

jstring newUtf8StringOrThrow(JNIEnv *environment, const std::string &value) {
    std::vector<jchar> utf16;
    if (!utf8ToUtf16(value, &utf16)) {
        throw NativeFailure(kInvalidFile, "jniString",
                "TagLib returned text that is not valid UTF-8.");
    }

    if (utf16.size() > static_cast<size_t>(
            std::numeric_limits<jsize>::max())) {
        throw NativeFailure(kResourceLimit, "jniString",
                "TagLib returned text that exceeds the JNI string limit.",
                0, "maxTextFieldBytes", static_cast<jlong>(utf16.size()),
                static_cast<jlong>(std::numeric_limits<jsize>::max()));
    }

    static const jchar emptyString[] = {0};
    jstring result = environment->NewString(
            utf16.empty() ? emptyString : utf16.data(),
            static_cast<jsize>(utf16.size())
    );
    if (result == nullptr || environment->ExceptionCheck()) {
        throw NativeFailure(kNativeException, "jniString",
                "Unable to allocate a Java String for TagLib text.");
    }
    return result;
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

    jclass stringClass = findClassCached(environment, "java/lang/String");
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
        ScopedJniLocalFrame itemFrame(environment, 4);
        if (!itemFrame.isActive()) {
            environment->DeleteLocalRef(array);
            return nullptr;
        }
        jstring value = newUtf8StringOrThrow(environment, values[index]);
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
