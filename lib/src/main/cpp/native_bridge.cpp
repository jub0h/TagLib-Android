#include <jni.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <limits>
#include <memory>
#include <map>
#include <mutex>
#include <stdexcept>
#include <string>
#include <sys/file.h>
#include <sys/stat.h>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include <unistd.h>

#include "taglib.h"
#include "tfile.h"
#include "tag.h"
#include "tagunion.h"
#include "audioproperties.h"
#include "tpropertymap.h"
#include "tstring.h"
#include "tvariant.h"
#include "tbytevector.h"
#include "tbytevectorlist.h"
#include "mpeg/id3v1/id3v1tag.h"
#include "mpeg/id3v1/id3v1genres.h"
#include "mpeg/id3v2/id3v2tag.h"
#include "mpeg/id3v2/id3v2header.h"
#include "mpeg/id3v2/id3v2extendedheader.h"
#include "mpeg/id3v2/id3v2frame.h"
#include "mpeg/id3v2/id3v2framefactory.h"
#include "ape/apetag.h"
#include "ogg/xiphcomment.h"
#include "ogg/oggfile.h"
#include "mp4/mp4tag.h"
#include "asf/asftag.h"
#include "riff/wav/infotag.h"

#include "mpeg/mpegfile.h"
#include "mpeg/xingheader.h"
#include "flac/flacfile.h"
#include "flac/flacpicture.h"
#include "flac/flacunknownmetadatablock.h"
#include "ogg/opus/opusfile.h"
#include "ogg/opus/opusproperties.h"
#include "ogg/vorbis/vorbisfile.h"
#include "ogg/flac/oggflacfile.h"
#include "mp4/mp4file.h"
#include "ape/apefile.h"
#include "asf/asffile.h"
#include "riff/wav/wavfile.h"
#include "riff/aiff/aifffile.h"
#include "dsf/dsffile.h"
#include "mpc/mpcfile.h"
#include "ogg/speex/speexfile.h"
#include "ogg/speex/speexproperties.h"
#include "shorten/shortenfile.h"
#include "trueaudio/trueaudiofile.h"
#include "wavpack/wavpackfile.h"

#include "checked_fd_io_stream.h"
#include "taglib_android_compression_budget.h"
#include "taglib_android_container_budget.h"

namespace {

constexpr jint kInvalidArgument = 1;
constexpr jint kSourceOpenFailed = 2;
constexpr jint kSourcePermissionDenied = 3;
constexpr jint kUnsupportedFormat = 4;
constexpr jint kInvalidFile = 5;
constexpr jint kReadFailed = 6;
constexpr jint kReadOnly = 7;
constexpr jint kSessionClosed = 11;
constexpr jint kNativeException = 12;
constexpr jint kNativeUnknown = 13;
constexpr jint kResourceLimit = 14;
constexpr jint kSourceChanged = 15;
constexpr jint kParserIncomplete = 16;
constexpr jint kCleanupFailed = 17;
constexpr jint kWriteFailed = 8;
constexpr jint kNoSpace = 9;
constexpr jint kSaveRejected = 10;

jint writeFailureCode(int error) {
    if (error == ENOSPC) return kNoSpace;
    if (error == EACCES || error == EPERM) return kSourcePermissionDenied;
    return kWriteFailed;
}

class ScopedFd final {
public:
    explicit ScopedFd(int descriptor) noexcept : descriptor_(descriptor) {}
    ~ScopedFd() {
        if (descriptor_ >= 0) {
            (void) ::close(descriptor_);
        }
    }

    ScopedFd(const ScopedFd &) = delete;
    ScopedFd &operator=(const ScopedFd &) = delete;

    ScopedFd(ScopedFd &&other) noexcept
            : descriptor_(other.release()) {}

    ScopedFd &operator=(ScopedFd &&other) noexcept {
        if (this != &other) {
            if (descriptor_ >= 0) (void) ::close(descriptor_);
            descriptor_ = other.release();
        }
        return *this;
    }

    int get() const noexcept {
        return descriptor_;
    }

    int release() noexcept {
        const int descriptor = descriptor_;
        descriptor_ = -1;
        return descriptor;
    }

private:
    int descriptor_;
};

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
    if (std::string(operation) == "save") {
        throw NativeFailure(
                writeFailureCode(error),
                operation,
                "The saved Working Copy could not be written completely.",
                error
        );
    }
    if (error == EACCES || error == EPERM) {
        throw NativeFailure(
                kSourcePermissionDenied,
                operation,
                "Access to the audio source was denied.",
                error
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
                error
        );
    }

    throw NativeFailure(
            kReadFailed,
            operation,
            "The audio source could not be read.",
            error
    );
}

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
) {
    if (environment == nullptr || environment->ExceptionCheck()) {
        return;
    }

    jclass exceptionClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeTagLibException"
    );
    if (exceptionClass == nullptr || environment->ExceptionCheck()) {
        return;
    }

    jmethodID constructor = environment->GetMethodID(
            exceptionClass,
            "<init>",
            "(ILjava/lang/String;Ljava/lang/String;ILjava/lang/String;JJZ)V"
    );
    if (constructor == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(exceptionClass);
        return;
    }

    jstring operationString = newUtf8String(environment, operation);
    jstring messageString = newUtf8String(environment, message);
    jstring resourceString = resourceName.empty()
            ? nullptr
            : newUtf8String(environment, resourceName);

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
            jclass oomClass = environment->FindClass("java/lang/OutOfMemoryError");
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
            static_cast<jboolean>(destinationMayBeModified)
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
            failure.destinationMayBeModified
    );
}

void throwCurrentException(JNIEnv *environment, const char *operation) {
    try {
        throw;
    } catch (const NativeFailure &failure) {
        throwFailure(environment, failure);
    } catch (const std::bad_alloc &) {
        if (!environment->ExceptionCheck()) {
            jclass errorClass = environment->FindClass("java/lang/OutOfMemoryError");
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

jobject newNativeComplexValue(JNIEnv *environment, const TagLib::Variant &value) {
    jclass dtoClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeComplexValue");
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
    jmethodID constructor = environment->GetMethodID(dtoClass, "<init>",
            "(IZJDLjava/lang/String;[Ljava/lang/String;[B[[B"
            "[Lio/github/jub0h/taglib/android/internal/NativeComplexValue;"
            "[Ljava/lang/String;[Lio/github/jub0h/taglib/android/internal/NativeComplexValue;)V");
    if (constructor == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    jint type = static_cast<jint>(value.type());
    jboolean booleanValue = JNI_FALSE;
    jlong integerValue = 0;
    jdouble decimalValue = 0.0;
    jstring stringValue = nullptr;
    jobjectArray stringValues = nullptr;
    jbyteArray bytesValue = nullptr;
    jobjectArray bytesValues = nullptr;
    jobjectArray listValues = nullptr;
    jobjectArray mapKeys = nullptr;
    jobjectArray mapValues = nullptr;

    switch (value.type()) {
        case TagLib::Variant::Void:
            break;
        case TagLib::Variant::Bool:
            booleanValue = value.toBool() ? JNI_TRUE : JNI_FALSE;
            break;
        case TagLib::Variant::Int:
            integerValue = static_cast<jlong>(value.toInt());
            break;
        case TagLib::Variant::UInt:
            integerValue = static_cast<jlong>(value.toUInt());
            break;
        case TagLib::Variant::LongLong:
            integerValue = static_cast<jlong>(value.toLongLong());
            break;
        case TagLib::Variant::ULongLong: {
            const unsigned long long nativeValue = value.toULongLong();
            static_assert(sizeof(integerValue) == sizeof(nativeValue),
                    "JNI and TagLib unsigned long long widths must match.");
            std::memcpy(&integerValue, &nativeValue, sizeof(integerValue));
            break;
        }
        case TagLib::Variant::Double:
            decimalValue = static_cast<jdouble>(value.toDouble());
            break;
        case TagLib::Variant::String: {
            const std::string utf8 = value.toString().to8Bit(true);
            stringValue = newUtf8String(environment, utf8);
            break;
        }
        case TagLib::Variant::StringList: {
            std::vector<std::string> values;
            const TagLib::StringList list = value.toStringList();
            values.reserve(static_cast<size_t>(list.size()));
            for (const TagLib::String &item : list) values.push_back(item.to8Bit(true));
            stringValues = newStringArray(environment, values);
            break;
        }
        case TagLib::Variant::ByteVector: {
            const TagLib::ByteVector bytes = value.toByteVector();
            if (bytes.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
                environment->DeleteLocalRef(dtoClass);
                throw NativeFailure(kResourceLimit, "complexProperties",
                        "A complex-property binary value exceeds the JNI array limit.");
            }
            bytesValue = environment->NewByteArray(static_cast<jsize>(bytes.size()));
            if (bytesValue != nullptr && bytes.size() > 0U) {
                environment->SetByteArrayRegion(bytesValue, 0, static_cast<jsize>(bytes.size()),
                        reinterpret_cast<const jbyte *>(bytes.data()));
            }
            break;
        }
        case TagLib::Variant::ByteVectorList: {
            const TagLib::ByteVectorList list = value.toByteVectorList();
            jclass byteArrayClass = environment->FindClass("[B");
            if (byteArrayClass == nullptr || environment->ExceptionCheck()) break;
            bytesValues = environment->NewObjectArray(static_cast<jsize>(list.size()), byteArrayClass, nullptr);
            environment->DeleteLocalRef(byteArrayClass);
            if (bytesValues == nullptr || environment->ExceptionCheck()) break;
            jsize index = 0;
            for (const TagLib::ByteVector &bytes : list) {
                if (bytes.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
                    environment->DeleteLocalRef(bytesValues);
                    environment->DeleteLocalRef(dtoClass);
                    throw NativeFailure(kResourceLimit, "complexProperties",
                            "A complex-property binary list item exceeds the JNI array limit.");
                }
                jbyteArray item = environment->NewByteArray(static_cast<jsize>(bytes.size()));
                if (item == nullptr || environment->ExceptionCheck()) break;
                if (bytes.size() > 0U) {
                    environment->SetByteArrayRegion(item, 0, static_cast<jsize>(bytes.size()),
                            reinterpret_cast<const jbyte *>(bytes.data()));
                }
                environment->SetObjectArrayElement(bytesValues, index++, item);
                environment->DeleteLocalRef(item);
                if (environment->ExceptionCheck()) break;
            }
            break;
        }
        case TagLib::Variant::VariantList: {
            const TagLib::VariantList list = value.toList();
            jclass valueClass = environment->FindClass(
                    "io/github/jub0h/taglib/android/internal/NativeComplexValue");
            if (valueClass == nullptr || environment->ExceptionCheck()) break;
            listValues = environment->NewObjectArray(static_cast<jsize>(list.size()), valueClass, nullptr);
            environment->DeleteLocalRef(valueClass);
            if (listValues == nullptr || environment->ExceptionCheck()) break;
            jsize index = 0;
            for (const TagLib::Variant &item : list) {
                jobject nativeItem = newNativeComplexValue(environment, item);
                if (nativeItem == nullptr || environment->ExceptionCheck()) break;
                environment->SetObjectArrayElement(listValues, index++, nativeItem);
                environment->DeleteLocalRef(nativeItem);
                if (environment->ExceptionCheck()) break;
            }
            break;
        }
        case TagLib::Variant::VariantMap: {
            const TagLib::VariantMap map = value.toMap();
            std::vector<std::string> keys;
            keys.reserve(static_cast<size_t>(map.size()));
            for (auto iterator = map.cbegin(); iterator != map.cend(); ++iterator) {
                keys.push_back(iterator->first.to8Bit(true));
            }
            mapKeys = newStringArray(environment, keys);
            jclass valueClass = environment->FindClass(
                    "io/github/jub0h/taglib/android/internal/NativeComplexValue");
            if (valueClass == nullptr || environment->ExceptionCheck()) break;
            mapValues = environment->NewObjectArray(static_cast<jsize>(map.size()), valueClass, nullptr);
            environment->DeleteLocalRef(valueClass);
            if (mapValues == nullptr || environment->ExceptionCheck()) break;
            jsize index = 0;
            for (auto iterator = map.cbegin(); iterator != map.cend(); ++iterator) {
                jobject nativeItem = newNativeComplexValue(environment, iterator->second);
                if (nativeItem == nullptr || environment->ExceptionCheck()) break;
                environment->SetObjectArrayElement(mapValues, index++, nativeItem);
                environment->DeleteLocalRef(nativeItem);
                if (environment->ExceptionCheck()) break;
            }
            break;
        }
        default:
            environment->DeleteLocalRef(dtoClass);
            throw NativeFailure(kInvalidArgument, "complexProperties",
                    "TagLib returned an unknown complex-property Variant type.");
    }

    if (environment->ExceptionCheck()) {
        if (stringValue != nullptr) environment->DeleteLocalRef(stringValue);
        if (stringValues != nullptr) environment->DeleteLocalRef(stringValues);
        if (bytesValue != nullptr) environment->DeleteLocalRef(bytesValue);
        if (bytesValues != nullptr) environment->DeleteLocalRef(bytesValues);
        if (listValues != nullptr) environment->DeleteLocalRef(listValues);
        if (mapKeys != nullptr) environment->DeleteLocalRef(mapKeys);
        if (mapValues != nullptr) environment->DeleteLocalRef(mapValues);
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    jobject result = environment->NewObject(dtoClass, constructor, type, booleanValue,
            integerValue, decimalValue, stringValue, stringValues, bytesValue,
            bytesValues, listValues, mapKeys, mapValues);
    if (stringValue != nullptr) environment->DeleteLocalRef(stringValue);
    if (stringValues != nullptr) environment->DeleteLocalRef(stringValues);
    if (bytesValue != nullptr) environment->DeleteLocalRef(bytesValue);
    if (bytesValues != nullptr) environment->DeleteLocalRef(bytesValues);
    if (listValues != nullptr) environment->DeleteLocalRef(listValues);
    if (mapKeys != nullptr) environment->DeleteLocalRef(mapKeys);
    if (mapValues != nullptr) environment->DeleteLocalRef(mapValues);
    environment->DeleteLocalRef(dtoClass);
    return result;
}

jobject newNativeComplexProperty(JNIEnv *environment, const TagLib::VariantMap &property) {
    std::vector<std::string> keys;
    keys.reserve(static_cast<size_t>(property.size()));
    for (auto iterator = property.cbegin(); iterator != property.cend(); ++iterator) {
        keys.push_back(iterator->first.to8Bit(true));
    }
    jobjectArray keyArray = newStringArray(environment, keys);
    jclass valueClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeComplexValue");
    if (keyArray == nullptr || valueClass == nullptr || environment->ExceptionCheck()) {
        if (keyArray != nullptr) environment->DeleteLocalRef(keyArray);
        if (valueClass != nullptr) environment->DeleteLocalRef(valueClass);
        return nullptr;
    }
    jobjectArray valueArray = environment->NewObjectArray(
            static_cast<jsize>(property.size()), valueClass, nullptr);
    environment->DeleteLocalRef(valueClass);
    if (valueArray == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(keyArray);
        return nullptr;
    }
    jsize index = 0;
    for (auto iterator = property.cbegin(); iterator != property.cend(); ++iterator) {
        jobject value = newNativeComplexValue(environment, iterator->second);
        if (value == nullptr || environment->ExceptionCheck()) {
            if (value != nullptr) environment->DeleteLocalRef(value);
            environment->DeleteLocalRef(keyArray);
            environment->DeleteLocalRef(valueArray);
            return nullptr;
        }
        environment->SetObjectArrayElement(valueArray, index++, value);
        environment->DeleteLocalRef(value);
        if (environment->ExceptionCheck()) {
            environment->DeleteLocalRef(keyArray);
            environment->DeleteLocalRef(valueArray);
            return nullptr;
        }
    }
    jclass dtoClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeComplexProperty");
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(keyArray);
        environment->DeleteLocalRef(valueArray);
        return nullptr;
    }
    jmethodID constructor = environment->GetMethodID(dtoClass, "<init>",
            "([Ljava/lang/String;[Lio/github/jub0h/taglib/android/internal/NativeComplexValue;)V");
    jobject result = constructor == nullptr || environment->ExceptionCheck()
            ? nullptr : environment->NewObject(dtoClass, constructor, keyArray, valueArray);
    environment->DeleteLocalRef(dtoClass);
    environment->DeleteLocalRef(keyArray);
    environment->DeleteLocalRef(valueArray);
    return result;
}

jobjectArray newNativeComplexProperties(
        JNIEnv *environment,
        const TagLib::List<TagLib::VariantMap> &properties
) {
    jclass dtoClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeComplexProperty");
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
    jobjectArray result = environment->NewObjectArray(static_cast<jsize>(properties.size()),
            dtoClass, nullptr);
    environment->DeleteLocalRef(dtoClass);
    if (result == nullptr || environment->ExceptionCheck()) return nullptr;
    jsize index = 0;
    for (const TagLib::VariantMap &property : properties) {
        jobject item = newNativeComplexProperty(environment, property);
        if (item == nullptr || environment->ExceptionCheck()) {
            if (item != nullptr) environment->DeleteLocalRef(item);
            environment->DeleteLocalRef(result);
            return nullptr;
        }
        environment->SetObjectArrayElement(result, index++, item);
        environment->DeleteLocalRef(item);
        if (environment->ExceptionCheck()) {
            environment->DeleteLocalRef(result);
            return nullptr;
        }
    }
    return result;
}

jobjectArray newStringMatrix(
        JNIEnv *environment,
        const std::vector<std::vector<std::string>> &rows
) {
    jclass stringArrayClass = environment->FindClass("[Ljava/lang/String;");
    if (stringArrayClass == nullptr || environment->ExceptionCheck()) {
        return nullptr;
    }

    jobjectArray matrix = environment->NewObjectArray(
            static_cast<jsize>(rows.size()),
            stringArrayClass,
            nullptr
    );
    environment->DeleteLocalRef(stringArrayClass);

    if (matrix == nullptr || environment->ExceptionCheck()) {
        return nullptr;
    }

    for (size_t index = 0U; index < rows.size(); ++index) {
        jobjectArray row = newStringArray(environment, rows[index]);
        if (row == nullptr || environment->ExceptionCheck()) {
            if (row != nullptr) {
                environment->DeleteLocalRef(row);
            }
            environment->DeleteLocalRef(matrix);
            return nullptr;
        }

        environment->SetObjectArrayElement(
                matrix,
                static_cast<jsize>(index),
                row
        );
        environment->DeleteLocalRef(row);

        if (environment->ExceptionCheck()) {
            environment->DeleteLocalRef(matrix);
            return nullptr;
        }
    }

    return matrix;
}

enum class Format {
    MPEG,
    FLAC,
    OGG_OPUS,
    OGG_VORBIS,
    OGG_FLAC,
    MP4,
    APE,
    ASF,
    WAV,
    AIFF,
    DSF,
    MPC,
    OGG_SPEEX,
    SHORTEN,
    TRUEAUDIO,
    WAVPACK
};

struct FormatDescription {
    Format format;
    const char *name;
    const char *mimeType;
};

FormatDescription describeFormat(Format format) {
    switch (format) {
        case Format::MPEG: return {format, "MPEG", "audio/mpeg"};
        case Format::FLAC: return {format, "FLAC", "audio/flac"};
        case Format::OGG_OPUS: return {format, "OGG_OPUS", "audio/ogg"};
        case Format::OGG_VORBIS: return {format, "OGG_VORBIS", "audio/ogg"};
        case Format::OGG_FLAC: return {format, "OGG_FLAC", "audio/ogg"};
        case Format::MP4: return {format, "MP4", "audio/mp4"};
        case Format::APE: return {format, "APE", "audio/x-ape"};
        case Format::ASF: return {format, "ASF", "audio/x-ms-wma"};
        case Format::WAV: return {format, "WAV", "audio/wav"};
        case Format::AIFF: return {format, "AIFF", "audio/aiff"};
        case Format::DSF: return {format, "DSF", "audio/x-dsf"};
        case Format::MPC: return {format, "MPC", "audio/x-musepack"};
        case Format::OGG_SPEEX: return {format, "OGG_SPEEX", "audio/speex"};
        case Format::SHORTEN: return {format, "SHORTEN", "audio/x-shorten"};
        case Format::TRUEAUDIO: return {format, "TRUEAUDIO", "audio/x-tta"};
        case Format::WAVPACK: return {format, "WAVPACK", "audio/x-wavpack"};
    }
    throw NativeFailure(kNativeUnknown, "format", "Unknown native format.");
}

struct NativeSnapshot {
    std::vector<std::string> keys;
    std::vector<std::vector<std::string>> values;
    std::vector<std::string> unsupported;
};

struct NativeTagFamilyRecord {
    std::string typeName;
    NativeSnapshot metadata;
    std::vector<std::string> complexPropertyKeys;
    bool presentInSource = false;
};

struct NativeXiphCommentInfo {
    std::string vendorId;
    uint64_t fieldCount = 0U;
};

struct NativeFlacMetadataInfo {
    bool hasID3v1Tag = false;
    bool hasID3v2Tag = false;
    bool hasXiphComment = false;
    bool hasIXMLData = false;
    bool hasBEXTData = false;
};

struct NativeFlacAudioProperties {
    int bitsPerSample = 0;
    uint64_t sampleFrames = 0U;
    TagLib::ByteVector signature;
};

struct NativeVorbisAudioProperties {
    int vorbisVersion = 0;
    int bitrateMaximum = 0;
    int bitrateNominal = 0;
    int bitrateMinimum = 0;
};

struct NativeOpusAudioProperties {
    int opusVersion = 0;
    int inputSampleRate = 0;
    int outputGain = 0;
};

struct NativeSpeexAudioProperties {
    int speexVersion = 0;
    int bitrateNominal = 0;
};

struct NativeOggPageRecord {
    uint64_t fileOffset = 0U;
    uint32_t pageSizeBytes = 0U;
    uint32_t headerSizeBytes = 0U;
    uint32_t dataSizeBytes = 0U;
    uint32_t streamSerialNumber = 0U;
    uint32_t pageSequenceNumber = 0U;
    int64_t absoluteGranularPosition = -1;
    bool firstPacketContinued = false;
    bool lastPacketCompleted = false;
    bool firstPageOfStream = false;
    bool lastPageOfStream = false;
    std::vector<int> packetFragmentSizes;
};

struct NativeOggStreamRecord {
    uint32_t serialNumber = 0U;
    uint32_t pageCount = 0U;
    uint32_t firstPageSequenceNumber = 0U;
    uint32_t lastPageSequenceNumber = 0U;
    int64_t firstGranulePosition = -1;
    int64_t lastGranulePosition = -1;
    bool hasBeginningOfStream = false;
    bool hasEndOfStream = false;
};

class NativeSession;
void validateComplexPropertiesSnapshot(
        const TagLib::List<TagLib::VariantMap> &values,
        const NativeSession &session,
        const char *operation
);

struct NativeWriteSnapshot {
    std::vector<std::string> keys;
    std::vector<std::vector<std::string>> values;
};

struct NativeId3v2FrameRecord {
    jint index = 0;
    std::string frameId;
    jint dataSizeBytes = 0;
    jint headerSizeBytes = 0;
    bool readOnly = false;
    bool tagAlterPreservation = false;
    bool fileAlterPreservation = false;
    bool groupingIdentity = false;
    bool compression = false;
    bool encryption = false;
    bool unsynchronisation = false;
    bool dataLengthIndicator = false;
    TagLib::ByteVector frameData;
};

struct NativeId3v2Info {
    jint majorVersion = 0;
    jint revisionNumber = 0;
    bool unsynchronisation = false;
    bool hasExtendedHeader = false;
    jint extendedHeaderSizeBytes = -1;
    bool experimentalIndicator = false;
    bool footerPresent = false;
    jlong tagSizeBytes = 0;
    jlong completeTagSizeBytes = 0;
    jlong paddingBytes = -1;
    std::vector<std::string> frameIdsInOrder;
};

struct NativeArtworkRecord {
    TagLib::ByteVector data;
    uint64_t sizeBytes = 0U;
    std::string mimeType;
    std::string description;
    std::string pictureType;
    int width = 0;
    int height = 0;
    int colorDepth = 0;
    int numberOfColors = 0;
};

void registerResourceMutexAlias(
        const struct stat &status,
        const std::shared_ptr<std::mutex> &resourceMutex
);

std::unique_ptr<TagLib::File> createParser(
        taglib_android::CheckedFdIOStream *stream,
        Format *detectedFormat
);

class NativeSession final {
public:
    NativeSession(
            ScopedFd sourceDescriptor,
            std::unique_ptr<taglib_android::CheckedFdIOStream> stream,
            std::unique_ptr<TagLib::File> file,
            Format format,
            const struct stat &initialStatus,
            jlong maxMetadataBytes,
            jint maxTextFieldBytes,
            jint maxTextFields,
            jlong maxArtworkBytes,
            jint maxArtworkCount,
            jlong maxTotalArtworkBytes,
            jint maxArtworkMimeBytes,
            jint maxArtworkDescriptionBytes,
            taglib_android::ContainerBudgetState containerBudget,
            taglib_android::CompressionBudgetState compressionBudget,
            taglib_android::ScanBudgetLimits scanLimits,
            size_t maxSingleReadBytes
    )
            : sourceDescriptor_(std::move(sourceDescriptor)),
              stream_(std::move(stream)),
              file_(std::move(file)),
              format_(format),
              initialStatus_(initialStatus),
              maxMetadataBytes_(static_cast<uint64_t>(maxMetadataBytes)),
              maxTextFieldBytes_(static_cast<uint64_t>(maxTextFieldBytes)),
              maxTextFields_(static_cast<uint64_t>(maxTextFields)),
              maxArtworkBytes_(static_cast<uint64_t>(maxArtworkBytes)),
              maxArtworkCount_(static_cast<uint64_t>(maxArtworkCount)),
              maxTotalArtworkBytes_(static_cast<uint64_t>(maxTotalArtworkBytes)),
              maxArtworkMimeBytes_(static_cast<uint64_t>(maxArtworkMimeBytes)),
              maxArtworkDescriptionBytes_(static_cast<uint64_t>(maxArtworkDescriptionBytes)),
              containerBudget_(std::move(containerBudget)),
              compressionBudget_(std::move(compressionBudget)),
              scanLimits_(scanLimits),
              maxSingleReadBytes_(maxSingleReadBytes),
              saved_(false),
              streamBytesReadBase_(0U),
              streamReadCallsBase_(0U),
              streamSeekCallsBase_(0U),
              artworkCount_(0U),
              artworkBytesTransferred_(0U),
              contentPublished_(false),
              contentPublicationStatus_{},
              writeFailed_(false),
              closed_(false) {
        sourcePresentTagTypes_ = detectPresentTagTypes();
    }

    ~NativeSession() {
        closeResources();
    }

    std::mutex &mutex() {
        return mutex_;
    }

    const struct stat &sourceIdentity() const {
        return initialStatus_;
    }

    void ensureOpen(const char *operation) const {
        if (closed_ || sourceDescriptor_.get() < 0 || file_ == nullptr || stream_ == nullptr) {
            throw NativeFailure(
                    kSessionClosed,
                    operation,
                    "The native audio session is closed."
            );
        }
        if (writeFailed_) {
            throw NativeFailure(
                    kWriteFailed,
                    operation,
                    "The Working Copy is no longer trusted after a previous write failure; close this session."
            );
        }
    }

    void verifyStream(const char *operation) {
        verifyBudgetState(operation);
        if (stream_->hasError()) {
            throwStreamFailure(operation, *stream_);
        }

        verifySourceUnchanged(operation);
    }

    void verifySourceUnchanged(const char *operation) {
        struct stat currentStatus {};
        if (sourceDescriptor_.get() < 0
                || ::fstat(sourceDescriptor_.get(), &currentStatus) != 0) {
            throw NativeFailure(
                    kReadFailed,
                    operation,
                    "Unable to verify the audio source.",
                    errno
            );
        }

        if (currentStatus.st_dev != initialStatus_.st_dev
                || currentStatus.st_ino != initialStatus_.st_ino
                || currentStatus.st_size != initialStatus_.st_size
                || currentStatus.st_mtime != initialStatus_.st_mtime
                || currentStatus.st_ctime != initialStatus_.st_ctime
                || currentStatus.st_mtim.tv_nsec != initialStatus_.st_mtim.tv_nsec
                || currentStatus.st_ctim.tv_nsec != initialStatus_.st_ctim.tv_nsec) {
            throw NativeFailure(
                    kSourceChanged,
                    operation,
                    "The audio source changed while it was being parsed."
            );
        }
    }

    void verifyBudgetState(const char *operation) const {
        if (containerBudget_.resourceLimitExceeded) {
            throw NativeFailure(kResourceLimit, operation, containerBudget_.detail, 0,
                    containerBudget_.resourceName, containerBudget_.actualValue,
                    containerBudget_.maximumValue);
        }
        if (compressionBudget_.failure == taglib_android::CompressionFailure::ResourceLimit) {
            throw NativeFailure(kResourceLimit, operation, compressionBudget_.detail, 0,
                    compressionBudget_.resourceName, compressionBudget_.actualValue,
                    compressionBudget_.maximumValue);
        }
        if (compressionBudget_.failure == taglib_android::CompressionFailure::InvalidData) {
            throw NativeFailure(kParserIncomplete, operation, compressionBudget_.detail);
        }
    }

    taglib_android::ContainerBudgetState &containerBudgetState() { return containerBudget_; }
    taglib_android::CompressionBudgetState &compressionBudgetState() { return compressionBudget_; }
    uint64_t containerElements() const { return containerBudget_.totalItems; }
    uint64_t maxContainerDepthReached() const { return containerBudget_.maxDepthReached; }
    uint64_t decompressionOperations() const { return compressionBudget_.operations; }
    uint64_t compressedInputBytes() const { return compressionBudget_.compressedInputBytes; }
    uint64_t expandedOutputBytes() const { return compressionBudget_.expandedOutputBytes; }
    uint64_t artworkCount() const { return artworkCount_; }
    uint64_t artworkBytesTransferred() const { return artworkBytesTransferred_; }
    void recordArtworkTransfer(uint64_t bytes) {
        const uint64_t maximumMetric = static_cast<uint64_t>(std::numeric_limits<jlong>::max());
        if (artworkCount_ < maximumMetric) {
            ++artworkCount_;
        }
        if (bytes > maximumMetric - artworkBytesTransferred_) {
            artworkBytesTransferred_ = maximumMetric;
        } else {
            artworkBytesTransferred_ += bytes;
        }
    }

    TagLib::AudioProperties *audioProperties(const char *operation) {
        ensureOpen(operation);
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        TagLib::AudioProperties *properties = file_->audioProperties();
        verifyStream(operation);
        return properties;
    }

    TagLib::MPEG::File *mpegFile(const char *operation) {
        ensureOpen(operation);
        auto *mpeg = dynamic_cast<TagLib::MPEG::File *>(file_.get());
        return mpeg;
    }

    bool oggContainerInfo(
            std::vector<NativeOggPageRecord> *pages,
            std::vector<NativeOggStreamRecord> *streams
    ) {
        const char *operation = "oggContainerInfo";
        ensureOpen(operation);
        taglib_android::ScopedContainerBudget containerScope(containerBudgetState());
        if (pages == nullptr || streams == nullptr) {
            throw NativeFailure(kInvalidArgument, operation,
                    "Ogg result destinations must not be null.");
        }
        auto *ogg = dynamic_cast<TagLib::Ogg::File *>(file_.get());
        if (ogg == nullptr) {
            verifyStream(operation);
            return false;
        }
        if (oggPageCacheValid_) {
            *pages = oggPageCache_;
            *streams = oggStreamCache_;
            verifyStream(operation);
            return true;
        }

        pages->clear();
        streams->clear();
        const TagLib::offset_t fileLength = file_->length();

        auto readExact = [&](TagLib::offset_t position, size_t length,
                             TagLib::ByteVector *result) -> bool {
            result->clear();
            file_->seek(position);
            size_t remaining = length;
            const size_t chunkLimit = std::max<size_t>(1U, maxSingleReadBytes_);
            while (remaining > 0U) {
                const size_t chunkSize = std::min(remaining, chunkLimit);
                const TagLib::ByteVector chunk = file_->readBlock(chunkSize);
                if (chunk.size() != chunkSize) return false;
                result->append(chunk);
                remaining -= chunkSize;
            }
            return true;
        };

        TagLib::offset_t capture = -1;
        if (fileLength >= 4) {
            TagLib::ByteVector prefix;
            if (!readExact(0, 4U, &prefix)) {
                verifyStream(operation);
                throw NativeFailure(kParserIncomplete, operation,
                        "The Ogg capture-pattern prefix could not be read completely.");
            }
            if (prefix.startsWith("OggS")) capture = 0;
        }

        TagLib::offset_t scanOffset = 0;
        std::string overlap;
        const size_t scanChunkLimit = std::max<size_t>(1U, maxSingleReadBytes_);
        while (capture < 0 && scanOffset < fileLength) {
            const size_t chunkSize = static_cast<size_t>(std::min<TagLib::offset_t>(
                    static_cast<TagLib::offset_t>(scanChunkLimit), fileLength - scanOffset));
            TagLib::ByteVector chunk;
            if (!readExact(scanOffset, chunkSize, &chunk)) {
                verifyStream(operation);
                throw NativeFailure(kParserIncomplete, operation,
                        "The Ogg capture-pattern scan reached an incomplete read.");
            }
            std::string window = overlap;
            if (!chunk.isEmpty()) {
                window.append(chunk.data(), chunk.size());
            }
            const size_t match = window.find("OggS");
            if (match != std::string::npos) {
                capture = scanOffset - static_cast<TagLib::offset_t>(overlap.size())
                        + static_cast<TagLib::offset_t>(match);
                break;
            }
            overlap = window.size() <= 3U ? window : window.substr(window.size() - 3U);
            scanOffset += static_cast<TagLib::offset_t>(chunkSize);
        }
        if (capture < 0) {
            verifyStream(operation);
            return true;
        }

        std::map<uint32_t, NativeOggStreamRecord> grouped;
        uint64_t snapshotBytes = 0U;
        TagLib::offset_t offset = capture;
        constexpr uint64_t maximumPageBytes = 65307ULL;
        while (offset < fileLength) {
            if (!taglib_android::containerBudgetCheckLevel(
                        static_cast<unsigned int>(pages->size() + 1U))
                    || !taglib_android::containerBudgetCountTotal()) {
                verifyBudgetState(operation);
            }

            TagLib::ByteVector fixedHeader;
            if (fileLength - offset < 27) {
                throw NativeFailure(kParserIncomplete, operation,
                        "An Ogg page header is incomplete or invalid.");
            }
            if (!readExact(offset, 27U, &fixedHeader)) {
                verifyStream(operation);
                throw NativeFailure(kParserIncomplete, operation,
                        "An Ogg page header is incomplete or invalid.");
            }
            if (fixedHeader.size() != 27U || !fixedHeader.startsWith("OggS")) {
                throw NativeFailure(kParserIncomplete, operation,
                        "An Ogg page header is incomplete or invalid.");
            }

            const unsigned int segmentCount =
                    static_cast<unsigned char>(fixedHeader[26]);
            if (segmentCount == 0U) {
                throw NativeFailure(kParserIncomplete, operation,
                        "An Ogg page has an empty lacing table.");
            }
            TagLib::ByteVector lacing;
            if (!readExact(offset + 27, segmentCount, &lacing)) {
                verifyStream(operation);
                throw NativeFailure(kParserIncomplete, operation,
                        "An Ogg page lacing table is incomplete.");
            }
            if (lacing.size() != segmentCount) {
                throw NativeFailure(kParserIncomplete, operation,
                        "An Ogg page lacing table is incomplete.");
            }

            const uint32_t headerSize = 27U + segmentCount;
            uint64_t dataSize = 0U;
            int packetSize = 0;
            std::vector<int> fragments;
            fragments.reserve(segmentCount);
            bool lastPacketCompleted = true;
            for (unsigned int index = 0; index < segmentCount; ++index) {
                const int lace = static_cast<unsigned char>(lacing[index]);
                dataSize += static_cast<uint64_t>(lace);
                packetSize += lace;
                if (lace < 255) {
                    fragments.push_back(packetSize);
                    packetSize = 0;
                }
            }
            if (packetSize > 0) {
                fragments.push_back(packetSize);
                lastPacketCompleted = false;
            }

            const uint64_t pageSize = static_cast<uint64_t>(headerSize) + dataSize;
            if (pageSize > maximumPageBytes
                    || pageSize > static_cast<uint64_t>(fileLength - offset)) {
                throw NativeFailure(kParserIncomplete, operation,
                        "An Ogg page exceeds its format or file boundary.");
            }

            NativeOggPageRecord page;
            page.fileOffset = static_cast<uint64_t>(offset);
            page.headerSizeBytes = headerSize;
            page.dataSizeBytes = static_cast<uint32_t>(dataSize);
            page.pageSizeBytes = static_cast<uint32_t>(pageSize);
            page.streamSerialNumber = fixedHeader.toUInt(14, false);
            page.pageSequenceNumber = fixedHeader.toUInt(18, false);
            page.absoluteGranularPosition = fixedHeader.toLongLong(6, false);
            const unsigned int flags = static_cast<unsigned char>(fixedHeader[5]);
            page.firstPacketContinued = (flags & 0x01U) != 0U;
            page.firstPageOfStream = (flags & 0x02U) != 0U;
            page.lastPageOfStream = (flags & 0x04U) != 0U;
            page.lastPacketCompleted = lastPacketCompleted;
            page.packetFragmentSizes = std::move(fragments);

            const uint64_t pageInfoBytes = 96ULL
                    + static_cast<uint64_t>(page.packetFragmentSizes.size()) * sizeof(jint);
            if (pageInfoBytes > maxMetadataBytes_
                    || pageInfoBytes > maxMetadataBytes_ - std::min(snapshotBytes, maxMetadataBytes_)) {
                const uint64_t attempted = pageInfoBytes > std::numeric_limits<uint64_t>::max() - snapshotBytes
                        ? std::numeric_limits<uint64_t>::max() : snapshotBytes + pageInfoBytes;
                throw NativeFailure(kResourceLimit, operation,
                        "Ogg page metadata exceeds maxMetadataBytes.", 0,
                        "maxMetadataBytes", static_cast<jlong>(attempted),
                        static_cast<jlong>(maxMetadataBytes_));
            }
            snapshotBytes += pageInfoBytes;

            auto &stream = grouped[page.streamSerialNumber];
            if (stream.pageCount == 0U) {
                stream.serialNumber = page.streamSerialNumber;
                stream.firstPageSequenceNumber = page.pageSequenceNumber;
                stream.firstGranulePosition = page.absoluteGranularPosition;
            }
            if (stream.pageCount == std::numeric_limits<uint32_t>::max()) {
                throw NativeFailure(kResourceLimit, operation,
                        "An Ogg logical stream contains too many pages.");
            }
            ++stream.pageCount;
            stream.lastPageSequenceNumber = page.pageSequenceNumber;
            stream.lastGranulePosition = page.absoluteGranularPosition;
            stream.hasBeginningOfStream = stream.hasBeginningOfStream || page.firstPageOfStream;
            stream.hasEndOfStream = stream.hasEndOfStream || page.lastPageOfStream;
            pages->push_back(std::move(page));
            offset += static_cast<TagLib::offset_t>(pageSize);
        }

        const uint64_t streamInfoBytes = static_cast<uint64_t>(grouped.size()) * 64ULL;
        if (streamInfoBytes > maxMetadataBytes_
                || streamInfoBytes > maxMetadataBytes_ - std::min(snapshotBytes, maxMetadataBytes_)) {
            throw NativeFailure(kResourceLimit, operation,
                    "Ogg logical-stream metadata exceeds maxMetadataBytes.", 0,
                    "maxMetadataBytes",
                    static_cast<jlong>(snapshotBytes + streamInfoBytes),
                    static_cast<jlong>(maxMetadataBytes_));
        }
        streams->reserve(grouped.size());
        for (const auto &entry : grouped) streams->push_back(entry.second);
        oggPageCache_ = *pages;
        oggStreamCache_ = *streams;
        oggPageCacheValid_ = true;
        verifyStream(operation);
        return true;
    }

    bool readOggPage(int index, NativeOggPageRecord *page, TagLib::ByteVector *bytes) {
        const char *operation = "readOggPage";
        ensureOpen(operation);
        if (index < 0 || page == nullptr || bytes == nullptr) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The Ogg page index and result destinations must be valid.");
        }
        std::vector<NativeOggPageRecord> pages;
        std::vector<NativeOggStreamRecord> streams;
        if (!oggContainerInfo(&pages, &streams)) return false;
        if (static_cast<size_t>(index) >= pages.size()) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The requested Ogg page index is out of range.");
        }
        *page = pages[static_cast<size_t>(index)];
        if (page->pageSizeBytes > maxMetadataBytes_) {
            throw NativeFailure(kResourceLimit, operation,
                    "The Ogg page exceeds maxMetadataBytes.", 0,
                    "maxMetadataBytes", page->pageSizeBytes,
                    static_cast<jlong>(maxMetadataBytes_));
        }
        file_->seek(static_cast<TagLib::offset_t>(page->fileOffset));
        bytes->clear();
        size_t remaining = page->pageSizeBytes;
        const size_t chunkLimit = std::max<size_t>(1U, maxSingleReadBytes_);
        while (remaining > 0U) {
            const size_t chunkSize = std::min(remaining, chunkLimit);
            const TagLib::ByteVector chunk = file_->readBlock(chunkSize);
            if (chunk.size() != chunkSize) break;
            bytes->append(chunk);
            remaining -= chunkSize;
        }
        if (bytes->size() != page->pageSizeBytes) {
            verifyStream(operation);
            throw NativeFailure(kParserIncomplete, operation,
                    "The original Ogg page could not be read completely.");
        }
        verifyStream(operation);
        return true;
    }

    bool xiphCommentInfo(NativeXiphCommentInfo *result) {
        const char *operation = "xiphCommentInfo";
        ensureOpen(operation);
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState(operation);
        if (result == nullptr) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The XiphComment result destination must not be null.");
        }

        const std::vector<std::string> available = availableTagTypes();
        if (std::find(available.begin(), available.end(), "XIPH_COMMENT") == available.end()) {
            verifyStream(operation);
            return false;
        }
        auto *tag = dynamic_cast<TagLib::Ogg::XiphComment *>(
                tagForTypeIfPresent("XIPH_COMMENT", operation));
        if (tag == nullptr) {
            verifyStream(operation);
            return false;
        }

        uint64_t metadataBytes = 0U;
        uint64_t metadataStrings = 0U;
        uint64_t textValueCount = 0U;
        auto accountText = [&](const TagLib::String &value, bool countAsField) {
            const std::string utf8 = value.to8Bit(true);
            const uint64_t size = static_cast<uint64_t>(utf8.size());
            if (size > maxTextFieldBytes_) {
                throw NativeFailure(kResourceLimit, operation,
                        "XiphComment text exceeded maxTextFieldBytes.", 0,
                        "maxTextFieldBytes", static_cast<jlong>(size),
                        static_cast<jlong>(maxTextFieldBytes_));
            }
            if (size > maxMetadataBytes_ - std::min(metadataBytes, maxMetadataBytes_)) {
                const uint64_t attempted = size > std::numeric_limits<uint64_t>::max() - metadataBytes
                        ? std::numeric_limits<uint64_t>::max() : metadataBytes + size;
                throw NativeFailure(kResourceLimit, operation,
                        "XiphComment metadata exceeded maxMetadataBytes.", 0,
                        "maxMetadataBytes", static_cast<jlong>(attempted),
                        static_cast<jlong>(maxMetadataBytes_));
            }
            metadataBytes += size;
            if (countAsField && ++metadataStrings > maxTextFields_) {
                throw NativeFailure(kResourceLimit, operation,
                        "XiphComment metadata exceeded maxTextFields.", 0,
                        "maxTextFields", static_cast<jlong>(metadataStrings),
                        static_cast<jlong>(maxTextFields_));
            }
            return utf8;
        };

        NativeXiphCommentInfo snapshot;
        snapshot.vendorId = accountText(tag->vendorID(), false);
        const TagLib::Ogg::FieldListMap &fields = tag->fieldListMap();
        for (auto iterator = fields.cbegin(); iterator != fields.cend(); ++iterator) {
            (void) accountText(iterator->first, true);
            const uint64_t valueCount = static_cast<uint64_t>(iterator->second.size());
            if (valueCount > maxTextFields_ - std::min(textValueCount, maxTextFields_)) {
                const uint64_t attempted = valueCount > std::numeric_limits<uint64_t>::max() - textValueCount
                        ? std::numeric_limits<uint64_t>::max() : textValueCount + valueCount;
                throw NativeFailure(kResourceLimit, operation,
                        "XiphComment values exceeded maxTextFields.", 0,
                        "maxTextFields", static_cast<jlong>(attempted),
                        static_cast<jlong>(maxTextFields_));
            }
            textValueCount += valueCount;
            for (const TagLib::String &value : iterator->second) {
                (void) accountText(value, true);
            }
        }

        snapshot.fieldCount = static_cast<uint64_t>(tag->fieldCount());
        if (snapshot.fieldCount < textValueCount) {
            throw NativeFailure(kParserIncomplete, operation,
                    "TagLib returned an inconsistent XiphComment field count.");
        }
        const uint64_t pictureCount = snapshot.fieldCount - textValueCount;
        if (pictureCount > maxArtworkCount_) {
            throw NativeFailure(kResourceLimit, operation,
                    "XiphComment picture records exceeded maxArtworkCount.", 0,
                    "maxArtworkCount", static_cast<jlong>(pictureCount),
                    static_cast<jlong>(maxArtworkCount_));
        }

        *result = std::move(snapshot);
        verifyStream(operation);
        return true;
    }

    bool flacMetadataInfo(NativeFlacMetadataInfo *result) {
        const char *operation = "flacMetadataInfo";
        ensureOpen(operation);
        if (result == nullptr) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The FLAC metadata information destination must not be null.");
        }
        auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
        if (file == nullptr) {
            verifyStream(operation);
            return false;
        }
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState(operation);
        result->hasID3v1Tag = file->hasID3v1Tag();
        result->hasID3v2Tag = file->hasID3v2Tag();
        result->hasXiphComment = file->hasXiphComment();
        result->hasIXMLData = file->hasiXMLData();
        result->hasBEXTData = file->hasBEXTData();
        verifyStream(operation);
        return true;
    }

    bool flacAudioProperties(NativeFlacAudioProperties *result) {
        const char *operation = "flacAudioProperties";
        ensureOpen(operation);
        if (result == nullptr) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The FLAC audio properties destination must not be null.");
        }
        auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
        if (file == nullptr) {
            verifyStream(operation);
            return false;
        }
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        auto *properties = file->audioProperties();
        if (properties == nullptr) {
            verifyStream(operation);
            return false;
        }
        result->bitsPerSample = properties->bitsPerSample();
        result->sampleFrames = properties->sampleFrames();
        result->signature = properties->signature();
        if (result->signature.size() > maxMetadataBytes_) {
            throw NativeFailure(kResourceLimit, operation,
                    "The FLAC stream signature exceeds maxMetadataBytes.", 0,
                    "maxMetadataBytes", static_cast<jlong>(result->signature.size()),
                    static_cast<jlong>(maxMetadataBytes_));
        }
        verifyStream(operation);
        return true;
    }

    bool vorbisAudioProperties(NativeVorbisAudioProperties *result) {
        const char *operation = "vorbisAudioProperties";
        ensureOpen(operation);
        if (result == nullptr) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The Vorbis audio properties destination must not be null.");
        }
        auto *file = dynamic_cast<TagLib::Ogg::Vorbis::File *>(file_.get());
        if (file == nullptr) {
            verifyStream(operation);
            return false;
        }
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState(operation);
        auto *properties = file->audioProperties();
        if (properties == nullptr) {
            verifyStream(operation);
            return false;
        }
        result->vorbisVersion = properties->vorbisVersion();
        result->bitrateMaximum = properties->bitrateMaximum();
        result->bitrateNominal = properties->bitrateNominal();
        result->bitrateMinimum = properties->bitrateMinimum();
        verifyStream(operation);
        return true;
    }

    bool opusAudioProperties(NativeOpusAudioProperties *result) {
        const char *operation = "opusAudioProperties";
        ensureOpen(operation);
        if (result == nullptr) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The Opus audio properties destination must not be null.");
        }
        auto *file = dynamic_cast<TagLib::Ogg::Opus::File *>(file_.get());
        if (file == nullptr) {
            verifyStream(operation);
            return false;
        }
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState(operation);
        auto *properties = file->audioProperties();
        if (properties == nullptr) {
            verifyStream(operation);
            return false;
        }
        result->opusVersion = properties->opusVersion();
        result->inputSampleRate = properties->inputSampleRate();
        result->outputGain = properties->outputGain();
        verifyStream(operation);
        return true;
    }

    bool speexAudioProperties(NativeSpeexAudioProperties *result) {
        const char *operation = "speexAudioProperties";
        ensureOpen(operation);
        if (result == nullptr) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The Speex audio properties destination must not be null.");
        }
        auto *file = dynamic_cast<TagLib::Ogg::Speex::File *>(file_.get());
        if (file == nullptr) {
            verifyStream(operation);
            return false;
        }
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState(operation);
        auto *properties = file->audioProperties();
        if (properties == nullptr) {
            verifyStream(operation);
            return false;
        }
        result->speexVersion = properties->speexVersion();
        result->bitrateNominal = properties->bitrateNominal();
        verifyStream(operation);
        return true;
    }

    bool oggFlacAudioProperties(NativeFlacAudioProperties *result) {
        const char *operation = "oggFlacAudioProperties";
        ensureOpen(operation);
        if (result == nullptr) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The Ogg FLAC audio properties destination must not be null.");
        }
        auto *file = dynamic_cast<TagLib::Ogg::FLAC::File *>(file_.get());
        if (file == nullptr) {
            verifyStream(operation);
            return false;
        }
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState(operation);
        auto *properties = file->audioProperties();
        if (properties == nullptr) {
            verifyStream(operation);
            return false;
        }
        result->bitsPerSample = properties->bitsPerSample();
        result->sampleFrames = properties->sampleFrames();
        result->signature = properties->signature();
        if (!result->signature.isEmpty() && result->signature.size() != 16U) {
            throw NativeFailure(kParserIncomplete, operation,
                    "TagLib returned an incomplete Ogg FLAC STREAMINFO signature.");
        }
        if (result->signature.size() > maxMetadataBytes_) {
            throw NativeFailure(kResourceLimit, operation,
                    "The Ogg FLAC stream signature exceeds maxMetadataBytes.", 0,
                    "maxMetadataBytes", static_cast<jlong>(result->signature.size()),
                    static_cast<jlong>(maxMetadataBytes_));
        }
        verifyStream(operation);
        return true;
    }

    bool flacIXMLData(std::string *result) {
        const char *operation = "flacIXMLData";
        ensureOpen(operation);
        if (result == nullptr) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The iXML result destination must not be null.");
        }
        auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
        if (file == nullptr) {
            verifyStream(operation);
            return false;
        }
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState(operation);
        const std::string value = file->iXMLData().to8Bit(true);
        if (value.size() > maxTextFieldBytes_) {
            throw NativeFailure(kResourceLimit, operation,
                    "The FLAC iXML data exceeds maxTextFieldBytes.", 0,
                    "maxTextFieldBytes", static_cast<jlong>(value.size()),
                    static_cast<jlong>(maxTextFieldBytes_));
        }
        if (value.size() > maxMetadataBytes_) {
            throw NativeFailure(kResourceLimit, operation,
                    "The FLAC iXML data exceeds maxMetadataBytes.", 0,
                    "maxMetadataBytes", static_cast<jlong>(value.size()),
                    static_cast<jlong>(maxMetadataBytes_));
        }
        *result = value;
        verifyStream(operation);
        return true;
    }

    bool flacBEXTData(TagLib::ByteVector *result) {
        const char *operation = "flacBEXTData";
        ensureOpen(operation);
        if (result == nullptr) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The BEXT result destination must not be null.");
        }
        auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
        if (file == nullptr) {
            verifyStream(operation);
            return false;
        }
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState(operation);
        const TagLib::ByteVector value = file->BEXTData();
        if (value.size() > maxMetadataBytes_) {
            throw NativeFailure(kResourceLimit, operation,
                    "The FLAC BEXT data exceeds maxMetadataBytes.", 0,
                    "maxMetadataBytes", static_cast<jlong>(value.size()),
                    static_cast<jlong>(maxMetadataBytes_));
        }
        *result = value;
        verifyStream(operation);
        return true;
    }

    void setFlacIXMLData(const std::string &value) {
        const char *operation = "setFlacIXMLData";
        ensureWritable(operation);
        auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
        if (file == nullptr) {
            throw NativeFailure(kInvalidArgument, operation,
                    "iXML metadata is supported only by native FLAC files.");
        }
        verifyBudgetState(operation);
        if (value.size() > maxTextFieldBytes_) {
            throw NativeFailure(kResourceLimit, operation,
                    "The FLAC iXML data exceeds maxTextFieldBytes.", 0,
                    "maxTextFieldBytes", static_cast<jlong>(value.size()),
                    static_cast<jlong>(maxTextFieldBytes_));
        }
        if (value.size() > maxMetadataBytes_ || value.size() > 0x00FFFFFFULL - 12ULL) {
            throw NativeFailure(kResourceLimit, operation,
                    "The FLAC iXML data exceeds the configured metadata or FLAC block limit.", 0,
                    "maxMetadataBytes", static_cast<jlong>(value.size()),
                    static_cast<jlong>(std::min<uint64_t>(maxMetadataBytes_, 0x00FFFFFFULL - 12ULL)));
        }
        saved_ = false;
        try {
            file->setiXMLData(TagLib::String(value, TagLib::String::UTF8));
            verifyStream(operation);
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    void setFlacBEXTData(const TagLib::ByteVector &value) {
        const char *operation = "setFlacBEXTData";
        ensureWritable(operation);
        auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
        if (file == nullptr) {
            throw NativeFailure(kInvalidArgument, operation,
                    "BEXT metadata is supported only by native FLAC files.");
        }
        verifyBudgetState(operation);
        if (value.size() > maxMetadataBytes_ || static_cast<uint64_t>(value.size()) > 0x00FFFFFFULL - 12ULL) {
            throw NativeFailure(kResourceLimit, operation,
                    "The FLAC BEXT data exceeds the configured metadata or FLAC block limit.", 0,
                    "maxMetadataBytes", static_cast<jlong>(value.size()),
                    static_cast<jlong>(std::min<uint64_t>(maxMetadataBytes_, 0x00FFFFFFULL - 12ULL)));
        }
        saved_ = false;
        try {
            file->setBEXTData(value);
            verifyStream(operation);
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    FormatDescription formatDescription() const {
        return describeFormat(format_);
    }

    uint64_t ioBytesRead() const {
        return saturatedMetricSum(streamBytesReadBase_, stream_->bytesRead());
    }

    uint64_t ioReadCalls() const {
        return saturatedMetricSum(streamReadCallsBase_, stream_->readCalls());
    }

    uint64_t ioSeekCalls() const {
        return saturatedMetricSum(streamSeekCallsBase_, stream_->seekCalls());
    }

    std::vector<std::string> formatCapabilities() const {
        std::vector<std::string> result;
        switch (format_) {
            case Format::MPEG:
            case Format::FLAC:
            case Format::OGG_OPUS:
            case Format::OGG_VORBIS:
            case Format::OGG_FLAC:
            case Format::MP4:
            case Format::APE:
            case Format::ASF:
            case Format::WAV:
            case Format::AIFF:
            case Format::DSF:
            case Format::MPC:
            case Format::OGG_SPEEX:
            case Format::SHORTEN:
            case Format::TRUEAUDIO:
            case Format::WAVPACK:
                result.emplace_back("COMMON_TAG_READ");
                result.emplace_back("MULTI_VALUE_PROPERTIES");
                break;
        }

        // Keep write and artwork support explicit and fail closed for formats
        // that may be admitted by a future parser expansion.
        switch (format_) {
            case Format::MPEG:
            case Format::FLAC:
            case Format::OGG_OPUS:
            case Format::OGG_VORBIS:
            case Format::OGG_FLAC:
            case Format::MP4:
            case Format::APE:
            case Format::ASF:
            case Format::WAV:
            case Format::AIFF:
            case Format::DSF:
            case Format::MPC:
            case Format::OGG_SPEEX:
            case Format::TRUEAUDIO:
            case Format::WAVPACK:
                result.emplace_back("COMMON_TAG_WRITE");
                result.emplace_back("EMBEDDED_PICTURES_READ");
                if (supportsArtworkMutation()) {
                    result.emplace_back("EMBEDDED_PICTURES_WRITE");
                    result.emplace_back("EMBEDDED_PICTURES_CREATE");
                    result.emplace_back("EMBEDDED_PICTURES_REPLACE");
                    result.emplace_back("EMBEDDED_PICTURES_REMOVE");
                }
                break;
            case Format::SHORTEN:
                // TagLib's Shorten tag is a read-only stub without picture support.
                break;
        }
        return result;
    }

    std::vector<std::string> sessionCapabilities() const {
        // These operations are available in an open session. The Kotlin model
        // intersects this set with formatCapabilities() before exposing them.
        std::vector<std::string> result{
                "COMMON_TAG_READ",
                "MULTI_VALUE_PROPERTIES",
                "EMBEDDED_PICTURES_READ"
        };
        if (hasWritableTagSession()) {
            result.emplace_back("COMMON_TAG_WRITE");
            if (supportsArtworkMutation()) {
                result.emplace_back("EMBEDDED_PICTURES_WRITE");
                result.emplace_back("EMBEDDED_PICTURES_CREATE");
                result.emplace_back("EMBEDDED_PICTURES_REPLACE");
                result.emplace_back("EMBEDDED_PICTURES_REMOVE");
            }
        }
        return result;
    }

    bool supportsArtworkMutation() const {
        switch (format_) {
            case Format::MPEG: // The adapter writes only ID3v2 APIC frames.
            case Format::FLAC:
            case Format::OGG_OPUS:
            case Format::OGG_VORBIS:
            case Format::OGG_SPEEX:
            case Format::MP4:
            case Format::ASF:
                return true;
            case Format::OGG_FLAC: // Its specialized save path is not enabled for artwork writes.
            case Format::APE: // TagLib's APE mapping collapses arbitrary picture collections to two items.
            case Format::WAV:
            case Format::AIFF:
            case Format::DSF:
            case Format::MPC:
            case Format::SHORTEN:
            case Format::TRUEAUDIO:
            case Format::WAVPACK:
                return false;
        }
        return false;
    }

    bool hasWritableTagSession() const {
        return file_ != nullptr
                && stream_ != nullptr
                && file_->tag() != nullptr
                && !file_->readOnly()
                && !stream_->readOnly();
    }

    void invalidateWriteState() {
        writeFailed_ = true;
        saved_ = false;
    }

    bool isWriteFailed() const {
        return writeFailed_;
    }

    void ensureWritable(const char *operation) const {
        ensureOpen(operation);
        oggPageCacheValid_ = false;
        oggPageCache_.clear();
        oggStreamCache_.clear();
        if (file_->readOnly() || stream_->readOnly()) {
            throw NativeFailure(
                    kReadOnly,
                    operation,
                    "Metadata mutation requires a Context-backed writable working copy."
            );
        }
        if (file_->tag() == nullptr) {
            throw NativeFailure(
                    kReadOnly,
                    operation,
                    "The detected format does not expose a common metadata tag."
            );
        }
        if (format_ == Format::SHORTEN) {
            throw NativeFailure(
                    kReadOnly,
                    operation,
                    "The Shorten format does not support metadata mutation in TagLib 2.3.2."
            );
        }
    }

    uint64_t maxMetadataBytes() const { return maxMetadataBytes_; }
    uint64_t maxTextFieldBytes() const { return maxTextFieldBytes_; }
    uint64_t maxTextFields() const { return maxTextFields_; }
    unsigned int maxContainerDepth() const { return containerBudget_.limits.maxContainerDepth; }
    unsigned int maxContainerItemsPerLevel() const { return containerBudget_.limits.maxContainerItemsPerLevel; }
    unsigned int maxTotalContainerItems() const { return containerBudget_.limits.maxTotalContainerItems; }

    TagLib::StringList complexPropertyKeys(const char *operation) {
        ensureOpen(operation);
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState(operation);
        const TagLib::StringList keys = file_->complexPropertyKeys();
        verifyStream(operation);
        if (static_cast<uint64_t>(keys.size()) > maxContainerItemsPerLevel()) {
            throw NativeFailure(kResourceLimit, operation,
                    "Complex-property keys exceed maxContainerItemsPerLevel.", 0,
                    "maxContainerItemsPerLevel", static_cast<jlong>(keys.size()),
                    static_cast<jlong>(maxContainerItemsPerLevel()));
        }
        return keys;
    }

    TagLib::List<TagLib::VariantMap> complexProperties(
            const TagLib::String &key,
            const char *operation,
            bool validateArtwork = true
    ) {
        ensureOpen(operation);
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState(operation);
        ensureSupportedComplexKey(key, operation);
        TagLib::List<TagLib::VariantMap> values;
        if (format_ == Format::MPEG && key.upper() == "PICTURE") {
            // MPEG artwork is deliberately scoped to ID3v2 APIC frames. Going
            // through TagUnion would merge families on read and fan writes out
            // to every underlying tag family.
            auto *mpegFile = dynamic_cast<TagLib::MPEG::File *>(file_.get());
            TagLib::ID3v2::Tag *id3v2 = mpegFile == nullptr
                    ? nullptr : mpegFile->ID3v2Tag(false);
            if (id3v2 != nullptr) {
                values = id3v2->complexProperties(key);
            }
        } else {
            values = file_->complexProperties(key);
        }
        verifyStream(operation);
        if (static_cast<uint64_t>(values.size()) > maxContainerItemsPerLevel()) {
            throw NativeFailure(kResourceLimit, operation,
                    "Complex-property records exceed maxContainerItemsPerLevel.", 0,
                    "maxContainerItemsPerLevel", static_cast<jlong>(values.size()),
                    static_cast<jlong>(maxContainerItemsPerLevel()));
        }
        if (key.upper() == "PICTURE" && validateArtwork) {
            validateArtworkRecords(values, operation);
        }
        return values;
    }

    bool setComplexProperties(
            const TagLib::String &key,
            const TagLib::List<TagLib::VariantMap> &values
    ) {
        ensureWritable("setComplexProperties");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("setComplexProperties");
        ensureSupportedComplexKey(key, "setComplexProperties");
        if (static_cast<uint64_t>(values.size()) > maxContainerItemsPerLevel()) {
            throw NativeFailure(kResourceLimit, "setComplexProperties",
                    "Complex-property records exceed maxContainerItemsPerLevel.", 0,
                    "maxContainerItemsPerLevel", static_cast<jlong>(values.size()),
                    static_cast<jlong>(maxContainerItemsPerLevel()));
        }
        if (key.upper() == "PICTURE") {
            validateArtworkRecords(values, "setComplexProperties", true);
        }
        saved_ = false;
        try {
            bool applied = false;
            if (format_ == Format::MPEG && key.upper() == "PICTURE") {
                // Create or update only ID3v2; preserve ID3v1 and APE tags.
                auto *mpegFile = dynamic_cast<TagLib::MPEG::File *>(file_.get());
                TagLib::ID3v2::Tag *id3v2 = mpegFile == nullptr
                        ? nullptr : mpegFile->ID3v2Tag(!values.isEmpty());
                // Removing artwork from a file without ID3v2 is a successful
                // no-op; do not create an otherwise empty ID3v2 tag.
                applied = id3v2 == nullptr
                        ? values.isEmpty()
                        : id3v2->setComplexProperties(key, values);
            } else {
                applied = file_->setComplexProperties(key, values);
            }
            verifyStream("setComplexProperties");
            return applied;
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    TagLib::PropertyMap setProperties(const TagLib::PropertyMap &properties) {
        ensureWritable("setProperties");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("setProperties");
        return applyProperties("setProperties", properties);
    }

    TagLib::PropertyMap updateProperties(const TagLib::PropertyMap &properties) {
        ensureWritable("updateProperties");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("updateProperties");
        if (properties.isEmpty()) return TagLib::PropertyMap();
        ensureUnambiguousPropertyView("updateProperties");
        TagLib::PropertyMap updated = file_->properties();
        verifyStream("updateProperties");
        for (auto iterator = properties.cbegin(); iterator != properties.cend(); ++iterator) {
            if (iterator->second.isEmpty()) {
                updated.erase(iterator->first);
            } else {
                updated.replace(iterator->first, iterator->second);
            }
        }
        validatePropertyMap(updated, "updateProperties");
        return applyProperties("updateProperties", updated);
    }

    TagLib::PropertyMap mergeProperties(const TagLib::PropertyMap &properties) {
        ensureWritable("mergeProperties");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("mergeProperties");
        bool hasValues = false;
        for (auto iterator = properties.cbegin(); iterator != properties.cend(); ++iterator) {
            if (!iterator->second.isEmpty()) {
                hasValues = true;
                break;
            }
        }
        if (!hasValues) return TagLib::PropertyMap();
        ensureUnambiguousPropertyView("mergeProperties");
        TagLib::PropertyMap updated = file_->properties();
        verifyStream("mergeProperties");
        for (auto iterator = properties.cbegin(); iterator != properties.cend(); ++iterator) {
            if (!iterator->second.isEmpty()) {
                updated.insert(iterator->first, iterator->second);
            }
        }
        validatePropertyMap(updated, "mergeProperties");
        return applyProperties("mergeProperties", updated);
    }

    TagLib::PropertyMap removeProperties(const TagLib::StringList &keys) {
        ensureWritable("removeProperties");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("removeProperties");
        if (keys.isEmpty()) return TagLib::PropertyMap();
        ensureUnambiguousPropertyView("removeProperties");
        TagLib::PropertyMap updated = file_->properties();
        verifyStream("removeProperties");
        bool changed = false;
        for (const TagLib::String &key : keys) {
            if (updated.contains(key)) {
                updated.erase(key);
                changed = true;
            }
        }
        if (!changed) return TagLib::PropertyMap();
        validatePropertyMap(updated, "removeProperties");
        return applyProperties("removeProperties", updated);
    }

    void validateArtworkRecords(
            const TagLib::List<TagLib::VariantMap> &pictures,
            const char *operation,
            bool validateForWrite = false
    ) const {
        if (static_cast<uint64_t>(pictures.size()) > maxArtworkCount_) {
            throw NativeFailure(kResourceLimit, operation,
                    "Artwork records exceed maxArtworkCount.", 0,
                    "maxArtworkCount", static_cast<jlong>(pictures.size()),
                    static_cast<jlong>(maxArtworkCount_));
        }
        uint64_t totalBytes = 0U;
        for (const TagLib::VariantMap &picture : pictures) {
            bool valid = false;
            const TagLib::ByteVector data = picture.value("data").toByteVector(&valid);
            if (!valid) {
                throw NativeFailure(kInvalidArgument, operation,
                        "Every PICTURE record must contain binary data.");
            }
            const uint64_t size = static_cast<uint64_t>(data.size());
            if (validateForWrite && size == 0U) {
                throw NativeFailure(kInvalidArgument, operation,
                        "Artwork data must not be empty.");
            }
            if (size > maxArtworkBytes_) {
                throw NativeFailure(kResourceLimit, operation,
                        "An artwork record exceeds maxArtworkBytes.", 0,
                        "maxArtworkBytes", static_cast<jlong>(size),
                        static_cast<jlong>(maxArtworkBytes_));
            }
            if (size > maxTotalArtworkBytes_ - std::min(totalBytes, maxTotalArtworkBytes_)) {
                const uint64_t attempted = size > std::numeric_limits<uint64_t>::max() - totalBytes
                        ? std::numeric_limits<uint64_t>::max() : totalBytes + size;
                throw NativeFailure(kResourceLimit, operation,
                        "Artwork records exceed maxTotalArtworkBytes.", 0,
                        "maxTotalArtworkBytes", static_cast<jlong>(attempted),
                        static_cast<jlong>(maxTotalArtworkBytes_));
            }
            totalBytes += size;

            auto readText = [&](const char *key, bool required) -> std::string {
                if (!picture.contains(key)) {
                    if (required) {
                        throw NativeFailure(kInvalidArgument, operation,
                                std::string("Every PICTURE record must contain ") + key + ".");
                    }
                    return {};
                }
                bool textValid = false;
                const TagLib::String text = picture.value(key).toString(&textValid);
                if (!textValid) {
                    throw NativeFailure(kInvalidArgument, operation,
                            std::string("A PICTURE ") + key + " must be a string.");
                }
                return text.to8Bit(true);
            };

            const std::string mimeType = readText("mimeType", false);
            const std::string description = readText("description", false);
            const std::string pictureType = readText("pictureType", false);
            if (mimeType.size() > maxArtworkMimeBytes_) {
                throw NativeFailure(kResourceLimit, operation,
                        "An artwork MIME type exceeds maxArtworkMimeBytes.", 0,
                        "maxArtworkMimeBytes", static_cast<jlong>(mimeType.size()),
                        static_cast<jlong>(maxArtworkMimeBytes_));
            }
            if (description.size() > maxArtworkDescriptionBytes_) {
                throw NativeFailure(kResourceLimit, operation,
                        "An artwork description exceeds maxArtworkDescriptionBytes.", 0,
                        "maxArtworkDescriptionBytes", static_cast<jlong>(description.size()),
                        static_cast<jlong>(maxArtworkDescriptionBytes_));
            }
            if (mimeType.size() > maxTextFieldBytes_
                    || description.size() > maxTextFieldBytes_
                    || pictureType.size() > maxTextFieldBytes_) {
                const size_t actual = std::max({mimeType.size(), description.size(), pictureType.size()});
                throw NativeFailure(kResourceLimit, operation,
                        "Embedded picture metadata exceeded maxTextFieldBytes.", 0,
                        "maxTextFieldBytes", static_cast<jlong>(actual),
                        static_cast<jlong>(maxTextFieldBytes_));
            }
            if (validateForWrite) {
                if (mimeType.find('\0') != std::string::npos
                        || description.find('\0') != std::string::npos
                        || pictureType.find('\0') != std::string::npos) {
                    throw NativeFailure(kInvalidArgument, operation,
                            "Artwork text fields must not contain NUL characters.");
                }
            }
        }
    }

    void ensureSupportedComplexKey(const TagLib::String &key, const char *operation) const {
        if (key.isEmpty()) {
            throw NativeFailure(kInvalidArgument, operation, "Complex-property keys must not be empty.");
        }
        const TagLib::String normalized = key.upper();
        bool supported = false;
        switch (format_) {
            case Format::MPEG:
            case Format::WAV:
            case Format::AIFF:
            case Format::DSF:
            case Format::TRUEAUDIO:
                supported = normalized == "PICTURE" || normalized == "GENERALOBJECT";
                break;
            case Format::FLAC:
            case Format::OGG_OPUS:
            case Format::OGG_VORBIS:
            case Format::OGG_FLAC:
            case Format::APE:
            case Format::ASF:
            case Format::MPC:
            case Format::OGG_SPEEX:
            case Format::WAVPACK:
                supported = normalized == "PICTURE";
                break;
            case Format::MP4:
                supported = normalized == "PICTURE" || normalized == "STEM";
                break;
            case Format::SHORTEN:
                supported = false;
                break;
        }
        if (!supported) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The requested complex-property key is not supported by the active TagLib format.");
        }
    }

    void validatePropertyMap(
            const TagLib::PropertyMap &properties,
            const char *operation
    ) const {
        uint64_t totalBytes = 0U;
        uint64_t fieldCount = 0U;
        auto validateText = [&](const TagLib::String &value) {
            const std::string utf8 = value.to8Bit(true);
            const uint64_t size = static_cast<uint64_t>(utf8.size());
            if (size > maxTextFieldBytes_) {
                throw NativeFailure(kResourceLimit, operation,
                        "A metadata text value exceeded maxTextFieldBytes.", 0,
                        "maxTextFieldBytes", static_cast<jlong>(size),
                        static_cast<jlong>(maxTextFieldBytes_));
            }
            if (size > maxMetadataBytes_ - std::min(totalBytes, maxMetadataBytes_)) {
                const uint64_t attempted = size > std::numeric_limits<uint64_t>::max() - totalBytes
                        ? std::numeric_limits<uint64_t>::max() : totalBytes + size;
                throw NativeFailure(kResourceLimit, operation,
                        "The metadata map exceeded maxMetadataBytes.", 0,
                        "maxMetadataBytes", static_cast<jlong>(attempted),
                        static_cast<jlong>(maxMetadataBytes_));
            }
            totalBytes += size;
            ++fieldCount;
            if (fieldCount > maxTextFields_) {
                throw NativeFailure(kResourceLimit, operation,
                        "The metadata map exceeded maxTextFields.", 0,
                        "maxTextFields", static_cast<jlong>(fieldCount),
                        static_cast<jlong>(maxTextFields_));
            }
        };

        for (auto iterator = properties.cbegin(); iterator != properties.cend(); ++iterator) {
            validateText(iterator->first);
            for (const TagLib::String &value : iterator->second) {
                validateText(value);
            }
        }
        for (const TagLib::String &unsupported : properties.unsupportedData()) {
            validateText(unsupported);
        }
    }

    void ensureUnambiguousPropertyView(const char *operation) const {
        const auto *tagUnion = dynamic_cast<const TagLib::TagUnion *>(file_->tag());
        if (tagUnion == nullptr) return;

        unsigned int nonEmptyTags = 0U;
        for (int index = 0; index < 3; ++index) {
            const TagLib::Tag *tag = tagUnion->tag(index);
            if (tag != nullptr && !tag->isEmpty()) {
                ++nonEmptyTags;
            }
        }
        if (nonEmptyTags > 1U) {
            throw NativeFailure(
                    kInvalidArgument,
                    operation,
                    "Partial PropertyMap operations are unavailable when multiple tag families contain metadata; use the tag-family-aware API when it becomes available."
            );
        }
    }

    TagLib::PropertyMap applyProperties(
            const char *operation,
            const TagLib::PropertyMap &properties
    ) {
        // TagLib updates its in-memory tag model here; persistence is a separate phase.
        saved_ = false;
        try {
            TagLib::PropertyMap unhandled = file_->setProperties(properties);
            verifyStream(operation);
            return unhandled;
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    void removeUnsupportedProperties(const TagLib::StringList &keys) {
        ensureWritable("removeUnsupportedProperties");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("removeUnsupportedProperties");

        const TagLib::PropertyMap current = file_->properties();
        verifyStream("removeUnsupportedProperties");
        for (const TagLib::String &key : keys) {
            bool found = false;
            for (const TagLib::String &unsupported : current.unsupportedData()) {
                if (unsupported == key) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                throw NativeFailure(
                        kInvalidArgument,
                        "removeUnsupportedProperties",
                        "Every requested identifier must exist in the current unsupported-data snapshot."
                );
            }
        }

        saved_ = false;
        try {
            file_->removeUnsupportedProperties(keys);
            const TagLib::PropertyMap updated = file_->properties();
            verifyStream("removeUnsupportedProperties");
            for (const TagLib::String &key : keys) {
                for (const TagLib::String &unsupported : updated.unsupportedData()) {
                    if (unsupported == key) {
                        throw NativeFailure(
                                kNativeException,
                                "removeUnsupportedProperties",
                                "TagLib did not remove a requested unsupported metadata entry."
                        );
                    }
                }
            }
            verifyStream("removeUnsupportedProperties");
            saved_ = false;
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    void saveAndVerify(jint requestedId3v2Version = 0);
    jint publishLocal(int directoryDescriptor, const std::string &destinationName,
                      const std::string &temporaryName,
                      const std::shared_ptr<std::mutex> &resourceMutex);
    jint publishContentUri(int destinationDescriptor);


    std::vector<std::string> presentTagTypes() const {
        return sourcePresentTagTypes_;
    }

    std::vector<std::string> availableTagTypes() const {
        switch (format_) {
            case Format::MPEG: return {"ID3V1", "ID3V2", "APE_V2"};
            case Format::FLAC: return {"XIPH_COMMENT", "ID3V1", "ID3V2"};
            case Format::OGG_OPUS:
            case Format::OGG_VORBIS:
            case Format::OGG_FLAC:
            case Format::OGG_SPEEX: return {"XIPH_COMMENT"};
            case Format::MP4: return {"MP4_ITEM_LIST"};
            case Format::APE: return {"APE_V2", "ID3V1"};
            case Format::ASF: return {"ASF_TAG"};
            case Format::WAV: return {"ID3V2", "RIFF_INFO"};
            case Format::AIFF: return {"ID3V2"};
            case Format::DSF: return {"ID3V2"};
            case Format::MPC: return {"APE_V2", "ID3V1"};
            case Format::TRUEAUDIO: return {"ID3V1", "ID3V2"};
            case Format::WAVPACK: return {"ID3V1", "APE_V2"};
            case Format::SHORTEN: return {};
        }
        return {};
    }

    std::vector<std::string> strippableTagTypes() const {
        switch (format_) {
            case Format::MPEG: return {"ID3V1", "ID3V2", "APE_V2"};
            case Format::FLAC: return {"XIPH_COMMENT", "ID3V1", "ID3V2"};
            case Format::MP4: return {"MP4_ITEM_LIST"};
            case Format::APE: return {"APE_V2", "ID3V1"};
            case Format::WAV: return {"ID3V2", "RIFF_INFO"};
            case Format::MPC: return {"APE_V2", "ID3V1"};
            case Format::TRUEAUDIO: return {"ID3V1", "ID3V2"};
            case Format::WAVPACK: return {"ID3V1", "APE_V2"};
            case Format::OGG_OPUS:
            case Format::OGG_VORBIS:
            case Format::OGG_FLAC:
            case Format::OGG_SPEEX:
            case Format::ASF:
            case Format::AIFF:
            case Format::DSF:
            case Format::SHORTEN: return {};
        }
        return {};
    }

    bool hasTag(const std::string &typeName) const {
        ensureOpen("hasTag");
        return std::find(sourcePresentTagTypes_.begin(), sourcePresentTagTypes_.end(),
                         typeName) != sourcePresentTagTypes_.end();
    }

    TagLib::Tag *tagForType(
            const std::string &typeName,
            bool create,
            const char *operation
    ) {
        const std::vector<std::string> available = availableTagTypes();
        if (std::find(available.begin(), available.end(), typeName) == available.end()) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The requested tag family is not available for the detected format.");
        }

        switch (format_) {
            case Format::MPEG: {
                auto *file = dynamic_cast<TagLib::MPEG::File *>(file_.get());
                if (file == nullptr) break;
                if (typeName == "ID3V1") { if (auto *tag = file->ID3v1Tag(create)) return tag; break; }
                if (typeName == "ID3V2") { if (auto *tag = file->ID3v2Tag(create)) return tag; break; }
                if (typeName == "APE_V2") { if (auto *tag = file->APETag(create)) return tag; break; }
                break;
            }
            case Format::FLAC: {
                auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
                if (file == nullptr) break;
                if (typeName == "ID3V1") { if (auto *tag = file->ID3v1Tag(create)) return tag; break; }
                if (typeName == "ID3V2") { if (auto *tag = file->ID3v2Tag(create)) return tag; break; }
                if (typeName == "XIPH_COMMENT") { if (auto *tag = file->xiphComment(create)) return tag; break; }
                break;
            }
            case Format::APE: {
                auto *file = dynamic_cast<TagLib::APE::File *>(file_.get());
                if (file == nullptr) break;
                if (typeName == "ID3V1") { if (auto *tag = file->ID3v1Tag(create)) return tag; break; }
                if (typeName == "APE_V2") { if (auto *tag = file->APETag(create)) return tag; break; }
                break;
            }
            case Format::MPC: {
                auto *file = dynamic_cast<TagLib::MPC::File *>(file_.get());
                if (file == nullptr) break;
                if (typeName == "ID3V1") { if (auto *tag = file->ID3v1Tag(create)) return tag; break; }
                if (typeName == "APE_V2") { if (auto *tag = file->APETag(create)) return tag; break; }
                break;
            }
            case Format::TRUEAUDIO: {
                auto *file = dynamic_cast<TagLib::TrueAudio::File *>(file_.get());
                if (file == nullptr) break;
                if (typeName == "ID3V1") { if (auto *tag = file->ID3v1Tag(create)) return tag; break; }
                if (typeName == "ID3V2") { if (auto *tag = file->ID3v2Tag(create)) return tag; break; }
                break;
            }
            case Format::WAVPACK: {
                auto *file = dynamic_cast<TagLib::WavPack::File *>(file_.get());
                if (file == nullptr) break;
                if (typeName == "ID3V1") { if (auto *tag = file->ID3v1Tag(create)) return tag; break; }
                if (typeName == "APE_V2") { if (auto *tag = file->APETag(create)) return tag; break; }
                break;
            }
            case Format::WAV: {
                auto *file = dynamic_cast<TagLib::RIFF::WAV::File *>(file_.get());
                if (file == nullptr) break;
                if (typeName == "ID3V2") return file->ID3v2Tag();
                if (typeName == "RIFF_INFO") return file->InfoTag();
                break;
            }
            case Format::AIFF: {
                auto *file = dynamic_cast<TagLib::RIFF::AIFF::File *>(file_.get());
                if (file != nullptr && typeName == "ID3V2") return file->tag();
                break;
            }
            case Format::MP4:
            case Format::ASF:
            case Format::DSF:
            case Format::OGG_OPUS:
            case Format::OGG_VORBIS:
            case Format::OGG_FLAC:
            case Format::OGG_SPEEX:
                if (file_->tag() != nullptr) return file_->tag();
                break;
            case Format::SHORTEN:
                break;
        }

        throw NativeFailure(kInvalidArgument, operation,
                create
                    ? "TagLib could not create the requested tag family."
                    : "The requested tag family is not present in the parsed file.");
    }

    TagLib::Tag *tagForTypeIfPresent(
            const std::string &typeName,
            const char *operation
    ) {
        const std::vector<std::string> available = availableTagTypes();
        if (std::find(available.begin(), available.end(), typeName) == available.end()) {
            throw NativeFailure(kInvalidArgument, operation,
                    "The requested tag family is not available for the detected format.");
        }
        if (typeName == "XIPH_COMMENT" && format_ == Format::OGG_FLAC) {
            auto *oggFlac = dynamic_cast<TagLib::Ogg::FLAC::File *>(file_.get());
            if (oggFlac == nullptr || !oggFlac->hasXiphComment()) {
                verifyStream(operation);
                return nullptr;
            }
        }
        try {
            return tagForType(typeName, false, operation);
        } catch (const NativeFailure &) {
            return nullptr;
        }
    }

    std::vector<NativeId3v2FrameRecord> id3v2Frames() {
        ensureOpen("id3v2Frames");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("id3v2Frames");
        TagLib::ID3v2::Tag *tag = id3v2TagIfPresent();
        if (tag == nullptr) return {};
        std::vector<NativeId3v2FrameRecord> result;
        uint64_t totalBytes = 0U;
        const auto &frames = tag->frameList();
        if (static_cast<uint64_t>(frames.size()) > maxTextFields_) {
            throw NativeFailure(kResourceLimit, "id3v2Frames",
                    "The ID3v2 frame count exceeds the session metadata item budget.", 0,
                    "maxTextFields", static_cast<jlong>(frames.size()),
                    static_cast<jlong>(maxTextFields_));
        }
        result.reserve(static_cast<size_t>(frames.size()));
        jint index = 0;
        for (const TagLib::ID3v2::Frame *frame : frames) {
            if (frame == nullptr || frame->header() == nullptr) {
                ++index;
                continue;
            }
            const uint64_t parsedSize = static_cast<uint64_t>(frame->size())
                    + static_cast<uint64_t>(frame->headerSize());
            if (parsedSize > maxMetadataBytes_
                    || parsedSize > maxMetadataBytes_ - std::min(totalBytes, maxMetadataBytes_)) {
                throw NativeFailure(kResourceLimit, "id3v2Frames",
                        "The parsed ID3v2 frame snapshots exceed the session metadata budget.", 0,
                        "maxMetadataBytes", static_cast<jlong>(totalBytes + parsedSize),
                        static_cast<jlong>(maxMetadataBytes_));
            }
            TagLib::ByteVector rendered = frame->render();
            const uint64_t size = static_cast<uint64_t>(rendered.size());
            if (size > maxMetadataBytes_
                    || size > maxMetadataBytes_ - std::min(totalBytes, maxMetadataBytes_)) {
                throw NativeFailure(kResourceLimit, "id3v2Frames",
                        "The rendered ID3v2 frame snapshots exceed the session metadata budget.", 0,
                        "maxMetadataBytes", static_cast<jlong>(totalBytes + size),
                        static_cast<jlong>(maxMetadataBytes_));
            }
            totalBytes += size;
            const TagLib::ByteVector id = frame->frameID();
            NativeId3v2FrameRecord record;
            record.index = index++;
            record.frameId = TagLib::String(id, TagLib::String::Latin1).to8Bit(true);
            record.dataSizeBytes = static_cast<jint>(frame->size());
            record.headerSizeBytes = static_cast<jint>(frame->headerSize());
            record.readOnly = frame->header()->readOnly();
            record.tagAlterPreservation = frame->header()->tagAlterPreservation();
            record.fileAlterPreservation = frame->header()->fileAlterPreservation();
            record.groupingIdentity = frame->header()->groupingIdentity();
            record.compression = frame->header()->compression();
            record.encryption = frame->header()->encryption();
            record.unsynchronisation = frame->header()->unsynchronisation();
            record.dataLengthIndicator = frame->header()->dataLengthIndicator();
            record.frameData = std::move(rendered);
            result.push_back(std::move(record));
        }
        verifyBudgetState("id3v2Frames");
        verifyStream("id3v2Frames");
        return result;
    }

    void addId3v2Frame(const TagLib::ByteVector &data) {
        ensureWritable("addId3v2Frame");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("addId3v2Frame");
        TagLib::ID3v2::Tag *tag = id3v2TagIfPresent();
        if (tag == nullptr || tag->header() == nullptr) {
            throw NativeFailure(kInvalidArgument, "addId3v2Frame",
                    "An existing ID3v2.3 or ID3v2.4 tag is required before adding frames.");
        }
        if (tag->header()->majorVersion() != 3U && tag->header()->majorVersion() != 4U) {
            throw NativeFailure(kSaveRejected, "addId3v2Frame",
                    "Frame mutation is supported only for parsed ID3v2.3 and ID3v2.4 tags.");
        }
        if (static_cast<uint64_t>(tag->frameList().size()) >= maxTextFields_) {
            throw NativeFailure(kResourceLimit, "addId3v2Frame",
                    "Adding this frame would exceed the session frame-count budget.", 0,
                    "maxTextFields", static_cast<jlong>(tag->frameList().size() + 1),
                    static_cast<jlong>(maxTextFields_));
        }
        uint64_t existingBytes = 0U;
        for (const TagLib::ID3v2::Frame *existing : tag->frameList()) {
            const uint64_t existingSize = static_cast<uint64_t>(existing->size())
                    + static_cast<uint64_t>(existing->headerSize());
            if (existingSize > maxMetadataBytes_
                    - std::min(existingBytes, maxMetadataBytes_)) {
                throw NativeFailure(kResourceLimit, "addId3v2Frame",
                        "The existing ID3v2 frames exceed the session metadata budget.");
            }
            existingBytes += existingSize;
        }
        if (data.size() > maxMetadataBytes_
                - std::min(existingBytes, maxMetadataBytes_)) {
            throw NativeFailure(kResourceLimit, "addId3v2Frame",
                    "Adding this frame would exceed the session metadata budget.", 0,
                    "maxMetadataBytes", static_cast<jlong>(existingBytes + data.size()),
                    static_cast<jlong>(maxMetadataBytes_));
        }
        const TagLib::ID3v2::Frame::Header rawHeader(data, tag->header()->majorVersion());
        const uint64_t rawRepresentationSize = static_cast<uint64_t>(rawHeader.size())
                + static_cast<uint64_t>(rawHeader.frameSize());
        if (rawRepresentationSize != static_cast<uint64_t>(data.size())) {
            throw NativeFailure(kInvalidArgument, "addId3v2Frame",
                    "The supplied bytes must contain exactly one complete ID3v2 frame.");
        }
        std::unique_ptr<TagLib::ID3v2::Frame> frame(
                TagLib::ID3v2::FrameFactory::instance()->createFrame(data, tag->header()));
        if (!frame || frame->frameID().size() != 4U || frame->header() == nullptr) {
            throw NativeFailure(kInvalidArgument, "addId3v2Frame",
                    "TagLib could not parse a valid four-character ID3v2 frame from the supplied bytes.");
        }
        verifyBudgetState("addId3v2Frame");
        const uint64_t parsedFrameSize = static_cast<uint64_t>(frame->size())
                + static_cast<uint64_t>(frame->headerSize());
        if (parsedFrameSize > maxMetadataBytes_
                - std::min(existingBytes, maxMetadataBytes_)) {
            throw NativeFailure(kResourceLimit, "addId3v2Frame",
                    "The parsed frame would exceed the session metadata budget.");
        }
        saved_ = false;
        try {
            tag->addFrame(frame.release());
            verifyStream("addId3v2Frame");
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    void replaceId3v2Frame(jint index, const TagLib::ByteVector &data) {
        ensureWritable("replaceId3v2Frame");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("replaceId3v2Frame");
        if (index < 0) {
            throw NativeFailure(kInvalidArgument, "replaceId3v2Frame",
                    "The frame index must not be negative.");
        }
        TagLib::ID3v2::Tag *tag = id3v2TagIfPresent();
        if (tag == nullptr || tag->header() == nullptr
                || (tag->header()->majorVersion() != 3U && tag->header()->majorVersion() != 4U)) {
            throw NativeFailure(kInvalidArgument, "replaceId3v2Frame",
                    "An existing ID3v2.3 or ID3v2.4 tag is required before replacing frames.");
        }
        const TagLib::ID3v2::Frame::Header rawHeader(data, tag->header()->majorVersion());
        const uint64_t rawRepresentationSize = static_cast<uint64_t>(rawHeader.size())
                + static_cast<uint64_t>(rawHeader.frameSize());
        if (rawRepresentationSize != static_cast<uint64_t>(data.size())) {
            throw NativeFailure(kInvalidArgument, "replaceId3v2Frame",
                    "The supplied bytes must contain exactly one complete ID3v2 frame.");
        }
        std::unique_ptr<TagLib::ID3v2::Frame> replacement(
                TagLib::ID3v2::FrameFactory::instance()->createFrame(data, tag->header()));
        if (!replacement || replacement->frameID().size() != 4U
                || replacement->header() == nullptr) {
            throw NativeFailure(kInvalidArgument, "replaceId3v2Frame",
                    "TagLib could not parse a valid four-character ID3v2 frame from the supplied bytes.");
        }
        verifyBudgetState("replaceId3v2Frame");
        std::vector<TagLib::ID3v2::Frame *> ordered;
        ordered.reserve(static_cast<size_t>(tag->frameList().size()));
        jint current = 0;
        TagLib::ID3v2::Frame *target = nullptr;
        for (TagLib::ID3v2::Frame *frame : tag->frameList()) {
            if (current++ == index) target = frame;
            ordered.push_back(frame);
        }
        if (target == nullptr) {
            throw NativeFailure(kInvalidArgument, "replaceId3v2Frame",
                    "No ID3v2 frame exists at the requested index.");
        }
        uint64_t retainedBytes = 0U;
        for (TagLib::ID3v2::Frame *existing : ordered) {
            if (existing == target) continue;
            const uint64_t existingSize = static_cast<uint64_t>(existing->size())
                    + static_cast<uint64_t>(existing->headerSize());
            if (existingSize > maxMetadataBytes_
                    - std::min(retainedBytes, maxMetadataBytes_)) {
                throw NativeFailure(kResourceLimit, "replaceId3v2Frame",
                        "The remaining ID3v2 frames exceed the session metadata budget.");
            }
            retainedBytes += existingSize;
        }
        const uint64_t replacementSize = static_cast<uint64_t>(replacement->size())
                + static_cast<uint64_t>(replacement->headerSize());
        if (replacementSize > maxMetadataBytes_
                - std::min(retainedBytes, maxMetadataBytes_)) {
            throw NativeFailure(kResourceLimit, "replaceId3v2Frame",
                    "Replacing this frame would exceed the session metadata budget.");
        }
        const std::vector<TagLib::ID3v2::Frame *> original(ordered);
        ordered[static_cast<size_t>(index)] = replacement.get();
        saved_ = false;
        try {
            for (TagLib::ID3v2::Frame *frame : original) tag->removeFrame(frame, false);
            for (TagLib::ID3v2::Frame *frame : ordered) {
                if (frame == replacement.get()) tag->addFrame(replacement.release());
                else tag->addFrame(frame);
            }
            verifyStream("replaceId3v2Frame");
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    void removeId3v2Frame(jint index) {
        ensureWritable("removeId3v2Frame");
        if (index < 0) {
            throw NativeFailure(kInvalidArgument, "removeId3v2Frame",
                    "The frame index must not be negative.");
        }
        TagLib::ID3v2::Tag *tag = id3v2TagIfPresent();
        if (tag == nullptr || tag->header() == nullptr
                || (tag->header()->majorVersion() != 3U && tag->header()->majorVersion() != 4U)) {
            throw NativeFailure(kInvalidArgument, "removeId3v2Frame",
                    "An existing ID3v2.3 or ID3v2.4 tag is required before removing frames.");
        }
        jint current = 0;
        TagLib::ID3v2::Frame *target = nullptr;
        for (TagLib::ID3v2::Frame *frame : tag->frameList()) {
            if (current++ == index) { target = frame; break; }
        }
        if (target == nullptr) {
            throw NativeFailure(kInvalidArgument, "removeId3v2Frame",
                    "No ID3v2 frame exists at the requested index.");
        }
        saved_ = false;
        try {
            tag->removeFrame(target);
            verifyStream("removeId3v2Frame");
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    void removeId3v2Frames(const std::string &frameId) {
        ensureWritable("removeId3v2Frames");
        if (frameId.size() != 4U) {
            throw NativeFailure(kInvalidArgument, "removeId3v2Frames",
                    "The ID3v2 frame ID must contain exactly four characters.");
        }
        TagLib::ID3v2::Tag *tag = id3v2TagIfPresent();
        if (tag == nullptr || tag->header() == nullptr
                || (tag->header()->majorVersion() != 3U && tag->header()->majorVersion() != 4U)) {
            throw NativeFailure(kInvalidArgument, "removeId3v2Frames",
                    "An existing ID3v2.3 or ID3v2.4 tag is required before removing frames.");
        }
        const TagLib::ByteVector id(frameId.data(), static_cast<unsigned int>(frameId.size()));
        if (tag->frameList(id).isEmpty()) return;
        saved_ = false;
        try {
            tag->removeFrames(id);
            verifyStream("removeId3v2Frames");
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    std::vector<jint> id3v1TagInfo() {
        ensureOpen("id3v1TagInfo");
        const std::vector<std::string> available = availableTagTypes();
        if (std::find(available.begin(), available.end(), "ID3V1") == available.end()) {
            return {};
        }
        TagLib::Tag *genericTag = tagForTypeIfPresent("ID3V1", "id3v1TagInfo");
        auto *tag = dynamic_cast<TagLib::ID3v1::Tag *>(genericTag);
        if (tag == nullptr) return {};
        const jint trackNumber = static_cast<jint>(tag->track());
        verifyStream("id3v1TagInfo");
        return {trackNumber > 0 ? 1 : 0,
                static_cast<jint>(tag->genreNumber()), trackNumber};
    }

    TagLib::ID3v2::Tag *id3v2TagIfPresent() const {
        switch (format_) {
            case Format::MPEG: {
                auto *file = dynamic_cast<TagLib::MPEG::File *>(file_.get());
                return file == nullptr ? nullptr : file->ID3v2Tag(false);
            }
            case Format::FLAC: {
                auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
                return file == nullptr ? nullptr : file->ID3v2Tag(false);
            }
            case Format::WAV: {
                auto *file = dynamic_cast<TagLib::RIFF::WAV::File *>(file_.get());
                if (file == nullptr) return nullptr;
                TagLib::ID3v2::Tag *tag = file->ID3v2Tag();
                return tag != nullptr && (file->hasID3v2Tag() || !tag->isEmpty())
                        ? tag : nullptr;
            }
            case Format::AIFF: {
                auto *file = dynamic_cast<TagLib::RIFF::AIFF::File *>(file_.get());
                if (file == nullptr) return nullptr;
                TagLib::ID3v2::Tag *tag = file->tag();
                return tag != nullptr && (file->hasID3v2Tag() || !tag->isEmpty())
                        ? tag : nullptr;
            }
            case Format::DSF: {
                auto *file = dynamic_cast<TagLib::DSF::File *>(file_.get());
                if (file == nullptr) return nullptr;
                TagLib::ID3v2::Tag *tag = file->tag();
                return tag != nullptr && !tag->isEmpty() ? tag : nullptr;
            }
            case Format::TRUEAUDIO: {
                auto *file = dynamic_cast<TagLib::TrueAudio::File *>(file_.get());
                return file == nullptr ? nullptr : file->ID3v2Tag(false);
            }
            case Format::OGG_OPUS:
            case Format::OGG_VORBIS:
            case Format::OGG_FLAC:
            case Format::MP4:
            case Format::APE:
            case Format::ASF:
            case Format::MPC:
            case Format::OGG_SPEEX:
            case Format::SHORTEN:
            case Format::WAVPACK:
                return nullptr;
        }
        return nullptr;
    }

    bool id3v2TagInfo(NativeId3v2Info *result) {
        ensureOpen("id3v2TagInfo");
        if (result == nullptr) {
            throw NativeFailure(kInvalidArgument, "id3v2TagInfo",
                    "The ID3v2 information destination is invalid.");
        }
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("id3v2TagInfo");
        TagLib::ID3v2::Tag *tag = id3v2TagIfPresent();
        if (tag == nullptr) return false;

        const TagLib::ID3v2::Header *header = tag->header();
        if (header == nullptr) return false;
        result->majorVersion = static_cast<jint>(header->majorVersion());
        result->revisionNumber = static_cast<jint>(header->revisionNumber());
        result->unsynchronisation = header->unsynchronisation();
        result->hasExtendedHeader = header->extendedHeader();
        result->experimentalIndicator = header->experimentalIndicator();
        result->footerPresent = header->footerPresent();
        result->tagSizeBytes = static_cast<jlong>(header->tagSize());
        result->completeTagSizeBytes = static_cast<jlong>(header->completeTagSize());
        if (result->hasExtendedHeader) {
            const TagLib::ID3v2::ExtendedHeader *extended = tag->extendedHeader();
            if (extended != nullptr && extended->size() > 0U) {
                result->extendedHeaderSizeBytes = static_cast<jint>(extended->size());
            }
        } else {
            result->extendedHeaderSizeBytes = 0;
        }

        uint64_t frameBytes = 0U;
        bool paddingReliable = !result->unsynchronisation;
        for (const TagLib::ID3v2::Frame *frame : tag->frameList()) {
            if (frame == nullptr) continue;
            if (result->frameIdsInOrder.size() >= maxTextFields_) {
                throw NativeFailure(kResourceLimit, "id3v2TagInfo",
                        "The ID3v2 frame list exceeds the session metadata item budget.", 0,
                        "maxTextFields", static_cast<jlong>(result->frameIdsInOrder.size() + 1U),
                        static_cast<jlong>(maxTextFields_));
            }
            const TagLib::ByteVector frameId = frame->frameID();
            result->frameIdsInOrder.push_back(
                    TagLib::String(frameId, TagLib::String::Latin1).to8Bit(true));
            if (frame->header()->unsynchronisation()
                    || frame->header()->version() != header->majorVersion()) {
                paddingReliable = false;
            }
            const uint64_t frameSize = static_cast<uint64_t>(frame->size())
                    + static_cast<uint64_t>(frame->headerSize());
            if (frameSize > std::numeric_limits<uint64_t>::max() - frameBytes) {
                frameBytes = std::numeric_limits<uint64_t>::max();
            } else {
                frameBytes += frameSize;
            }
        }

        const uint64_t extendedBytes = result->extendedHeaderSizeBytes < 0
                ? std::numeric_limits<uint64_t>::max()
                : static_cast<uint64_t>(result->extendedHeaderSizeBytes);
        const uint64_t declaredBody = static_cast<uint64_t>(header->tagSize());
        if (paddingReliable && extendedBytes <= declaredBody
                && frameBytes <= declaredBody - extendedBytes) {
            result->paddingBytes = static_cast<jlong>(declaredBody - extendedBytes - frameBytes);
        }
        verifyStream("id3v2TagInfo");
        return true;
    }

    void setId3v1GenreNumber(jint genreNumber) {
        ensureWritable("setId3v1GenreNumber");
        if (genreNumber < 0 || genreNumber > 255) {
            throw NativeFailure(kInvalidArgument, "setId3v1GenreNumber",
                    "The ID3v1 genre number must be between 0 and 255.");
        }
        auto *tag = dynamic_cast<TagLib::ID3v1::Tag *>(
                tagForType("ID3V1", false, "setId3v1GenreNumber"));
        if (tag == nullptr) {
            throw NativeFailure(kInvalidArgument, "setId3v1GenreNumber",
                    "An ID3v1 tag must exist before its genre number can be changed.");
        }
        saved_ = false;
        try {
            tag->setGenreNumber(static_cast<unsigned int>(genreNumber));
            verifyStream("setId3v1GenreNumber");
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    NativeTagFamilyRecord tagFamilySnapshot(
            const std::string &typeName,
            const char *operation
    ) {
        ensureOpen(operation);
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState(operation);
        NativeTagFamilyRecord record;
        record.typeName = typeName;
        record.presentInSource = std::find(
                sourcePresentTagTypes_.begin(), sourcePresentTagTypes_.end(), typeName
        ) != sourcePresentTagTypes_.end();
        TagLib::Tag *tag = nullptr;
        try {
            tag = tagForType(typeName, false, operation);
        } catch (const NativeFailure &) {
            // A family may be supported but absent; expose an empty snapshot.
        }
        if (tag != nullptr) {
            const TagLib::PropertyMap properties = tag->properties();
            uint64_t totalBytes = 0U;
            uint64_t fieldCount = 0U;
            auto addText = [&](const TagLib::String &value) -> std::string {
                const std::string utf8 = value.to8Bit(true);
                const uint64_t size = static_cast<uint64_t>(utf8.size());
                if (size > maxTextFieldBytes_) {
                    throw NativeFailure(kResourceLimit, operation,
                            "A tag-family text value exceeded maxTextFieldBytes.", 0,
                            "maxTextFieldBytes", static_cast<jlong>(size),
                            static_cast<jlong>(maxTextFieldBytes_));
                }
                if (size > maxMetadataBytes_ - std::min(totalBytes, maxMetadataBytes_)) {
                    const uint64_t attempted = size > std::numeric_limits<uint64_t>::max() - totalBytes
                            ? std::numeric_limits<uint64_t>::max() : totalBytes + size;
                    throw NativeFailure(kResourceLimit, operation,
                            "A tag-family snapshot exceeded maxMetadataBytes.", 0,
                            "maxMetadataBytes", static_cast<jlong>(attempted),
                            static_cast<jlong>(maxMetadataBytes_));
                }
                totalBytes += size;
                if (++fieldCount > maxTextFields_) {
                    throw NativeFailure(kResourceLimit, operation,
                            "A tag-family snapshot exceeded maxTextFields.", 0,
                            "maxTextFields", static_cast<jlong>(fieldCount),
                            static_cast<jlong>(maxTextFields_));
                }
                return utf8;
            };
            for (auto it = properties.cbegin(); it != properties.cend(); ++it) {
                record.metadata.keys.push_back(addText(it->first));
                std::vector<std::string> row;
                for (const TagLib::String &value : it->second) row.push_back(addText(value));
                record.metadata.values.push_back(std::move(row));
            }
            for (const TagLib::String &value : properties.unsupportedData()) {
                record.metadata.unsupported.push_back(addText(value));
            }
            const TagLib::StringList complexKeys = tag->complexPropertyKeys();
            if (static_cast<uint64_t>(complexKeys.size()) > maxContainerItemsPerLevel()) {
                throw NativeFailure(kResourceLimit, operation,
                        "Tag-family complex-property keys exceed maxContainerItemsPerLevel.", 0,
                        "maxContainerItemsPerLevel", static_cast<jlong>(complexKeys.size()),
                        static_cast<jlong>(maxContainerItemsPerLevel()));
            }
            for (const TagLib::String &key : complexKeys) {
                record.complexPropertyKeys.push_back(addText(key));
            }
        }
        verifyStream(operation);
        return record;
    }

    std::vector<NativeTagFamilyRecord> tagFamilySnapshots() {
        ensureOpen("tagSnapshots");
        std::vector<NativeTagFamilyRecord> result;
        const std::vector<std::string> available = availableTagTypes();
        result.reserve(available.size());
        uint64_t totalBytes = 0U;
        uint64_t totalFields = 0U;
        for (const std::string &typeName : available) {
            NativeTagFamilyRecord record = tagFamilySnapshot(typeName, "tagSnapshots");
            auto account = [&](const std::string &value) {
                const uint64_t size = static_cast<uint64_t>(value.size());
                if (size > maxMetadataBytes_ - std::min(totalBytes, maxMetadataBytes_)) {
                    const uint64_t attempted = size > std::numeric_limits<uint64_t>::max() - totalBytes
                            ? std::numeric_limits<uint64_t>::max() : totalBytes + size;
                    throw NativeFailure(kResourceLimit, "tagSnapshots",
                            "The combined tag-family snapshots exceeded maxMetadataBytes.", 0,
                            "maxMetadataBytes", static_cast<jlong>(attempted),
                            static_cast<jlong>(maxMetadataBytes_));
                }
                totalBytes += size;
                if (++totalFields > maxTextFields_) {
                    throw NativeFailure(kResourceLimit, "tagSnapshots",
                            "The combined tag-family snapshots exceeded maxTextFields.", 0,
                            "maxTextFields", static_cast<jlong>(totalFields),
                            static_cast<jlong>(maxTextFields_));
                }
            };
            for (const std::string &key : record.metadata.keys) account(key);
            for (const auto &row : record.metadata.values) for (const std::string &value : row) account(value);
            for (const std::string &value : record.metadata.unsupported) account(value);
            for (const std::string &value : record.complexPropertyKeys) account(value);
            result.push_back(std::move(record));
        }
        return result;
    }

    TagLib::PropertyMap mutateTagProperties(
            const std::string &typeName,
            const char *operation,
            int mode,
            const TagLib::PropertyMap &input,
            const TagLib::StringList &removeKeys = TagLib::StringList()
    ) {
        ensureWritable(operation);
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState(operation);
        TagLib::Tag *tag = tagForType(typeName, false, operation);
        if ((mode == 1 && input.isEmpty()) || (mode == 3 && removeKeys.isEmpty())) {
            return TagLib::PropertyMap();
        }
        auto *id3v1Tag = typeName == "ID3V1"
                ? dynamic_cast<TagLib::ID3v1::Tag *>(tag) : nullptr;
        const unsigned int originalId3v1Genre = id3v1Tag != nullptr
                ? id3v1Tag->genreNumber() : 255U;
        bool explicitlyChangesId3v1Genre = mode == 0;
        if (id3v1Tag != nullptr && mode == 1) {
            for (auto iterator = input.cbegin(); iterator != input.cend(); ++iterator) {
                if (iterator->first.upper() == "GENRE") {
                    explicitlyChangesId3v1Genre = true;
                    break;
                }
            }
        } else if (id3v1Tag != nullptr && mode == 2) {
            for (auto iterator = input.cbegin(); iterator != input.cend(); ++iterator) {
                if (iterator->first.upper() == "GENRE" && !iterator->second.isEmpty()) {
                    explicitlyChangesId3v1Genre = true;
                    break;
                }
            }
        } else if (id3v1Tag != nullptr && mode == 3) {
            for (const TagLib::String &key : removeKeys) {
                if (key.upper() == "GENRE") {
                    explicitlyChangesId3v1Genre = true;
                    break;
                }
            }
        }
        const bool preserveId3v1Genre = id3v1Tag != nullptr
                && !explicitlyChangesId3v1Genre;
        if (mode == 2) {
            bool hasValues = false;
            for (auto it = input.cbegin(); it != input.cend(); ++it) {
                if (!it->second.isEmpty()) { hasValues = true; break; }
            }
            if (!hasValues) return TagLib::PropertyMap();
        }
        TagLib::PropertyMap updated = input;
        if (mode != 0) {
            updated = tag->properties();
            verifyStream(operation);
            if (mode == 1) {
                for (auto it = input.cbegin(); it != input.cend(); ++it) {
                    if (it->second.isEmpty()) updated.erase(it->first);
                    else updated.replace(it->first, it->second);
                }
            } else if (mode == 2) {
                for (auto it = input.cbegin(); it != input.cend(); ++it) {
                    if (!it->second.isEmpty()) updated.insert(it->first, it->second);
                }
            } else if (mode == 3) {
                for (const TagLib::String &key : removeKeys) updated.erase(key);
            }
        }
        validatePropertyMap(updated, operation);
        if (typeName == "ID3V1") {
            validateId3v1PropertyMap(updated, operation);
        }
        saved_ = false;
        try {
            TagLib::PropertyMap unhandled = tag->setProperties(updated);
            if (preserveId3v1Genre) {
                id3v1Tag->setGenreNumber(originalId3v1Genre);
            }
            verifyStream(operation);
            return unhandled;
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    void removeTagUnsupportedProperties(
            const std::string &typeName,
            const TagLib::StringList &keys
    ) {
        ensureWritable("removeTagUnsupportedProperties");
        TagLib::Tag *tag = tagForType(typeName, false, "removeTagUnsupportedProperties");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("removeTagUnsupportedProperties");
        if (keys.isEmpty()) return;
        const TagLib::PropertyMap current = tag->properties();
        verifyStream("removeTagUnsupportedProperties");
        for (const TagLib::String &key : keys) {
            bool found = false;
            for (const TagLib::String &unsupported : current.unsupportedData()) {
                if (unsupported == key) { found = true; break; }
            }
            if (!found) throw NativeFailure(kInvalidArgument, "removeTagUnsupportedProperties",
                    "Every requested identifier must exist in this tag family's unsupported-data snapshot.");
        }
        saved_ = false;
        try {
            tag->removeUnsupportedProperties(keys);
            const TagLib::PropertyMap updated = tag->properties();
            verifyStream("removeTagUnsupportedProperties");
            for (const TagLib::String &key : keys) {
                for (const TagLib::String &unsupported : updated.unsupportedData()) {
                    if (unsupported == key) throw NativeFailure(kNativeException,
                            "removeTagUnsupportedProperties",
                            "TagLib did not remove a requested unsupported metadata entry.");
                }
            }
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    TagLib::StringList tagComplexPropertyKeys(const std::string &typeName) {
        ensureOpen("tagComplexPropertyKeys");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("tagComplexPropertyKeys");
        TagLib::Tag *tag = tagForTypeIfPresent(typeName, "tagComplexPropertyKeys");
        if (tag == nullptr) return TagLib::StringList();
        const TagLib::StringList result = tag->complexPropertyKeys();
        verifyStream("tagComplexPropertyKeys");
        if (static_cast<uint64_t>(result.size()) > maxContainerItemsPerLevel()) {
            throw NativeFailure(kResourceLimit, "tagComplexPropertyKeys",
                    "Tag-family complex-property keys exceed maxContainerItemsPerLevel.", 0,
                    "maxContainerItemsPerLevel", static_cast<jlong>(result.size()),
                    static_cast<jlong>(maxContainerItemsPerLevel()));
        }
        return result;
    }

    TagLib::List<TagLib::VariantMap> tagComplexProperties(
            const std::string &typeName, const TagLib::String &key
    ) {
        ensureOpen("tagComplexProperties");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("tagComplexProperties");
        ensureSupportedComplexKey(key, "tagComplexProperties");
        TagLib::Tag *tag = tagForTypeIfPresent(typeName, "tagComplexProperties");
        if (tag == nullptr) return TagLib::List<TagLib::VariantMap>();
        const TagLib::List<TagLib::VariantMap> result = tag->complexProperties(key);
        verifyStream("tagComplexProperties");
        if (static_cast<uint64_t>(result.size()) > maxContainerItemsPerLevel()) {
            throw NativeFailure(kResourceLimit, "tagComplexProperties",
                    "Tag-family complex-property records exceed maxContainerItemsPerLevel.", 0,
                    "maxContainerItemsPerLevel", static_cast<jlong>(result.size()),
                    static_cast<jlong>(maxContainerItemsPerLevel()));
        }
        if (key.upper() == "PICTURE") {
            validateArtworkRecords(result, "tagComplexProperties");
        }
        return result;
    }

    bool setTagComplexProperties(
            const std::string &typeName,
            const TagLib::String &key,
            const TagLib::List<TagLib::VariantMap> &values
    ) {
        ensureWritable("setTagComplexProperties");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("setTagComplexProperties");
        ensureSupportedComplexKey(key, "setTagComplexProperties");
        TagLib::Tag *tag = tagForType(typeName, false, "setTagComplexProperties");
        validateComplexPropertiesSnapshot(values, *this, "setTagComplexProperties");
        if (key.upper() == "PICTURE") {
            validateArtworkRecords(values, "setTagComplexProperties", true);
        }
        saved_ = false;
        try {
            const bool applied = tag->setComplexProperties(key, values);
            verifyStream("setTagComplexProperties");
            return applied;
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    void createTag(const std::string &typeName) {
        ensureWritable("createTag");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("createTag");
        const std::vector<std::string> available = availableTagTypes();
        if (std::find(available.begin(), available.end(), typeName) == available.end()) {
            throw NativeFailure(kInvalidArgument, "createTag",
                    "The requested tag family is not available for the detected format.");
        }
        if ((format_ == Format::OGG_OPUS || format_ == Format::OGG_VORBIS
                || format_ == Format::OGG_SPEEX) && file_->tag() == nullptr) {
            throw NativeFailure(kInvalidArgument, "createTag",
                    "TagLib 2.3.2 does not expose a public accessor to create a missing Ogg comment before save.");
        }
        try {
            (void) tagForType(typeName, true, "createTag");
            saved_ = false;
            verifyStream("createTag");
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    void stripTag(const std::string &typeName) {
        ensureWritable("stripTag");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("stripTag");
        const std::vector<std::string> strippable = strippableTagTypes();
        if (std::find(strippable.begin(), strippable.end(), typeName) == strippable.end()) {
            throw NativeFailure(kInvalidArgument, "stripTag",
                    "TagLib 2.3.2 does not expose a verified selective strip operation for this tag family.");
        }
        saved_ = false;
        try {
            switch (format_) {
                case Format::MPEG: {
                    auto *file = dynamic_cast<TagLib::MPEG::File *>(file_.get());
                    const int flag = typeName == "ID3V1" ? TagLib::MPEG::File::ID3v1
                            : typeName == "ID3V2" ? TagLib::MPEG::File::ID3v2
                            : TagLib::MPEG::File::APE;
                    if (file == nullptr || !file->strip(flag)) throw std::runtime_error("MPEG strip failed");
                    break;
                }
                case Format::FLAC: {
                    auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
                    const int flag = typeName == "ID3V1" ? TagLib::FLAC::File::ID3v1
                            : typeName == "ID3V2" ? TagLib::FLAC::File::ID3v2
                            : TagLib::FLAC::File::XiphComment;
                    if (file == nullptr) throw std::runtime_error("FLAC strip failed");
                    file->strip(flag);
                    break;
                }
                case Format::APE: {
                    auto *file = dynamic_cast<TagLib::APE::File *>(file_.get());
                    const int flag = typeName == "ID3V1" ? TagLib::APE::File::ID3v1
                            : TagLib::APE::File::APE;
                    if (file == nullptr) throw std::runtime_error("APE strip failed");
                    file->strip(flag);
                    break;
                }
                case Format::MPC: {
                    auto *file = dynamic_cast<TagLib::MPC::File *>(file_.get());
                    const int flag = typeName == "ID3V1" ? TagLib::MPC::File::ID3v1
                            : TagLib::MPC::File::APE;
                    if (file == nullptr) throw std::runtime_error("MPC strip failed");
                    file->strip(flag);
                    break;
                }
                case Format::TRUEAUDIO: {
                    auto *file = dynamic_cast<TagLib::TrueAudio::File *>(file_.get());
                    const int flag = typeName == "ID3V1" ? TagLib::TrueAudio::File::ID3v1
                            : TagLib::TrueAudio::File::ID3v2;
                    if (file == nullptr) throw std::runtime_error("TrueAudio strip failed");
                    file->strip(flag);
                    break;
                }
                case Format::WAVPACK: {
                    auto *file = dynamic_cast<TagLib::WavPack::File *>(file_.get());
                    const int flag = typeName == "ID3V1" ? TagLib::WavPack::File::ID3v1
                            : TagLib::WavPack::File::APE;
                    if (file == nullptr) throw std::runtime_error("WavPack strip failed");
                    file->strip(flag);
                    break;
                }
                case Format::WAV: {
                    auto *file = dynamic_cast<TagLib::RIFF::WAV::File *>(file_.get());
                    const auto flag = typeName == "ID3V2" ? TagLib::RIFF::WAV::File::ID3v2
                            : TagLib::RIFF::WAV::File::Info;
                    if (file == nullptr) throw std::runtime_error("WAV strip failed");
                    file->strip(flag);
                    break;
                }
                case Format::MP4: {
                    auto *file = dynamic_cast<TagLib::MP4::File *>(file_.get());
                    if (file == nullptr || !file->strip(TagLib::MP4::File::MP4)) {
                        throw std::runtime_error("MP4 strip failed");
                    }
                    break;
                }
                case Format::OGG_OPUS:
                case Format::OGG_VORBIS:
                case Format::OGG_FLAC:
                case Format::OGG_SPEEX:
                case Format::ASF:
                case Format::AIFF:
                case Format::DSF:
                case Format::SHORTEN:
                    throw std::runtime_error("Unsupported selective strip operation");
            }
            verifyStream("stripTag");
        } catch (...) {
            writeFailed_ = true;
            throw;
        }
    }

    std::vector<std::string> detectPresentTagTypes() {
        ensureOpen("formatInfo");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        std::vector<std::string> result;

        if (auto *mpeg = dynamic_cast<TagLib::MPEG::File *>(file_.get())) {
            if (mpeg->hasID3v1Tag()) result.emplace_back("ID3V1");
            if (mpeg->hasID3v2Tag()) result.emplace_back("ID3V2");
            if (mpeg->hasAPETag()) result.emplace_back("APE_V2");
        } else if (auto *flac = dynamic_cast<TagLib::FLAC::File *>(file_.get())) {
            if (flac->hasID3v1Tag()) result.emplace_back("ID3V1");
            if (flac->hasID3v2Tag()) result.emplace_back("ID3V2");
            if (flac->hasXiphComment()) result.emplace_back("XIPH_COMMENT");
        } else if (auto *oggFlac = dynamic_cast<TagLib::Ogg::FLAC::File *>(file_.get())) {
            if (oggFlac->hasXiphComment()) {
                result.emplace_back("XIPH_COMMENT");
            }
        } else if (format_ == Format::OGG_OPUS
                || format_ == Format::OGG_VORBIS) {
            if (file_->tag() != nullptr && !file_->tag()->isEmpty()) {
                result.emplace_back("XIPH_COMMENT");
            }
        } else if (auto *ape = dynamic_cast<TagLib::APE::File *>(file_.get())) {
            if (ape->hasID3v1Tag()) result.emplace_back("ID3V1");
            if (ape->hasAPETag()) result.emplace_back("APE_V2");
        } else if (format_ == Format::MP4) {
            if (file_->tag() != nullptr && !file_->tag()->isEmpty()) {
                result.emplace_back("MP4_ITEM_LIST");
            }
        } else if (format_ == Format::ASF) {
            if (file_->tag() != nullptr && !file_->tag()->isEmpty()) {
                result.emplace_back("ASF_TAG");
            }
        } else if (auto *wav = dynamic_cast<TagLib::RIFF::WAV::File *>(file_.get())) {
            if (wav->hasID3v2Tag()) result.emplace_back("ID3V2");
            if (wav->hasInfoTag()) result.emplace_back("RIFF_INFO");
        } else if (auto *aiff = dynamic_cast<TagLib::RIFF::AIFF::File *>(file_.get())) {
            if (aiff->hasID3v2Tag()) result.emplace_back("ID3V2");
        } else if (auto *dsf = dynamic_cast<TagLib::DSF::File *>(file_.get())) {
            if (dsf->tag() != nullptr && !dsf->tag()->isEmpty()) {
                result.emplace_back("ID3V2");
            }
        } else if (auto *trueAudio = dynamic_cast<TagLib::TrueAudio::File *>(file_.get())) {
            if (trueAudio->hasID3v1Tag()) result.emplace_back("ID3V1");
            if (trueAudio->hasID3v2Tag()) result.emplace_back("ID3V2");
        } else if (auto *wavPack = dynamic_cast<TagLib::WavPack::File *>(file_.get())) {
            if (wavPack->hasID3v1Tag()) result.emplace_back("ID3V1");
            if (wavPack->hasAPETag()) result.emplace_back("APE_V2");
        } else if (auto *mpc = dynamic_cast<TagLib::MPC::File *>(file_.get())) {
            if (mpc->hasID3v1Tag()) result.emplace_back("ID3V1");
            if (mpc->hasAPETag()) result.emplace_back("APE_V2");
        } else if (format_ == Format::OGG_SPEEX) {
            if (file_->tag() != nullptr && !file_->tag()->isEmpty()) {
                result.emplace_back("XIPH_COMMENT");
            }
        }

        verifyStream("formatInfo");
        return result;
    }

    NativeSnapshot tagSnapshot() {
        ensureOpen("readTag");
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState("readTag");
        const TagLib::PropertyMap properties = file_->properties();
        verifyStream("readTag");

        NativeSnapshot snapshot;
        uint64_t totalBytes = 0U;
        uint64_t fieldCount = 0U;

        auto addText = [&](const TagLib::String &value) -> std::string {
            const std::string utf8 = value.to8Bit(true);
            if (utf8.size() > maxTextFieldBytes_) {
                throw NativeFailure(
                        kResourceLimit,
                        "readTag",
                        "A metadata text value exceeded maxTextFieldBytes.",
                        0,
                        "maxTextFieldBytes",
                        static_cast<jlong>(utf8.size()),
                        static_cast<jlong>(maxTextFieldBytes_)
                );
            }

            const uint64_t size = static_cast<uint64_t>(utf8.size());
            if (size > maxMetadataBytes_ - std::min(
                    totalBytes,
                    maxMetadataBytes_
            )) {
                const uint64_t attemptedTotal = size > std::numeric_limits<uint64_t>::max() - totalBytes
                        ? std::numeric_limits<uint64_t>::max() : totalBytes + size;
                throw NativeFailure(
                        kResourceLimit,
                        "readTag",
                        "The textual metadata snapshot exceeded maxMetadataBytes.",
                        0,
                        "maxMetadataBytes",
                        static_cast<jlong>(attemptedTotal),
                        static_cast<jlong>(maxMetadataBytes_)
                );
            }

            totalBytes += size;
            ++fieldCount;
            if (fieldCount > maxTextFields_) {
                throw NativeFailure(
                        kResourceLimit,
                        "readTag",
                        "The metadata snapshot exceeded maxTextFields.",
                        0,
                        "maxTextFields",
                        static_cast<jlong>(fieldCount),
                        static_cast<jlong>(maxTextFields_)
                );
            }

            return utf8;
        };

        for (auto iterator = properties.cbegin();
             iterator != properties.cend();
             ++iterator) {
            snapshot.keys.push_back(addText(iterator->first));

            std::vector<std::string> row;
            for (auto value = iterator->second.cbegin();
                 value != iterator->second.cend();
                 ++value) {
                row.push_back(addText(*value));
            }
            snapshot.values.push_back(std::move(row));
        }

        for (auto iterator = properties.unsupportedData().cbegin();
             iterator != properties.unsupportedData().cend();
             ++iterator) {
            snapshot.unsupported.push_back(addText(*iterator));
        }

        verifyStream("readTag");
        return snapshot;
    }

    std::vector<NativeArtworkRecord> artworkSnapshot(
            const char *operation,
            int dataIndex = -1
    ) {
        ensureOpen(operation);
        taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
        taglib_android::ScopedContainerBudget containerScope(containerBudget_);
        verifyBudgetState(operation);

        // TagLib's normalized complex-property API preserves format-specific
        // parsing while giving this bridge one consistent picture contract.
        const TagLib::List<TagLib::VariantMap> pictures =
                complexProperties(TagLib::String("PICTURE"), operation, false);
        verifyStream(operation);

        if (static_cast<uint64_t>(pictures.size()) > maxArtworkCount_) {
            throw NativeFailure(
                    kResourceLimit,
                    operation,
                    "The file contains more embedded pictures than maxArtworkCount.",
                    0,
                    "maxArtworkCount",
                    static_cast<jlong>(pictures.size()),
                    static_cast<jlong>(maxArtworkCount_)
            );
        }

        std::vector<NativeArtworkRecord> result;
        result.reserve(static_cast<size_t>(pictures.size()));
        uint64_t totalBytes = 0U;
        uint64_t totalMetadataBytes = 0U;
        uint64_t artworkTextFields = 0U;

        for (const TagLib::VariantMap &picture : pictures) {
            bool dataValid = false;
            TagLib::ByteVector data = picture.value("data").toByteVector(&dataValid);
            if (!dataValid) {
                throw NativeFailure(
                        kInvalidFile,
                        operation,
                        "TagLib returned an embedded picture without binary data."
                );
            }

            const uint64_t dataSize = static_cast<uint64_t>(data.size());
            if (dataSize > maxArtworkBytes_) {
                throw NativeFailure(
                        kResourceLimit,
                        operation,
                        "An embedded picture exceeded maxArtworkBytes.",
                        0,
                        "maxArtworkBytes",
                        static_cast<jlong>(dataSize),
                        static_cast<jlong>(maxArtworkBytes_)
                );
            }
            if (dataSize > maxTotalArtworkBytes_ - std::min(
                    totalBytes,
                    maxTotalArtworkBytes_
            )) {
                const uint64_t attemptedTotal = dataSize > std::numeric_limits<uint64_t>::max() - totalBytes
                        ? std::numeric_limits<uint64_t>::max() : totalBytes + dataSize;
                throw NativeFailure(
                        kResourceLimit,
                        operation,
                        "Embedded pictures exceeded maxTotalArtworkBytes.",
                        0,
                        "maxTotalArtworkBytes",
                        static_cast<jlong>(attemptedTotal),
                        static_cast<jlong>(maxTotalArtworkBytes_)
                );
            }
            totalBytes += dataSize;
            if (dataSize > maxMetadataBytes_ - std::min(
                    totalMetadataBytes,
                    maxMetadataBytes_
            )) {
                throw NativeFailure(kResourceLimit, operation,
                        "Artwork payloads exceed maxMetadataBytes.", 0,
                        "maxMetadataBytes", static_cast<jlong>(totalMetadataBytes + dataSize),
                        static_cast<jlong>(maxMetadataBytes_));
            }
            totalMetadataBytes += dataSize;

            NativeArtworkRecord record;
            record.sizeBytes = dataSize;
            if (static_cast<int>(result.size()) == dataIndex) {
                record.data = std::move(data);
            }

            bool valueValid = false;
            const TagLib::String mimeType =
                    picture.value("mimeType").toString(&valueValid);
            if (valueValid) {
                record.mimeType = mimeType.to8Bit(true);
            }
            const TagLib::String description =
                    picture.value("description").toString(&valueValid);
            if (valueValid) {
                record.description = description.to8Bit(true);
            }
            const TagLib::String pictureType =
                    picture.value("pictureType").toString(&valueValid);
            if (valueValid) {
                record.pictureType = pictureType.to8Bit(true);
            }

            auto readDimension = [&](const char *key) -> int {
                bool valid = false;
                const int value = picture.value(key).toInt(&valid);
                return valid && value > 0 ? value : 0;
            };
            record.width = readDimension("width");
            record.height = readDimension("height");
            record.colorDepth = readDimension("colorDepth");
            record.numberOfColors = readDimension("numColors");

            for (const std::string *text : {
                    &record.mimeType, &record.description, &record.pictureType
            }) {
                ++artworkTextFields;
                if (artworkTextFields > maxTextFields_) {
                    throw NativeFailure(kResourceLimit, operation,
                            "Artwork metadata exceeds maxTextFields.", 0,
                            "maxTextFields", static_cast<jlong>(artworkTextFields),
                            static_cast<jlong>(maxTextFields_));
                }
                const uint64_t textBytes = static_cast<uint64_t>(text->size());
                if (textBytes > maxMetadataBytes_ - std::min(
                        totalMetadataBytes,
                        maxMetadataBytes_
                )) {
                    const uint64_t attempted = textBytes > std::numeric_limits<uint64_t>::max()
                            - totalMetadataBytes
                            ? std::numeric_limits<uint64_t>::max()
                            : totalMetadataBytes + textBytes;
                    throw NativeFailure(kResourceLimit, operation,
                            "Artwork metadata exceeds maxMetadataBytes.", 0,
                            "maxMetadataBytes", static_cast<jlong>(attempted),
                            static_cast<jlong>(maxMetadataBytes_));
                }
                totalMetadataBytes += textBytes;
            }

            const auto textWithinLimit = [&](const std::string &value) {
                return value.size() <= maxTextFieldBytes_;
            };
            if (record.mimeType.size() > maxArtworkMimeBytes_
                    || record.description.size() > maxArtworkDescriptionBytes_) {
                const bool mimeExceeded = record.mimeType.size() > maxArtworkMimeBytes_;
                const size_t actual = mimeExceeded
                        ? record.mimeType.size() : record.description.size();
                const uint64_t maximum = mimeExceeded
                        ? maxArtworkMimeBytes_ : maxArtworkDescriptionBytes_;
                const char *resource = mimeExceeded
                        ? "maxArtworkMimeBytes" : "maxArtworkDescriptionBytes";
                throw NativeFailure(kResourceLimit, operation,
                        mimeExceeded
                                ? "Embedded picture MIME type exceeded maxArtworkMimeBytes."
                                : "Embedded picture description exceeded maxArtworkDescriptionBytes.",
                        0, resource, static_cast<jlong>(actual), static_cast<jlong>(maximum));
            }
            if (!textWithinLimit(record.mimeType)
                    || !textWithinLimit(record.description)
                    || !textWithinLimit(record.pictureType)) {
                throw NativeFailure(
                        kResourceLimit,
                        operation,
                        "Embedded picture metadata exceeded maxTextFieldBytes.",
                        0,
                        "maxTextFieldBytes",
                        static_cast<jlong>(std::max({record.mimeType.size(), record.description.size(), record.pictureType.size()})),
                        static_cast<jlong>(maxTextFieldBytes_)
                );
            }

            result.push_back(std::move(record));
        }

        verifyStream(operation);
        return result;
    }

    jint closeResources() {
        if (closed_) {
            return 0;
        }
        closed_ = true;

        // TagLib::File borrows IOStream; destroy the parser before either
        // descriptor. The source descriptor is retained only for identity checks.
        file_.reset();

        int firstCloseError = 0;
        if (stream_ != nullptr) {
            firstCloseError = stream_->closeDescriptor();
            stream_.reset();
        }

        if (sourceDescriptor_.get() >= 0) {
            const int descriptor = sourceDescriptor_.release();
            if (::close(descriptor) != 0 && firstCloseError == 0) {
                firstCloseError = errno;
            }
        }

        return static_cast<jint>(firstCloseError);
    }

private:
    static void validateId3v1PropertyMap(
            const TagLib::PropertyMap &properties,
            const char *operation
    ) {
        TagLib::PropertyMap normalized = properties;
        normalized.removeEmpty();
        for (auto iterator = normalized.cbegin(); iterator != normalized.cend(); ++iterator) {
            if (iterator->second.isEmpty()) continue;
            const TagLib::String key = iterator->first.upper();
            const TagLib::String &value = iterator->second.front();

            uint64_t maximumBytes = 0U;
            if (key == "TITLE" || key == "ARTIST" || key == "ALBUM") {
                maximumBytes = 30U;
            } else if (key == "COMMENT") {
                maximumBytes = 28U;
            } else if (key == "DATE") {
                maximumBytes = 4U;
            } else if (key == "TRACKNUMBER") {
                maximumBytes = 3U;
            } else if (key == "GENRE") {
                maximumBytes = 1U;
            } else {
                continue;
            }

            if (key == "DATE" || key == "TRACKNUMBER") {
                const std::string numeric = value.to8Bit(true);
                if (numeric.empty() || numeric.size() > maximumBytes
                        || !std::all_of(numeric.begin(), numeric.end(), [](unsigned char c) {
                            return c >= '0' && c <= '9';
                        })) {
                    throw NativeFailure(kInvalidArgument, operation,
                            key.to8Bit(true) + " must contain only decimal digits within its ID3v1 field width.");
                }
                bool converted = false;
                const int number = value.toInt(&converted);
                const bool valid = key == "DATE"
                        ? converted && number >= 0 && number <= 9999
                        : converted && number >= 1 && number <= 255;
                if (!valid) {
                    throw NativeFailure(kInvalidArgument, operation,
                            key.to8Bit(true) + (key == "DATE"
                                    ? " must be between 0 and 9999."
                                    : " must be between 1 and 255."));
                }
                continue;
            }

            if (key == "GENRE") {
                if (TagLib::ID3v1::genreIndex(value) == 255) {
                    throw NativeFailure(kInvalidArgument, operation,
                            "ID3v1 GENRE must use a canonical, case-sensitive TagLib genre name; use the numeric genre API for raw values.");
                }
                continue;
            }

            if (!value.isLatin1()) {
                throw NativeFailure(kInvalidArgument, operation,
                        key.to8Bit(true) + " must be representable in ISO-8859-1.");
            }
            const uint64_t byteCount = static_cast<uint64_t>(
                    value.data(TagLib::String::Latin1).size());
            if (byteCount > maximumBytes) {
                throw NativeFailure(kInvalidArgument, operation,
                        key.to8Bit(true) + " exceeds its ID3v1 byte limit.");
            }
        }
    }

    static uint64_t saturatedMetricSum(uint64_t left, uint64_t right) {
        return right > std::numeric_limits<uint64_t>::max() - left
                ? std::numeric_limits<uint64_t>::max() : left + right;
    }

    std::mutex mutex_;
    // The parser borrows the stream; the source descriptor remains separate
    // and read-only for source identity checks.
    ScopedFd sourceDescriptor_;
    // Declaration order is intentional: the parser is destroyed before stream.
    std::unique_ptr<taglib_android::CheckedFdIOStream> stream_;
    std::unique_ptr<TagLib::File> file_;
    Format format_;
    struct stat initialStatus_;
    uint64_t maxMetadataBytes_;
    uint64_t maxTextFieldBytes_;
    uint64_t maxTextFields_;
    uint64_t maxArtworkBytes_;
    uint64_t maxArtworkCount_;
    uint64_t maxTotalArtworkBytes_;
    uint64_t maxArtworkMimeBytes_;
    uint64_t maxArtworkDescriptionBytes_;
    taglib_android::ContainerBudgetState containerBudget_;
    taglib_android::CompressionBudgetState compressionBudget_;
    taglib_android::ScanBudgetLimits scanLimits_;
    size_t maxSingleReadBytes_;
    bool saved_;
    uint64_t streamBytesReadBase_;
    uint64_t streamReadCallsBase_;
    uint64_t streamSeekCallsBase_;
    uint64_t artworkCount_;
    uint64_t artworkBytesTransferred_;
    bool contentPublished_;
    struct stat contentPublicationStatus_;
    bool writeFailed_;
    bool closed_;
    mutable bool oggPageCacheValid_ = false;
    mutable std::vector<NativeOggPageRecord> oggPageCache_;
    mutable std::vector<NativeOggStreamRecord> oggStreamCache_;
    std::vector<std::string> sourcePresentTagTypes_;
};

void validateMetadataText(
        const std::string &value,
        const char *fieldName,
        const char *operation,
        const NativeSession &session,
        uint64_t *totalBytes,
        uint64_t *fieldCount
) {
    const uint64_t size = static_cast<uint64_t>(value.size());
    if (size > session.maxTextFieldBytes()) {
        throw NativeFailure(
                kResourceLimit,
                operation,
                std::string(fieldName) + " exceeds maxTextFieldBytes.",
                0,
                "maxTextFieldBytes",
                static_cast<jlong>(size),
                static_cast<jlong>(session.maxTextFieldBytes())
        );
    }
    if (size > session.maxMetadataBytes() - std::min(
            *totalBytes,
            session.maxMetadataBytes()
    )) {
        const uint64_t attempted = size > std::numeric_limits<uint64_t>::max() - *totalBytes
                ? std::numeric_limits<uint64_t>::max() : *totalBytes + size;
        throw NativeFailure(
                kResourceLimit,
                operation,
                "The metadata input exceeds maxMetadataBytes.",
                0,
                "maxMetadataBytes",
                static_cast<jlong>(attempted),
                static_cast<jlong>(session.maxMetadataBytes())
        );
    }
    *totalBytes += size;
    ++(*fieldCount);
    if (*fieldCount > session.maxTextFields()) {
        throw NativeFailure(
                kResourceLimit,
                operation,
                "The metadata input exceeds maxTextFields.",
                0,
                "maxTextFields",
                static_cast<jlong>(*fieldCount),
                static_cast<jlong>(session.maxTextFields())
        );
    }
}

struct ComplexTransportBudget final {
    uint64_t totalBytes = 0U;
    uint64_t textFields = 0U;
    uint64_t totalItems = 0U;

    void addText(
            const std::string &value,
            const char *fieldName,
            const char *operation,
            const NativeSession &session
    ) {
        if (value.find('\0') != std::string::npos) {
            throw NativeFailure(kInvalidArgument, operation,
                    std::string(fieldName) + " must not contain a NUL character.");
        }
        validateMetadataText(value, fieldName, operation, session, &totalBytes, &textFields);
    }

    void addBytes(
            uint64_t count,
            const char *operation,
            const NativeSession &session
    ) {
        if (count > session.maxMetadataBytes() - std::min(totalBytes, session.maxMetadataBytes())) {
            const uint64_t attempted = count > std::numeric_limits<uint64_t>::max() - totalBytes
                    ? std::numeric_limits<uint64_t>::max() : totalBytes + count;
            throw NativeFailure(kResourceLimit, operation,
                    "Complex-property binary data exceeds maxMetadataBytes.", 0,
                    "maxMetadataBytes", static_cast<jlong>(attempted),
                    static_cast<jlong>(session.maxMetadataBytes()));
        }
        totalBytes += count;
    }

    void addItems(
            uint64_t count,
            unsigned int depth,
            const char *operation,
            const NativeSession &session
    ) {
        if (depth > session.maxContainerDepth()) {
            throw NativeFailure(kResourceLimit, operation,
                    "Complex-property data exceeds maxContainerDepth.", 0,
                    "maxContainerDepth", static_cast<jlong>(depth),
                    static_cast<jlong>(session.maxContainerDepth()));
        }
        if (count > session.maxContainerItemsPerLevel()) {
            throw NativeFailure(kResourceLimit, operation,
                    "A complex-property container exceeds maxContainerItemsPerLevel.", 0,
                    "maxContainerItemsPerLevel", static_cast<jlong>(count),
                    static_cast<jlong>(session.maxContainerItemsPerLevel()));
        }
        if (count > session.maxTotalContainerItems() - std::min(
                totalItems, static_cast<uint64_t>(session.maxTotalContainerItems()))) {
            const uint64_t attempted = count > std::numeric_limits<uint64_t>::max() - totalItems
                    ? std::numeric_limits<uint64_t>::max() : totalItems + count;
            throw NativeFailure(kResourceLimit, operation,
                    "Complex-property data exceeds maxTotalContainerItems.", 0,
                    "maxTotalContainerItems", static_cast<jlong>(attempted),
                    static_cast<jlong>(session.maxTotalContainerItems()));
        }
        totalItems += count;
    }
};

TagLib::Variant readNativeComplexValue(
        JNIEnv *environment,
        jobject object,
        const NativeSession &session,
        ComplexTransportBudget *budget,
        unsigned int depth,
        const char *operation
);

TagLib::VariantMap readNativeComplexProperty(
        JNIEnv *environment,
        jobject object,
        const NativeSession &session,
        ComplexTransportBudget *budget,
        const char *operation
) {
    if (object == nullptr) {
        throw NativeFailure(kInvalidArgument, operation, "A complex-property map must not be null.");
    }
    jclass type = environment->GetObjectClass(object);
    if (type == nullptr || environment->ExceptionCheck()) {
        throw NativeFailure(kNativeException, operation, "Unable to inspect a complex-property map.");
    }
    jfieldID keysField = environment->GetFieldID(type, "keys", "[Ljava/lang/String;");
    jfieldID valuesField = environment->GetFieldID(type, "values",
            "[Lio/github/jub0h/taglib/android/internal/NativeComplexValue;");
    if (keysField == nullptr || valuesField == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(type);
        throw NativeFailure(kNativeException, operation, "The complex-property map transport is invalid.");
    }
    auto keys = static_cast<jobjectArray>(environment->GetObjectField(object, keysField));
    auto values = static_cast<jobjectArray>(environment->GetObjectField(object, valuesField));
    environment->DeleteLocalRef(type);
    if (keys == nullptr || values == nullptr || environment->ExceptionCheck()) {
        if (keys != nullptr) environment->DeleteLocalRef(keys);
        if (values != nullptr) environment->DeleteLocalRef(values);
        throw NativeFailure(kInvalidArgument, operation, "Complex-property map arrays must not be null.");
    }
    const jsize keyCount = environment->GetArrayLength(keys);
    const jsize valueCount = environment->GetArrayLength(values);
    if (keyCount != valueCount || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(keys);
        environment->DeleteLocalRef(values);
        throw NativeFailure(kInvalidArgument, operation, "Complex-property map keys and values must match.");
    }
    budget->addItems(static_cast<uint64_t>(keyCount), 2U, operation, session);
    TagLib::VariantMap result;
    std::unordered_set<std::string> uniqueKeys;
    for (jsize index = 0; index < keyCount; ++index) {
        auto keyObject = static_cast<jstring>(environment->GetObjectArrayElement(keys, index));
        jobject valueObject = environment->GetObjectArrayElement(values, index);
        if (environment->ExceptionCheck()) {
            if (keyObject != nullptr) environment->DeleteLocalRef(keyObject);
            if (valueObject != nullptr) environment->DeleteLocalRef(valueObject);
            environment->DeleteLocalRef(keys);
            environment->DeleteLocalRef(values);
            throw NativeFailure(kNativeException, operation, "Unable to read a complex-property map entry.");
        }
        std::string keyUtf8;
        try {
            keyUtf8 = readJavaString(environment, keyObject, "A complex-property map key",
                    operation, session.maxTextFieldBytes());
            budget->addText(keyUtf8, "A complex-property map key", operation, session);
            if (!uniqueKeys.insert(keyUtf8).second) {
                throw NativeFailure(kInvalidArgument, operation,
                        "Complex-property map keys must be unique.");
            }
            const TagLib::String key(keyUtf8, TagLib::String::UTF8);
            const TagLib::Variant value = readNativeComplexValue(
                    environment, valueObject, session, budget, 3U, operation);
            result.insert(key, value);
        } catch (...) {
            if (keyObject != nullptr) environment->DeleteLocalRef(keyObject);
            if (valueObject != nullptr) environment->DeleteLocalRef(valueObject);
            environment->DeleteLocalRef(keys);
            environment->DeleteLocalRef(values);
            throw;
        }
        if (keyObject != nullptr) environment->DeleteLocalRef(keyObject);
        if (valueObject != nullptr) environment->DeleteLocalRef(valueObject);
    }
    environment->DeleteLocalRef(keys);
    environment->DeleteLocalRef(values);
    return result;
}

TagLib::Variant readNativeComplexValue(
        JNIEnv *environment,
        jobject object,
        const NativeSession &session,
        ComplexTransportBudget *budget,
        unsigned int depth,
        const char *operation
) {
    if (object == nullptr) {
        throw NativeFailure(kInvalidArgument, operation, "A complex-property value must not be null.");
    }
    jclass type = environment->GetObjectClass(object);
    if (type == nullptr || environment->ExceptionCheck()) {
        throw NativeFailure(kNativeException, operation, "Unable to inspect a complex-property value.");
    }
    const jfieldID typeField = environment->GetFieldID(type, "type", "I");
    const jfieldID booleanField = environment->GetFieldID(type, "booleanValue", "Z");
    const jfieldID integerField = environment->GetFieldID(type, "integerValue", "J");
    const jfieldID decimalField = environment->GetFieldID(type, "decimalValue", "D");
    if (typeField == nullptr || booleanField == nullptr || integerField == nullptr
            || decimalField == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(type);
        throw NativeFailure(kNativeException, operation, "The complex-property value transport is invalid.");
    }
    const jint variantType = environment->GetIntField(object, typeField);
    const jboolean booleanValue = environment->GetBooleanField(object, booleanField);
    const jlong integerValue = environment->GetLongField(object, integerField);
    const jdouble decimalValue = environment->GetDoubleField(object, decimalField);
    if (environment->ExceptionCheck()) {
        environment->DeleteLocalRef(type);
        throw NativeFailure(kNativeException, operation, "Unable to read a complex-property value.");
    }
    auto getObjectField = [&](const char *name, const char *signature) -> jobject {
        const jfieldID field = environment->GetFieldID(type, name, signature);
        if (field == nullptr || environment->ExceptionCheck()) return nullptr;
        return environment->GetObjectField(object, field);
    };
    TagLib::Variant result;
    switch (variantType) {
        case 0:
            result = TagLib::Variant();
            break;
        case 1:
            result = TagLib::Variant(booleanValue == JNI_TRUE);
            break;
        case 2:
            if (integerValue < std::numeric_limits<int>::min()
                    || integerValue > std::numeric_limits<int>::max()) {
                environment->DeleteLocalRef(type);
                throw NativeFailure(kInvalidArgument, operation, "An Int complex value is out of range.");
            }
            result = TagLib::Variant(static_cast<int>(integerValue));
            break;
        case 3:
            if (integerValue < 0
                    || static_cast<uint64_t>(integerValue) > std::numeric_limits<unsigned int>::max()) {
                environment->DeleteLocalRef(type);
                throw NativeFailure(kInvalidArgument, operation, "A UInt complex value is out of range.");
            }
            result = TagLib::Variant(static_cast<unsigned int>(integerValue));
            break;
        case 4:
            result = TagLib::Variant(static_cast<long long>(integerValue));
            break;
        case 5:
            result = TagLib::Variant(static_cast<unsigned long long>(integerValue));
            break;
        case 6:
            result = TagLib::Variant(static_cast<double>(decimalValue));
            break;
        case 7: {
            auto value = static_cast<jstring>(getObjectField("stringValue", "Ljava/lang/String;"));
            const std::string utf8 = readJavaString(environment, value,
                    "A complex-property string", operation, session.maxTextFieldBytes());
            budget->addText(utf8, "A complex-property string", operation, session);
            result = TagLib::Variant(TagLib::String(utf8, TagLib::String::UTF8));
            if (value != nullptr) environment->DeleteLocalRef(value);
            break;
        }
        case 8: {
            auto values = static_cast<jobjectArray>(getObjectField("stringValues", "[Ljava/lang/String;"));
            if (values == nullptr || environment->ExceptionCheck()) {
                environment->DeleteLocalRef(type);
                throw NativeFailure(kInvalidArgument, operation, "A StringList value must not be null.");
            }
            const jsize count = environment->GetArrayLength(values);
            budget->addItems(static_cast<uint64_t>(count), depth + 1U, operation, session);
            TagLib::StringList list;
            for (jsize index = 0; index < count; ++index) {
                auto item = static_cast<jstring>(environment->GetObjectArrayElement(values, index));
                const std::string utf8 = readJavaString(environment, item,
                        "A complex-property string", operation, session.maxTextFieldBytes());
                budget->addText(utf8, "A complex-property string", operation, session);
                list.append(TagLib::String(utf8, TagLib::String::UTF8));
                if (item != nullptr) environment->DeleteLocalRef(item);
            }
            environment->DeleteLocalRef(values);
            result = TagLib::Variant(list);
            break;
        }
        case 9: {
            auto bytes = static_cast<jbyteArray>(getObjectField("bytesValue", "[B"));
            if (bytes == nullptr || environment->ExceptionCheck()) {
                environment->DeleteLocalRef(type);
                throw NativeFailure(kInvalidArgument, operation, "A ByteVector value must not be null.");
            }
            const jsize count = environment->GetArrayLength(bytes);
            budget->addBytes(static_cast<uint64_t>(count), operation, session);
            std::vector<jbyte> data(static_cast<size_t>(count));
            if (count > 0) environment->GetByteArrayRegion(bytes, 0, count, data.data());
            environment->DeleteLocalRef(bytes);
            if (environment->ExceptionCheck()) {
                environment->DeleteLocalRef(type);
                throw NativeFailure(kNativeException, operation, "Unable to read complex-property bytes.");
            }
            const TagLib::ByteVector nativeBytes = count == 0
                    ? TagLib::ByteVector()
                    : TagLib::ByteVector(reinterpret_cast<const char *>(data.data()),
                            static_cast<unsigned int>(count));
            result = TagLib::Variant(nativeBytes);
            break;
        }
        case 10: {
            auto rows = static_cast<jobjectArray>(getObjectField("bytesValues", "[[B"));
            if (rows == nullptr || environment->ExceptionCheck()) {
                environment->DeleteLocalRef(type);
                throw NativeFailure(kInvalidArgument, operation, "A ByteVectorList value must not be null.");
            }
            const jsize count = environment->GetArrayLength(rows);
            budget->addItems(static_cast<uint64_t>(count), depth + 1U, operation, session);
            TagLib::ByteVectorList list;
            for (jsize index = 0; index < count; ++index) {
                auto bytes = static_cast<jbyteArray>(environment->GetObjectArrayElement(rows, index));
                if (bytes == nullptr) {
                    environment->DeleteLocalRef(rows);
                    environment->DeleteLocalRef(type);
                    throw NativeFailure(kInvalidArgument, operation, "A ByteVectorList item must not be null.");
                }
                const jsize byteCount = environment->GetArrayLength(bytes);
                budget->addBytes(static_cast<uint64_t>(byteCount), operation, session);
                std::vector<jbyte> data(static_cast<size_t>(byteCount));
                if (byteCount > 0) environment->GetByteArrayRegion(bytes, 0, byteCount, data.data());
                environment->DeleteLocalRef(bytes);
                if (environment->ExceptionCheck()) {
                    environment->DeleteLocalRef(rows);
                    environment->DeleteLocalRef(type);
                    throw NativeFailure(kNativeException, operation, "Unable to read complex-property byte list.");
                }
                list.append(byteCount == 0
                        ? TagLib::ByteVector()
                        : TagLib::ByteVector(reinterpret_cast<const char *>(data.data()),
                                static_cast<unsigned int>(byteCount)));
            }
            environment->DeleteLocalRef(rows);
            result = TagLib::Variant(list);
            break;
        }
        case 11: {
            auto values = static_cast<jobjectArray>(getObjectField("listValues",
                    "[Lio/github/jub0h/taglib/android/internal/NativeComplexValue;"));
            if (values == nullptr || environment->ExceptionCheck()) {
                environment->DeleteLocalRef(type);
                throw NativeFailure(kInvalidArgument, operation, "A VariantList value must not be null.");
            }
            const jsize count = environment->GetArrayLength(values);
            budget->addItems(static_cast<uint64_t>(count), depth + 1U, operation, session);
            TagLib::VariantList list;
            for (jsize index = 0; index < count; ++index) {
                jobject item = environment->GetObjectArrayElement(values, index);
                list.append(readNativeComplexValue(environment, item, session, budget,
                        depth + 1U, operation));
                if (item != nullptr) environment->DeleteLocalRef(item);
            }
            environment->DeleteLocalRef(values);
            result = TagLib::Variant(list);
            break;
        }
        case 12: {
            auto keys = static_cast<jobjectArray>(getObjectField("mapKeys", "[Ljava/lang/String;"));
            auto values = static_cast<jobjectArray>(getObjectField("mapValues",
                    "[Lio/github/jub0h/taglib/android/internal/NativeComplexValue;"));
            if (keys == nullptr || values == nullptr || environment->ExceptionCheck()) {
                if (keys != nullptr) environment->DeleteLocalRef(keys);
                if (values != nullptr) environment->DeleteLocalRef(values);
                environment->DeleteLocalRef(type);
                throw NativeFailure(kInvalidArgument, operation, "A VariantMap value must not be null.");
            }
            const jsize count = environment->GetArrayLength(keys);
            if (count != environment->GetArrayLength(values)) {
                environment->DeleteLocalRef(keys);
                environment->DeleteLocalRef(values);
                environment->DeleteLocalRef(type);
                throw NativeFailure(kInvalidArgument, operation, "VariantMap keys and values must match.");
            }
            budget->addItems(static_cast<uint64_t>(count), depth + 1U, operation, session);
            TagLib::VariantMap map;
            std::unordered_set<std::string> uniqueKeys;
            for (jsize index = 0; index < count; ++index) {
                auto keyObject = static_cast<jstring>(environment->GetObjectArrayElement(keys, index));
                jobject valueObject = environment->GetObjectArrayElement(values, index);
                const std::string utf8 = readJavaString(environment, keyObject,
                        "A complex-property map key", operation, session.maxTextFieldBytes());
                budget->addText(utf8, "A complex-property map key", operation, session);
                if (!uniqueKeys.insert(utf8).second) {
                    if (keyObject != nullptr) environment->DeleteLocalRef(keyObject);
                    if (valueObject != nullptr) environment->DeleteLocalRef(valueObject);
                    environment->DeleteLocalRef(keys);
                    environment->DeleteLocalRef(values);
                    environment->DeleteLocalRef(type);
                    throw NativeFailure(kInvalidArgument, operation, "VariantMap keys must be unique.");
                }
                map.insert(TagLib::String(utf8, TagLib::String::UTF8),
                        readNativeComplexValue(environment, valueObject, session, budget,
                                depth + 1U, operation));
                if (keyObject != nullptr) environment->DeleteLocalRef(keyObject);
                if (valueObject != nullptr) environment->DeleteLocalRef(valueObject);
            }
            environment->DeleteLocalRef(keys);
            environment->DeleteLocalRef(values);
            result = TagLib::Variant(map);
            break;
        }
        default:
            environment->DeleteLocalRef(type);
            throw NativeFailure(kInvalidArgument, operation, "The complex-property Variant type is unknown.");
    }
    environment->DeleteLocalRef(type);
    if (environment->ExceptionCheck()) {
        throw NativeFailure(kNativeException, operation, "Unable to decode a complex-property value.");
    }
    return result;
}

TagLib::List<TagLib::VariantMap> readNativeComplexProperties(
        JNIEnv *environment,
        jobjectArray values,
        const NativeSession &session,
        const char *operation
) {
    if (values == nullptr) {
        throw NativeFailure(kInvalidArgument, operation, "Complex-property values must not be null.");
    }
    const jsize count = environment->GetArrayLength(values);
    ComplexTransportBudget budget;
    budget.addItems(static_cast<uint64_t>(count), 1U, operation, session);
    TagLib::List<TagLib::VariantMap> result;
    for (jsize index = 0; index < count; ++index) {
        jobject item = environment->GetObjectArrayElement(values, index);
        result.append(readNativeComplexProperty(environment, item, session, &budget, operation));
        if (item != nullptr) environment->DeleteLocalRef(item);
    }
    return result;
}

void validateComplexVariant(
        const TagLib::Variant &value,
        const NativeSession &session,
        ComplexTransportBudget *budget,
        unsigned int depth,
        const char *operation
) {
    switch (value.type()) {
        case TagLib::Variant::Void:
        case TagLib::Variant::Bool:
        case TagLib::Variant::Int:
        case TagLib::Variant::UInt:
        case TagLib::Variant::LongLong:
        case TagLib::Variant::ULongLong:
        case TagLib::Variant::Double:
            return;
        case TagLib::Variant::String: {
            const std::string text = value.toString().to8Bit(true);
            budget->addText(text, "A complex-property string", operation, session);
            return;
        }
        case TagLib::Variant::StringList: {
            const TagLib::StringList values = value.toStringList();
            budget->addItems(static_cast<uint64_t>(values.size()), depth + 1U, operation, session);
            for (const TagLib::String &item : values) {
                budget->addText(item.to8Bit(true), "A complex-property string", operation, session);
            }
            return;
        }
        case TagLib::Variant::ByteVector: {
            budget->addBytes(static_cast<uint64_t>(value.toByteVector().size()), operation, session);
            return;
        }
        case TagLib::Variant::ByteVectorList: {
            const TagLib::ByteVectorList values = value.toByteVectorList();
            budget->addItems(static_cast<uint64_t>(values.size()), depth + 1U, operation, session);
            for (const TagLib::ByteVector &item : values) {
                budget->addBytes(static_cast<uint64_t>(item.size()), operation, session);
            }
            return;
        }
        case TagLib::Variant::VariantList: {
            const TagLib::VariantList values = value.toList();
            budget->addItems(static_cast<uint64_t>(values.size()), depth + 1U, operation, session);
            for (const TagLib::Variant &item : values) {
                validateComplexVariant(item, session, budget, depth + 1U, operation);
            }
            return;
        }
        case TagLib::Variant::VariantMap: {
            const TagLib::VariantMap values = value.toMap();
            budget->addItems(static_cast<uint64_t>(values.size()), depth + 1U, operation, session);
            for (auto iterator = values.cbegin(); iterator != values.cend(); ++iterator) {
                budget->addText(iterator->first.to8Bit(true),
                        "A complex-property map key", operation, session);
                validateComplexVariant(iterator->second, session, budget, depth + 1U, operation);
            }
            return;
        }
    }
    throw NativeFailure(kInvalidArgument, operation,
            "TagLib returned an unknown complex-property Variant type.");
}

void validateComplexPropertiesSnapshot(
        const TagLib::List<TagLib::VariantMap> &properties,
        const NativeSession &session,
        const char *operation
) {
    ComplexTransportBudget budget;
    budget.addItems(static_cast<uint64_t>(properties.size()), 1U, operation, session);
    for (const TagLib::VariantMap &property : properties) {
        budget.addItems(static_cast<uint64_t>(property.size()), 2U, operation, session);
        for (auto iterator = property.cbegin(); iterator != property.cend(); ++iterator) {
            budget.addText(iterator->first.to8Bit(true),
                    "A complex-property map key", operation, session);
            validateComplexVariant(iterator->second, session, &budget, 3U, operation);
        }
    }
}

TagLib::PropertyMap readPropertyMap(
        JNIEnv *environment,
        jobjectArray propertyKeys,
        jobjectArray propertyValues,
        const NativeSession &session,
        const char *operation
) {
    if (propertyKeys == nullptr || propertyValues == nullptr) {
        throw NativeFailure(kInvalidArgument, operation, "Property keys and values must not be null.");
    }

    const jsize keyCount = environment->GetArrayLength(propertyKeys);
    const jsize rowCount = environment->GetArrayLength(propertyValues);
    if (environment->ExceptionCheck()) {
        throw NativeFailure(kNativeException, operation, "Unable to inspect the metadata arrays.");
    }
    if (keyCount != rowCount) {
        throw NativeFailure(kInvalidArgument, operation, "Property keys and value rows must have matching lengths.");
    }
    if (static_cast<uint64_t>(keyCount) > session.maxTextFields()) {
        throw NativeFailure(
                kResourceLimit,
                operation,
                "The metadata input exceeds maxTextFields.",
                0,
                "maxTextFields",
                static_cast<jlong>(keyCount),
                static_cast<jlong>(session.maxTextFields())
        );
    }

    TagLib::PropertyMap result;
    std::unordered_set<std::string> canonicalKeys;
    canonicalKeys.reserve(static_cast<size_t>(keyCount));
    uint64_t totalBytes = 0U;
    uint64_t fieldCount = 0U;

    for (jsize index = 0; index < keyCount; ++index) {
        auto keyObject = static_cast<jstring>(
                environment->GetObjectArrayElement(propertyKeys, index)
        );
        if (environment->ExceptionCheck()) {
            throw NativeFailure(kNativeException, operation, "Unable to read a metadata property key.");
        }
        std::string keyUtf8;
        try {
            keyUtf8 = readJavaString(
                    environment,
                    keyObject,
                    "A property key",
                    operation,
                    session.maxTextFieldBytes()
            );
        } catch (...) {
            if (keyObject != nullptr) environment->DeleteLocalRef(keyObject);
            throw;
        }
        if (keyObject != nullptr) environment->DeleteLocalRef(keyObject);
        if (keyUtf8.empty()) {
            throw NativeFailure(kInvalidArgument, operation, "Property keys must not be empty.");
        }
        validateMetadataText(keyUtf8, "A property key", operation, session,
                &totalBytes, &fieldCount);

        const TagLib::String key(keyUtf8, TagLib::String::UTF8);
        const std::string canonicalKey = key.upper().to8Bit(true);
        if (!canonicalKeys.insert(canonicalKey).second) {
            throw NativeFailure(
                    kInvalidArgument,
                    operation,
                    "Property keys must be unique without regard to case."
            );
        }

        auto row = static_cast<jobjectArray>(
                environment->GetObjectArrayElement(propertyValues, index)
        );
        if (environment->ExceptionCheck()) {
            throw NativeFailure(kNativeException, operation, "Unable to read a metadata value row.");
        }
        if (row == nullptr) {
            throw NativeFailure(kInvalidArgument, operation, "A property value row must not be null.");
        }

        TagLib::StringList values;
        const jsize valueCount = environment->GetArrayLength(row);
        if (environment->ExceptionCheck()) {
            environment->DeleteLocalRef(row);
            throw NativeFailure(kNativeException, operation, "Unable to inspect a metadata value row.");
        }
        for (jsize valueIndex = 0; valueIndex < valueCount; ++valueIndex) {
            auto valueObject = static_cast<jstring>(
                    environment->GetObjectArrayElement(row, valueIndex)
            );
            if (environment->ExceptionCheck()) {
                environment->DeleteLocalRef(row);
                throw NativeFailure(kNativeException, operation, "Unable to read a metadata property value.");
            }
            std::string valueUtf8;
            try {
                valueUtf8 = readJavaString(
                        environment,
                        valueObject,
                        "A property value",
                        operation,
                        session.maxTextFieldBytes()
                );
            } catch (...) {
                if (valueObject != nullptr) environment->DeleteLocalRef(valueObject);
                environment->DeleteLocalRef(row);
                throw;
            }
            if (valueObject != nullptr) environment->DeleteLocalRef(valueObject);
            validateMetadataText(valueUtf8, "A property value", operation, session,
                    &totalBytes, &fieldCount);
            values.append(TagLib::String(valueUtf8, TagLib::String::UTF8));
        }
        environment->DeleteLocalRef(row);
        result.replace(key, values);
    }

    return result;
}


TagLib::StringList readPropertyKeys(
        JNIEnv *environment,
        jobjectArray keys,
        const NativeSession &session,
        const char *operation
) {
    if (keys == nullptr) {
        throw NativeFailure(kInvalidArgument, operation, "Property keys must not be null.");
    }
    const jsize count = environment->GetArrayLength(keys);
    if (environment->ExceptionCheck()) {
        throw NativeFailure(kNativeException, operation, "Unable to inspect property keys.");
    }
    if (static_cast<uint64_t>(count) > session.maxTextFields()) {
        throw NativeFailure(kResourceLimit, operation,
                "The property keys exceed maxTextFields.", 0, "maxTextFields",
                static_cast<jlong>(count), static_cast<jlong>(session.maxTextFields()));
    }

    TagLib::StringList result;
    std::unordered_set<std::string> canonicalKeys;
    uint64_t totalBytes = 0U;
    uint64_t fieldCount = 0U;
    for (jsize index = 0; index < count; ++index) {
        auto keyObject = static_cast<jstring>(environment->GetObjectArrayElement(keys, index));
        if (environment->ExceptionCheck()) {
            throw NativeFailure(kNativeException, operation, "Unable to read a property key.");
        }
        std::string keyUtf8;
        try {
            keyUtf8 = readJavaString(environment, keyObject, "A property key", operation,
                    session.maxTextFieldBytes());
        } catch (...) {
            if (keyObject != nullptr) environment->DeleteLocalRef(keyObject);
            throw;
        }
        if (keyObject != nullptr) environment->DeleteLocalRef(keyObject);
        if (keyUtf8.empty()) {
            throw NativeFailure(kInvalidArgument, operation, "Property keys must not be empty.");
        }
        validateMetadataText(keyUtf8, "A property key", operation, session,
                &totalBytes, &fieldCount);
        const TagLib::String key(keyUtf8, TagLib::String::UTF8);
        if (!canonicalKeys.insert(key.upper().to8Bit(true)).second) {
            throw NativeFailure(kInvalidArgument, operation,
                    "Property keys must be unique without regard to case.");
        }
        result.append(key);
    }
    return result;
}

TagLib::StringList readUnsupportedKeys(
        JNIEnv *environment,
        jobjectArray keys,
        const NativeSession &session
) {
    if (keys == nullptr) {
        throw NativeFailure(
                kInvalidArgument,
                "removeUnsupportedProperties",
                "Unsupported property identifiers must not be null."
        );
    }

    const jsize count = environment->GetArrayLength(keys);
    if (environment->ExceptionCheck()) {
        throw NativeFailure(kNativeException, "removeUnsupportedProperties", "Unable to inspect unsupported property identifiers.");
    }
    if (static_cast<uint64_t>(count) > session.maxTextFields()) {
        throw NativeFailure(
                kResourceLimit,
                "removeUnsupportedProperties",
                "The unsupported property identifiers exceed maxTextFields.",
                0,
                "maxTextFields",
                static_cast<jlong>(count),
                static_cast<jlong>(session.maxTextFields())
        );
    }

    TagLib::StringList result;
    std::unordered_set<std::string> uniqueKeys;
    uint64_t totalBytes = 0U;
    uint64_t fieldCount = 0U;
    for (jsize index = 0; index < count; ++index) {
        auto keyObject = static_cast<jstring>(environment->GetObjectArrayElement(keys, index));
        if (environment->ExceptionCheck()) {
            throw NativeFailure(kNativeException, "removeUnsupportedProperties", "Unable to read an unsupported property identifier.");
        }
        std::string keyUtf8;
        try {
            keyUtf8 = readJavaString(
                    environment,
                    keyObject,
                    "An unsupported property identifier",
                    "removeUnsupportedProperties",
                    session.maxTextFieldBytes()
            );
        } catch (...) {
            if (keyObject != nullptr) environment->DeleteLocalRef(keyObject);
            throw;
        }
        if (keyObject != nullptr) environment->DeleteLocalRef(keyObject);
        if (keyUtf8.empty()) {
            throw NativeFailure(kInvalidArgument, "removeUnsupportedProperties", "Unsupported property identifiers must not be empty.");
        }
        validateMetadataText(keyUtf8, "An unsupported property identifier",
                "removeUnsupportedProperties", session, &totalBytes, &fieldCount);
        if (!uniqueKeys.insert(keyUtf8).second) {
            throw NativeFailure(kInvalidArgument, "removeUnsupportedProperties", "Unsupported property identifiers must be unique.");
        }
        result.append(TagLib::String(keyUtf8, TagLib::String::UTF8));
    }
    return result;
}

NativeWriteSnapshot snapshotWriteResult(const TagLib::PropertyMap &properties) {
    NativeWriteSnapshot result;
    result.keys.reserve(static_cast<size_t>(properties.size()));
    result.values.reserve(static_cast<size_t>(properties.size()));
    for (auto iterator = properties.cbegin(); iterator != properties.cend(); ++iterator) {
        result.keys.push_back(iterator->first.to8Bit(true));
        std::vector<std::string> values;
        values.reserve(static_cast<size_t>(iterator->second.size()));
        for (const TagLib::String &value : iterator->second) {
            values.push_back(value.to8Bit(true));
        }
        result.values.push_back(std::move(values));
    }
    return result;
}

std::mutex gRegistryMutex;
std::unordered_map<jlong, std::shared_ptr<NativeSession>> gSessions;
std::atomic<jlong> gNextHandle{1};

// Publication is serialized only for sessions whose source descriptors expose
// the same regular-file identity. Weak entries avoid retaining idle resources.
std::mutex gResourceMutexesMutex;
std::map<std::pair<uint64_t, uint64_t>, std::weak_ptr<std::mutex>> gResourceMutexes;

std::shared_ptr<std::mutex> acquireResourceMutex(const struct stat &status) {
    const auto key = std::make_pair(
            static_cast<uint64_t>(status.st_dev),
            static_cast<uint64_t>(status.st_ino)
    );
    std::lock_guard<std::mutex> guard(gResourceMutexesMutex);
    for (auto iterator = gResourceMutexes.begin(); iterator != gResourceMutexes.end();) {
        if (iterator->second.expired()) {
            iterator = gResourceMutexes.erase(iterator);
        } else {
            ++iterator;
        }
    }
    const auto existing = gResourceMutexes.find(key);
    if (existing != gResourceMutexes.end()) {
        std::shared_ptr<std::mutex> retained = existing->second.lock();
        if (retained != nullptr) {
            return retained;
        }
    }
    auto created = std::make_shared<std::mutex>();
    gResourceMutexes[key] = created;
    return created;
}

void registerResourceMutexAlias(
        const struct stat &status,
        const std::shared_ptr<std::mutex> &resourceMutex
) {
    const auto key = std::make_pair(
            static_cast<uint64_t>(status.st_dev),
            static_cast<uint64_t>(status.st_ino)
    );
    std::lock_guard<std::mutex> guard(gResourceMutexesMutex);
    gResourceMutexes[key] = resourceMutex;
}

jlong registerSession(std::shared_ptr<NativeSession> session) {
    std::lock_guard<std::mutex> guard(gRegistryMutex);

    const jlong handle = gNextHandle.fetch_add(1);
    if (handle <= 0) {
        throw NativeFailure(
                kNativeUnknown,
                "open",
                "The native session handle space was exhausted."
        );
    }

    gSessions.emplace(handle, std::move(session));
    return handle;
}

std::shared_ptr<NativeSession> acquireSession(jlong handle) {
    if (handle <= 0) {
        throw NativeFailure(
                kInvalidArgument,
                "session",
                "The native session handle is invalid."
        );
    }

    std::lock_guard<std::mutex> guard(gRegistryMutex);
    const auto iterator = gSessions.find(handle);
    if (iterator == gSessions.end()) {
        throw NativeFailure(
                kSessionClosed,
                "session",
                "The native audio session is closed."
        );
    }

    return iterator->second;
}

int duplicateDescriptor(int descriptor) {
    int duplicate;
    do {
        duplicate = ::fcntl(descriptor, F_DUPFD_CLOEXEC, 0);
    } while (duplicate < 0 && errno == EINTR);
    return duplicate;
}

int getDescriptorFlags(int descriptor) {
    int flags;
    do {
        flags = ::fcntl(descriptor, F_GETFL);
    } while (flags < 0 && errno == EINTR);
    return flags;
}

std::unique_ptr<TagLib::File> createParser(
        taglib_android::CheckedFdIOStream *stream,
        Format *detectedFormat
) {
#define TRY_PARSER(formatValue, parserType) \
    do { \
        stream->seek(0, TagLib::IOStream::Beginning); \
        if (stream->hasError()) break; \
        const bool supported = parserType::isSupported(stream); \
        if (stream->hasError()) break; \
        if (supported) { \
            stream->seek(0, TagLib::IOStream::Beginning); \
            if (stream->hasError()) break; \
            *detectedFormat = formatValue; \
            return std::make_unique<parserType>(stream, true); \
        } \
    } while (false)

    // Check formats with leading ID3v2 headers and specific container markers
    // before MPEG's broader frame-sync scan.
    TRY_PARSER(Format::DSF, TagLib::DSF::File);
    TRY_PARSER(Format::MPC, TagLib::MPC::File);
    TRY_PARSER(Format::TRUEAUDIO, TagLib::TrueAudio::File);
    TRY_PARSER(Format::OGG_SPEEX, TagLib::Ogg::Speex::File);
    TRY_PARSER(Format::OGG_OPUS, TagLib::Ogg::Opus::File);
    TRY_PARSER(Format::OGG_VORBIS, TagLib::Ogg::Vorbis::File);
    TRY_PARSER(Format::OGG_FLAC, TagLib::Ogg::FLAC::File);
    TRY_PARSER(Format::SHORTEN, TagLib::Shorten::File);
    TRY_PARSER(Format::WAVPACK, TagLib::WavPack::File);
    TRY_PARSER(Format::FLAC, TagLib::FLAC::File);
    TRY_PARSER(Format::MP4, TagLib::MP4::File);
    TRY_PARSER(Format::APE, TagLib::APE::File);
    TRY_PARSER(Format::ASF, TagLib::ASF::File);
    TRY_PARSER(Format::WAV, TagLib::RIFF::WAV::File);
    TRY_PARSER(Format::AIFF, TagLib::RIFF::AIFF::File);
    TRY_PARSER(Format::MPEG, TagLib::MPEG::File);

#undef TRY_PARSER

    if (stream->hasError()) {
        throwStreamFailure("open", *stream);
    }

    return nullptr;
}

void NativeSession::saveAndVerify(jint requestedId3v2Version) {
    ensureWritable("save");
    if (requestedId3v2Version != 0
            && requestedId3v2Version != 3 && requestedId3v2Version != 4) {
        throw NativeFailure(kInvalidArgument, "save",
                "The requested ID3v2 version must be 3 or 4.");
    }
    if (requestedId3v2Version != 0
            && format_ != Format::MPEG && format_ != Format::WAV
            && format_ != Format::AIFF && format_ != Format::DSF) {
        throw NativeFailure(kSaveRejected, "save",
                "The detected format does not expose a version-selectable ID3v2 save operation in TagLib 2.3.2.");
    }
    try {
        saved_ = false;
        verifyBudgetState("save");
        (void) tagSnapshot();
        (void) artworkSnapshot("save");

        if (format_ == Format::OGG_VORBIS || format_ == Format::OGG_OPUS
                || format_ == Format::OGG_SPEEX || format_ == Format::OGG_FLAC) {
            // tagSnapshot() validates the normalized properties, while this
            // Xiph-specific pass also accounts for the vendor ID and field count.
            NativeXiphCommentInfo xiphInfo;
            (void) xiphCommentInfo(&xiphInfo);
        }

        constexpr uint64_t kFlacMetadataBlockMaximum = 0x00FFFFFFULL;
        if (auto *oggFlac = dynamic_cast<TagLib::Ogg::FLAC::File *>(file_.get())) {
            if (!oggFlac->hasXiphComment()) {
                throw NativeFailure(kSaveRejected, "save",
                        "TagLib 2.3.2 cannot save Ogg FLAC files without an existing Vorbis-comment packet.");
            }
            const TagLib::ByteVector renderedComment = oggFlac->tag()->render(false);
            if (static_cast<uint64_t>(renderedComment.size()) > kFlacMetadataBlockMaximum) {
                throw NativeFailure(kSaveRejected, "save",
                        "The Ogg FLAC comment packet exceeds the format limit; saving was rejected to prevent TagLib from removing embedded pictures.");
            }
        }
        if (auto *flac = dynamic_cast<TagLib::FLAC::File *>(file_.get())) {
            TagLib::Ogg::XiphComment *xiphComment = flac->xiphComment(true);
            if (!flac->hasXiphComment()) {
                TagLib::Tag::duplicate(flac->tag(), xiphComment, false);
            }
            const TagLib::ByteVector renderedComment = xiphComment->render(false);
            if (static_cast<uint64_t>(renderedComment.size()) > kFlacMetadataBlockMaximum) {
                throw NativeFailure(kSaveRejected, "save",
                        "The FLAC Vorbis-comment block exceeds the format limit.");
            }
            for (TagLib::FLAC::Picture *picture : flac->pictureList()) {
                if (picture != nullptr && static_cast<uint64_t>(picture->render().size())
                        > kFlacMetadataBlockMaximum) {
                    throw NativeFailure(kSaveRejected, "save",
                            "A FLAC picture block exceeds the format limit; saving was rejected to prevent TagLib from silently dropping it.");
                }
            }
            const TagLib::ByteVector bextData = flac->BEXTData();
            const TagLib::ByteVector xmlData = flac->iXMLData().data(TagLib::String::UTF8);
            if ((!bextData.isEmpty() && static_cast<uint64_t>(bextData.size()) + 12ULL
                        > kFlacMetadataBlockMaximum)
                    || (!xmlData.isEmpty() && static_cast<uint64_t>(xmlData.size()) + 12ULL
                        > kFlacMetadataBlockMaximum)) {
                throw NativeFailure(kSaveRejected, "save",
                        "A FLAC broadcast-metadata block exceeds the format limit.");
            }
        }

        TagLib::ID3v2::Tag *id3v2Tag = id3v2TagIfPresent();
        if (id3v2Tag != nullptr) {
            const TagLib::ID3v2::Header *header = id3v2Tag->header();
            if (header != nullptr && (header->unsynchronisation()
                    || header->extendedHeader() || header->footerPresent())) {
                throw NativeFailure(kSaveRejected, "save",
                        "Saving this ID3v2 tag was rejected because TagLib 2.3.2 cannot preserve tag-level unsynchronisation, extended headers, or footers.");
            }
            if (header != nullptr) {
                for (const TagLib::ID3v2::Frame *frame : id3v2Tag->frameList()) {
                    if (frame != nullptr && frame->frameID().size() != 4U) {
                        throw NativeFailure(kSaveRejected, "save",
                                "Saving this ID3v2 tag was rejected because TagLib 2.3.2 would discard a frame whose identifier is not four bytes.");
                    }
                    if (frame != nullptr && frame->header()->tagAlterPreservation()) {
                        throw NativeFailure(kSaveRejected, "save",
                                "Saving this ID3v2 tag was rejected because TagLib 2.3.2 would discard a frame marked for removal when the tag is altered.");
                    }
                }
            }
        }

        bool saveAccepted = false;
        {
            taglib_android::ScopedContainerBudget containerScope(containerBudget_);
            taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
            if (requestedId3v2Version == 0) {
                saveAccepted = file_->save();
            } else {
                const TagLib::ID3v2::Version version = requestedId3v2Version == 3
                        ? TagLib::ID3v2::v3 : TagLib::ID3v2::v4;
                switch (format_) {
                    case Format::MPEG: {
                        auto *file = dynamic_cast<TagLib::MPEG::File *>(file_.get());
                        saveAccepted = file != nullptr && file->save(
                                TagLib::MPEG::File::AllTags,
                                TagLib::MPEG::File::StripOthers,
                                version,
                                TagLib::MPEG::File::Duplicate);
                        break;
                    }
                    case Format::WAV: {
                        auto *file = dynamic_cast<TagLib::RIFF::WAV::File *>(file_.get());
                        saveAccepted = file != nullptr && file->save(
                                TagLib::RIFF::WAV::File::AllTags,
                                TagLib::RIFF::WAV::File::StripOthers,
                                version);
                        break;
                    }
                    case Format::AIFF: {
                        auto *file = dynamic_cast<TagLib::RIFF::AIFF::File *>(file_.get());
                        saveAccepted = file != nullptr && file->save(version);
                        break;
                    }
                    case Format::DSF: {
                        auto *file = dynamic_cast<TagLib::DSF::File *>(file_.get());
                        saveAccepted = file != nullptr && file->save(version);
                        break;
                    }
                    case Format::FLAC:
                    case Format::OGG_OPUS:
                    case Format::OGG_VORBIS:
                    case Format::OGG_FLAC:
                    case Format::MP4:
                    case Format::APE:
                    case Format::ASF:
                    case Format::MPC:
                    case Format::OGG_SPEEX:
                    case Format::SHORTEN:
                    case Format::TRUEAUDIO:
                    case Format::WAVPACK:
                        throw NativeFailure(kSaveRejected, "save",
                                "The detected format does not expose a version-selectable ID3v2 save operation in TagLib 2.3.2.");
                }
            }
        }
        verifyBudgetState("save");
        if (stream_->hasError()) {
            throwStreamFailure("save", *stream_);
        }
        if (!saveAccepted) {
            throw NativeFailure(kSaveRejected, "save",
                    "TagLib rejected saving this format or metadata state.");
        }
        constexpr uint64_t kId3v2MaximumBodySize = 0x0FFFFFFFULL;
        if (TagLib::ID3v2::Tag *savedId3v2Tag = id3v2TagIfPresent()) {
            const uint64_t renderedBodySize =
                    static_cast<uint64_t>(savedId3v2Tag->header()->tagSize());
            if (renderedBodySize > kId3v2MaximumBodySize) {
                throw NativeFailure(kSaveRejected, "save",
                        "The rendered ID3v2 body exceeds the 28-bit synchsafe size limit; the Working Copy will not be published.",
                        0, "maxId3v2TagBodyBytes",
                        static_cast<jlong>(renderedBodySize),
                        static_cast<jlong>(kId3v2MaximumBodySize));
            }
        }
        int syncResult;
        do {
            syncResult = ::fsync(stream_->descriptor());
        } while (syncResult != 0 && errno == EINTR);
        if (syncResult != 0) {
            const int error = errno;
            throw NativeFailure(writeFailureCode(error),
                    "save", "Unable to synchronize the saved working copy.", error);
        }

        const uint64_t consumedScanBytes = saturatedMetricSum(streamBytesReadBase_, stream_->bytesRead());
        const uint64_t consumedScanReads = saturatedMetricSum(streamReadCallsBase_, stream_->readCalls());
        const uint64_t consumedScanSeeks = saturatedMetricSum(streamSeekCallsBase_, stream_->seekCalls());
        if (consumedScanBytes >= scanLimits_.maxScanBytes
                || consumedScanReads >= scanLimits_.maxScanReadOperations
                || consumedScanSeeks >= scanLimits_.maxScanSeekOperations) {
            const char *resource = consumedScanBytes >= scanLimits_.maxScanBytes
                    ? "maxScanBytes"
                    : (consumedScanReads >= scanLimits_.maxScanReadOperations
                            ? "maxScanReadOperations" : "maxScanSeekOperations");
            const uint64_t actual = std::string(resource) == "maxScanBytes"
                    ? consumedScanBytes : (std::string(resource) == "maxScanReadOperations"
                            ? consumedScanReads : consumedScanSeeks);
            const uint64_t maximum = std::string(resource) == "maxScanBytes"
                    ? scanLimits_.maxScanBytes : (std::string(resource) == "maxScanReadOperations"
                            ? scanLimits_.maxScanReadOperations : scanLimits_.maxScanSeekOperations);
            throw NativeFailure(kResourceLimit, "save",
                    "The session scan budget is exhausted before saved-file validation.", 0,
                    resource, static_cast<jlong>(actual), static_cast<jlong>(maximum));
        }
        taglib_android::ScanBudgetLimits remainingScanLimits;
        remainingScanLimits.maxScanBytes = scanLimits_.maxScanBytes - consumedScanBytes;
        remainingScanLimits.maxScanReadOperations = scanLimits_.maxScanReadOperations - consumedScanReads;
        remainingScanLimits.maxScanSeekOperations = scanLimits_.maxScanSeekOperations - consumedScanSeeks;

        const int duplicate = duplicateDescriptor(stream_->descriptor());
        if (duplicate < 0) {
            const int error = errno;
            throw NativeFailure(kWriteFailed, "save",
                    "Unable to reopen the saved working copy for validation.", error);
        }
        ScopedFd duplicateGuard(duplicate);
        auto validationStream = std::make_unique<taglib_android::CheckedFdIOStream>(
                duplicateGuard.get(), false, maxSingleReadBytes_, remainingScanLimits);
        (void) duplicateGuard.release();
        if (!validationStream->isOpen() || validationStream->hasError()) {
            const int error = validationStream->errorNumber();
            throw NativeFailure(kWriteFailed, "save",
                    "Unable to initialize the saved working-copy validation stream.", error);
        }

        taglib_android::ContainerBudgetState validationContainer = containerBudget_;
        validationContainer.resourceLimitExceeded = false;
        validationContainer.resourceName.clear();
        validationContainer.detail.clear();
        validationContainer.actualValue = -1;
        validationContainer.maximumValue = -1;
        taglib_android::CompressionBudgetState validationCompression = compressionBudget_;
        validationCompression.failure = taglib_android::CompressionFailure::None;
        validationCompression.resourceName.clear();
        validationCompression.detail.clear();
        validationCompression.actualValue = -1;
        validationCompression.maximumValue = -1;
        Format validatedFormat = format_;
        std::unique_ptr<TagLib::File> validationFile;
        TagLib::AudioProperties *validatedAudioProperties = nullptr;
        {
            taglib_android::ScopedContainerBudget containerScope(validationContainer);
            taglib_android::ScopedCompressionBudget compressionScope(validationCompression);
            validationFile = createParser(validationStream.get(), &validatedFormat);
            if (validationFile != nullptr && validationFile->isOpen() && validationFile->isValid()) {
                validatedAudioProperties = validationFile->audioProperties();
            }
        }
        containerBudget_ = std::move(validationContainer);
        compressionBudget_ = std::move(validationCompression);
        if (containerBudget_.resourceLimitExceeded) {
            throw NativeFailure(kResourceLimit, "save", containerBudget_.detail, 0,
                    containerBudget_.resourceName, containerBudget_.actualValue,
                    containerBudget_.maximumValue);
        }
        if (compressionBudget_.failure == taglib_android::CompressionFailure::ResourceLimit) {
            throw NativeFailure(kResourceLimit, "save", compressionBudget_.detail, 0,
                    compressionBudget_.resourceName, compressionBudget_.actualValue,
                    compressionBudget_.maximumValue);
        }
        if (compressionBudget_.failure == taglib_android::CompressionFailure::InvalidData) {
            throw NativeFailure(kParserIncomplete, "save", compressionBudget_.detail);
        }
        if (validationStream->hasError()) {
            throwStreamFailure("validateSavedCopy", *validationStream);
        }
        if (validationFile == nullptr || !validationFile->isOpen()
                || !validationFile->isValid() || validatedFormat != format_
                || validatedAudioProperties == nullptr) {
            throw NativeFailure(kInvalidFile, "save",
                    "The saved working copy failed TagLib parser validation.");
        }

        file_.reset();
        if (stream_ != nullptr) {
            streamBytesReadBase_ = saturatedMetricSum(streamBytesReadBase_, stream_->bytesRead());
            streamReadCallsBase_ = saturatedMetricSum(streamReadCallsBase_, stream_->readCalls());
            streamSeekCallsBase_ = saturatedMetricSum(streamSeekCallsBase_, stream_->seekCalls());
            const int closeError = stream_->closeDescriptor();
            stream_.reset();
            if (closeError != 0) {
                throw NativeFailure(kWriteFailed, "save",
                        "Unable to release the previous working-copy stream.", closeError);
            }
        }
        stream_ = std::move(validationStream);
        file_ = std::move(validationFile);
        saved_ = true;
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

jint NativeSession::publishLocal(
        int directoryDescriptor,
        const std::string &destinationName,
        const std::string &temporaryName,
        const std::shared_ptr<std::mutex> &resourceMutex
) {
    ensureWritable("publish");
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
    ensureWritable("publishContentUri");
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

    const int accessFlags = ::fcntl(destinationDescriptor, F_GETFL);
    if (accessFlags < 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publishContentUri",
                "Unable to inspect the content destination access mode.", error);
    }
    if ((accessFlags & O_ACCMODE) == O_RDONLY) {
        throw NativeFailure(kReadOnly, "publishContentUri",
                "The content provider returned a read-only destination descriptor.");
    }

    const struct stat &expectedDestinationStatus = contentPublished_
            ? contentPublicationStatus_ : initialStatus_;
    if (destinationStatus.st_size != expectedDestinationStatus.st_size) {
        throw NativeFailure(kSourceChanged, "publishContentUri",
                "The content destination size changed since it was opened or last published.");
    }
    if (destinationStatus.st_dev == expectedDestinationStatus.st_dev
            && destinationStatus.st_ino == expectedDestinationStatus.st_ino
            && (destinationStatus.st_mtim.tv_sec != expectedDestinationStatus.st_mtim.tv_sec
                || destinationStatus.st_mtim.tv_nsec != expectedDestinationStatus.st_mtim.tv_nsec
                || destinationStatus.st_ctim.tv_sec != expectedDestinationStatus.st_ctim.tv_sec
                || destinationStatus.st_ctim.tv_nsec != expectedDestinationStatus.st_ctim.tv_nsec)) {
        throw NativeFailure(kSourceChanged, "publishContentUri",
                "The content destination changed since it was opened or last published.");
    }

    // Probe random access and truncation without changing the file's logical size.
    off_t currentOffset;
    do { currentOffset = ::lseek(destinationDescriptor, 0, SEEK_CUR); }
    while (currentOffset < 0 && errno == EINTR);
    if (currentOffset < 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publishContentUri",
                "The content provider does not support random-access positioning.", error);
    }
    int truncateProbe;
    do { truncateProbe = ::ftruncate(destinationDescriptor, destinationStatus.st_size); }
    while (truncateProbe != 0 && errno == EINTR);
    if (truncateProbe != 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publishContentUri",
                "The content provider does not support explicit file truncation.", error);
    }
    struct stat preWriteStatus {};
    if (::fstat(destinationDescriptor, &preWriteStatus) != 0) {
        const int error = errno;
        throw NativeFailure(writeFailureCode(error), "publishContentUri",
                "Unable to recheck the content destination after capability validation.", error);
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
        destinationMayBeModified = true;
        int truncateResult;
        do { truncateResult = ::ftruncate(destinationDescriptor, workingStatus.st_size); }
        while (truncateResult != 0 && errno == EINTR);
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

jobjectArray newArtworkInfoArray(
        JNIEnv *environment,
        const std::vector<NativeArtworkRecord> &pictures
) {
    jclass dtoClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeArtworkInfo"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        return nullptr;
    }

    jmethodID constructor = environment->GetMethodID(
            dtoClass,
            "<init>",
            "(IJLjava/lang/String;Ljava/lang/String;Ljava/lang/String;IIII)V"
    );
    if (constructor == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    jobjectArray array = environment->NewObjectArray(
            static_cast<jsize>(pictures.size()),
            dtoClass,
            nullptr
    );
    if (array == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    for (size_t index = 0U; index < pictures.size(); ++index) {
        const NativeArtworkRecord &picture = pictures[index];
        jstring mimeType = picture.mimeType.empty()
                ? nullptr : newUtf8String(environment, picture.mimeType);
        jstring description = picture.description.empty()
                ? nullptr : newUtf8String(environment, picture.description);
        jstring pictureType = picture.pictureType.empty()
                ? nullptr : newUtf8String(environment, picture.pictureType);

        if (environment->ExceptionCheck()
                || (!picture.mimeType.empty() && mimeType == nullptr)
                || (!picture.description.empty() && description == nullptr)
                || (!picture.pictureType.empty() && pictureType == nullptr)) {
            if (mimeType != nullptr) environment->DeleteLocalRef(mimeType);
            if (description != nullptr) environment->DeleteLocalRef(description);
            if (pictureType != nullptr) environment->DeleteLocalRef(pictureType);
            environment->DeleteLocalRef(array);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }

        jobject item = environment->NewObject(
                dtoClass,
                constructor,
                static_cast<jint>(index),
                static_cast<jlong>(picture.sizeBytes),
                mimeType,
                description,
                pictureType,
                static_cast<jint>(picture.width),
                static_cast<jint>(picture.height),
                static_cast<jint>(picture.colorDepth),
                static_cast<jint>(picture.numberOfColors)
        );
        if (mimeType != nullptr) environment->DeleteLocalRef(mimeType);
        if (description != nullptr) environment->DeleteLocalRef(description);
        if (pictureType != nullptr) environment->DeleteLocalRef(pictureType);

        if (item == nullptr || environment->ExceptionCheck()) {
            if (item != nullptr) environment->DeleteLocalRef(item);
            environment->DeleteLocalRef(array);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        environment->SetObjectArrayElement(array, static_cast<jsize>(index), item);
        environment->DeleteLocalRef(item);
        if (environment->ExceptionCheck()) {
            environment->DeleteLocalRef(array);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
    }

    environment->DeleteLocalRef(dtoClass);
    return array;
}

jobject newArtworkObject(
        JNIEnv *environment,
        const NativeArtworkRecord &picture,
        jint index
) {
    if (picture.data.size() > static_cast<unsigned int>(
            std::numeric_limits<jsize>::max())) {
        throw NativeFailure(
                kResourceLimit,
                "getArtwork",
                "The embedded picture exceeds the JNI byte-array limit.",
                0,
                "maxArtworkBytes"
        );
    }

    jclass dtoClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeArtwork"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        return nullptr;
    }
    jmethodID constructor = environment->GetMethodID(
            dtoClass,
            "<init>",
            "(I[BLjava/lang/String;Ljava/lang/String;Ljava/lang/String;IIII)V"
    );
    if (constructor == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    const jsize byteCount = static_cast<jsize>(picture.data.size());
    jbyteArray data = environment->NewByteArray(byteCount);
    if (data == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    if (byteCount > 0) {
        environment->SetByteArrayRegion(
                data,
                0,
                byteCount,
                reinterpret_cast<const jbyte *>(picture.data.data())
        );
    }
    if (environment->ExceptionCheck()) {
        environment->DeleteLocalRef(data);
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    jstring mimeType = picture.mimeType.empty()
            ? nullptr : newUtf8String(environment, picture.mimeType);
    jstring description = picture.description.empty()
            ? nullptr : newUtf8String(environment, picture.description);
    jstring pictureType = picture.pictureType.empty()
            ? nullptr : newUtf8String(environment, picture.pictureType);
    if (environment->ExceptionCheck()
            || (!picture.mimeType.empty() && mimeType == nullptr)
            || (!picture.description.empty() && description == nullptr)
            || (!picture.pictureType.empty() && pictureType == nullptr)) {
        if (mimeType != nullptr) environment->DeleteLocalRef(mimeType);
        if (description != nullptr) environment->DeleteLocalRef(description);
        if (pictureType != nullptr) environment->DeleteLocalRef(pictureType);
        environment->DeleteLocalRef(data);
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    jobject result = environment->NewObject(
            dtoClass,
            constructor,
            index,
            data,
            mimeType,
            description,
            pictureType,
            static_cast<jint>(picture.width),
            static_cast<jint>(picture.height),
            static_cast<jint>(picture.colorDepth),
            static_cast<jint>(picture.numberOfColors)
    );
    if (mimeType != nullptr) environment->DeleteLocalRef(mimeType);
    if (description != nullptr) environment->DeleteLocalRef(description);
    if (pictureType != nullptr) environment->DeleteLocalRef(pictureType);
    environment->DeleteLocalRef(data);
    environment->DeleteLocalRef(dtoClass);
    return result;
}

jobject newId3v2Info(JNIEnv *environment, const NativeId3v2Info &info) {
    jobjectArray frameIds = newStringArray(environment, info.frameIdsInOrder);
    if (frameIds == nullptr || environment->ExceptionCheck()) return nullptr;

    jclass dtoClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeId3v2Info");
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(frameIds);
        return nullptr;
    }
    jmethodID constructor = environment->GetMethodID(
            dtoClass, "<init>", "(IIZZIZZJJJ[Ljava/lang/String;)V");
    jobject result = nullptr;
    if (constructor != nullptr && !environment->ExceptionCheck()) {
        result = environment->NewObject(
                dtoClass, constructor,
                info.majorVersion,
                info.revisionNumber,
                static_cast<jboolean>(info.unsynchronisation),
                static_cast<jboolean>(info.hasExtendedHeader),
                info.extendedHeaderSizeBytes,
                static_cast<jboolean>(info.experimentalIndicator),
                static_cast<jboolean>(info.footerPresent),
                info.tagSizeBytes,
                info.completeTagSizeBytes,
                info.paddingBytes,
                frameIds);
    }
    environment->DeleteLocalRef(dtoClass);
    environment->DeleteLocalRef(frameIds);
    return result;
}

jobject newId3v2Frame(JNIEnv *environment, const NativeId3v2FrameRecord &frame) {
    if (frame.frameData.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
        throw NativeFailure(kResourceLimit, "id3v2Frames",
                "A rendered ID3v2 frame exceeds the JNI byte-array limit.");
    }
    jbyteArray data = environment->NewByteArray(static_cast<jsize>(frame.frameData.size()));
    if (data == nullptr || environment->ExceptionCheck()) return nullptr;
    if (frame.frameData.size() > 0U) {
        environment->SetByteArrayRegion(data, 0, static_cast<jsize>(frame.frameData.size()),
                reinterpret_cast<const jbyte *>(frame.frameData.data()));
    }
    if (environment->ExceptionCheck()) {
        environment->DeleteLocalRef(data);
        return nullptr;
    }
    jstring frameId = newUtf8String(environment, frame.frameId);
    if (frameId == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(data);
        return nullptr;
    }
    jclass dtoClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeId3v2Frame");
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(frameId);
        environment->DeleteLocalRef(data);
        return nullptr;
    }
    jmethodID constructor = environment->GetMethodID(dtoClass, "<init>",
            "(ILjava/lang/String;IIZZZZZZZZ[B)V");
    jobject result = nullptr;
    if (constructor != nullptr && !environment->ExceptionCheck()) {
        result = environment->NewObject(dtoClass, constructor, frame.index, frameId,
                frame.dataSizeBytes, frame.headerSizeBytes,
                static_cast<jboolean>(frame.readOnly),
                static_cast<jboolean>(frame.tagAlterPreservation),
                static_cast<jboolean>(frame.fileAlterPreservation),
                static_cast<jboolean>(frame.groupingIdentity),
                static_cast<jboolean>(frame.compression),
                static_cast<jboolean>(frame.encryption),
                static_cast<jboolean>(frame.unsynchronisation),
                static_cast<jboolean>(frame.dataLengthIndicator), data);
    }
    environment->DeleteLocalRef(dtoClass);
    environment->DeleteLocalRef(frameId);
    environment->DeleteLocalRef(data);
    return result;
}

jobject newAudioProperties(
        JNIEnv *environment,
        TagLib::AudioProperties *properties
) {
    jlong duration = -1;
    jint bitrate = 0;
    jint sampleRate = 0;
    jint channels = 0;

    if (properties != nullptr) {
        const int durationValue = properties->lengthInMilliseconds();
        if (durationValue > 0) {
            duration = static_cast<jlong>(durationValue);
        }
        bitrate = std::max(0, properties->bitrate());
        sampleRate = std::max(0, properties->sampleRate());
        channels = std::max(0, properties->channels());
    }

    jclass dtoClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeAudioProperties"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        return nullptr;
    }

    jmethodID constructor = environment->GetMethodID(dtoClass, "<init>", "(JIII)V");
    if (constructor == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    jobject result = environment->NewObject(
            dtoClass,
            constructor,
            duration,
            bitrate,
            sampleRate,
            channels
    );
    environment->DeleteLocalRef(dtoClass);
    return result;
}

jobject newFormatInfo(JNIEnv *environment, NativeSession &session) {
    const FormatDescription description = session.formatDescription();
    const std::vector<std::string> formatCapabilities = session.formatCapabilities();
    const std::vector<std::string> sessionCapabilities = session.sessionCapabilities();
    const std::vector<std::string> tagTypes = session.presentTagTypes();
    const std::vector<std::string> availableTagTypes = session.availableTagTypes();
    const std::vector<std::string> strippableTagTypes = session.strippableTagTypes();

    jstring formatName = newUtf8String(environment, description.name);
    jstring mimeType = newUtf8String(environment, description.mimeType);
    jobjectArray formatCapabilityArray = newStringArray(environment, formatCapabilities);
    jobjectArray sessionCapabilityArray = newStringArray(environment, sessionCapabilities);
    jobjectArray tagTypeArray = newStringArray(environment, tagTypes);
    jobjectArray availableTagTypeArray = newStringArray(environment, availableTagTypes);
    jobjectArray strippableTagTypeArray = newStringArray(environment, strippableTagTypes);

    if (environment->ExceptionCheck()
            || formatName == nullptr
            || mimeType == nullptr
            || formatCapabilityArray == nullptr
            || sessionCapabilityArray == nullptr
            || tagTypeArray == nullptr
            || availableTagTypeArray == nullptr
            || strippableTagTypeArray == nullptr) {
        if (formatName != nullptr) environment->DeleteLocalRef(formatName);
        if (mimeType != nullptr) environment->DeleteLocalRef(mimeType);
        if (formatCapabilityArray != nullptr) environment->DeleteLocalRef(formatCapabilityArray);
        if (sessionCapabilityArray != nullptr) environment->DeleteLocalRef(sessionCapabilityArray);
        if (tagTypeArray != nullptr) environment->DeleteLocalRef(tagTypeArray);
        if (availableTagTypeArray != nullptr) environment->DeleteLocalRef(availableTagTypeArray);
        if (strippableTagTypeArray != nullptr) environment->DeleteLocalRef(strippableTagTypeArray);
        return nullptr;
    }

    jclass dtoClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeFormatInfo"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(formatName);
        environment->DeleteLocalRef(mimeType);
        environment->DeleteLocalRef(formatCapabilityArray);
        environment->DeleteLocalRef(sessionCapabilityArray);
        environment->DeleteLocalRef(tagTypeArray);
        environment->DeleteLocalRef(availableTagTypeArray);
        environment->DeleteLocalRef(strippableTagTypeArray);
        return nullptr;
    }

    jmethodID constructor = environment->GetMethodID(
            dtoClass,
            "<init>",
            "(Ljava/lang/String;Ljava/lang/String;"
            "[Ljava/lang/String;[Ljava/lang/String;[Ljava/lang/String;"
            "[Ljava/lang/String;[Ljava/lang/String;)V"
    );
    jobject result = nullptr;
    if (constructor != nullptr && !environment->ExceptionCheck()) {
        result = environment->NewObject(
                dtoClass,
                constructor,
                formatName,
                mimeType,
                formatCapabilityArray,
                sessionCapabilityArray,
                tagTypeArray,
                availableTagTypeArray,
                strippableTagTypeArray
        );
    }

    environment->DeleteLocalRef(dtoClass);
    environment->DeleteLocalRef(formatName);
    environment->DeleteLocalRef(mimeType);
    environment->DeleteLocalRef(formatCapabilityArray);
    environment->DeleteLocalRef(sessionCapabilityArray);
    environment->DeleteLocalRef(tagTypeArray);
    environment->DeleteLocalRef(availableTagTypeArray);
    environment->DeleteLocalRef(strippableTagTypeArray);
    return result;
}


jobject newTagFamilySnapshot(
        JNIEnv *environment,
        const NativeTagFamilyRecord &record
) {
    jstring typeName = newUtf8String(environment, record.typeName);
    jobjectArray keys = newStringArray(environment, record.metadata.keys);
    jobjectArray values = newStringMatrix(environment, record.metadata.values);
    jobjectArray unsupported = newStringArray(environment, record.metadata.unsupported);
    jobjectArray complexKeys = newStringArray(environment, record.complexPropertyKeys);
    if (environment->ExceptionCheck() || typeName == nullptr || keys == nullptr
            || values == nullptr || unsupported == nullptr || complexKeys == nullptr) {
        if (typeName != nullptr) environment->DeleteLocalRef(typeName);
        if (keys != nullptr) environment->DeleteLocalRef(keys);
        if (values != nullptr) environment->DeleteLocalRef(values);
        if (unsupported != nullptr) environment->DeleteLocalRef(unsupported);
        if (complexKeys != nullptr) environment->DeleteLocalRef(complexKeys);
        return nullptr;
    }
    jclass dtoClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeTagFamilySnapshot"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(typeName);
        environment->DeleteLocalRef(keys);
        environment->DeleteLocalRef(values);
        environment->DeleteLocalRef(unsupported);
        environment->DeleteLocalRef(complexKeys);
        return nullptr;
    }
    jmethodID constructor = environment->GetMethodID(
            dtoClass, "<init>",
            "(Ljava/lang/String;[Ljava/lang/String;[[Ljava/lang/String;"
            "[Ljava/lang/String;[Ljava/lang/String;Z)V"
    );
    jobject result = nullptr;
    if (constructor != nullptr && !environment->ExceptionCheck()) {
        result = environment->NewObject(dtoClass, constructor, typeName, keys, values,
                unsupported, complexKeys, record.presentInSource ? JNI_TRUE : JNI_FALSE);
    }
    environment->DeleteLocalRef(dtoClass);
    environment->DeleteLocalRef(typeName);
    environment->DeleteLocalRef(keys);
    environment->DeleteLocalRef(values);
    environment->DeleteLocalRef(unsupported);
    environment->DeleteLocalRef(complexKeys);
    return result;
}

jobjectArray newTagFamilySnapshotArray(
        JNIEnv *environment,
        const std::vector<NativeTagFamilyRecord> &records
) {
    jclass dtoClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeTagFamilySnapshot"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
    if (records.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        environment->DeleteLocalRef(dtoClass);
        throw NativeFailure(kResourceLimit, "tagSnapshots",
                "The tag-family snapshot exceeds the JNI array limit.");
    }
    jobjectArray result = environment->NewObjectArray(
            static_cast<jsize>(records.size()), dtoClass, nullptr);
    if (result == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    for (size_t index = 0; index < records.size(); ++index) {
        jobject item = newTagFamilySnapshot(environment, records[index]);
        if (item == nullptr || environment->ExceptionCheck()) {
            if (item != nullptr) environment->DeleteLocalRef(item);
            environment->DeleteLocalRef(result);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        environment->SetObjectArrayElement(result, static_cast<jsize>(index), item);
        environment->DeleteLocalRef(item);
        if (environment->ExceptionCheck()) {
            environment->DeleteLocalRef(result);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
    }
    environment->DeleteLocalRef(dtoClass);
    return result;
}

jobject newTagSnapshot(JNIEnv *environment, NativeSnapshot snapshot) {
    jobjectArray keys = newStringArray(environment, snapshot.keys);
    jobjectArray values = newStringMatrix(environment, snapshot.values);
    jobjectArray unsupported = newStringArray(environment, snapshot.unsupported);

    if (environment->ExceptionCheck()
            || keys == nullptr
            || values == nullptr
            || unsupported == nullptr) {
        if (keys != nullptr) environment->DeleteLocalRef(keys);
        if (values != nullptr) environment->DeleteLocalRef(values);
        if (unsupported != nullptr) environment->DeleteLocalRef(unsupported);
        return nullptr;
    }

    jclass dtoClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeTagSnapshot"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(keys);
        environment->DeleteLocalRef(values);
        environment->DeleteLocalRef(unsupported);
        return nullptr;
    }

    jmethodID constructor = environment->GetMethodID(
            dtoClass,
            "<init>",
            "([Ljava/lang/String;[[Ljava/lang/String;[Ljava/lang/String;)V"
    );
    jobject result = nullptr;
    if (constructor != nullptr && !environment->ExceptionCheck()) {
        result = environment->NewObject(
                dtoClass,
                constructor,
                keys,
                values,
                unsupported
        );
    }

    environment->DeleteLocalRef(dtoClass);
    environment->DeleteLocalRef(keys);
    environment->DeleteLocalRef(values);
    environment->DeleteLocalRef(unsupported);
    return result;
}

jobject newNativeWriteResult(JNIEnv *environment, const TagLib::PropertyMap &properties) {
    const NativeWriteSnapshot snapshot = snapshotWriteResult(properties);
    jobjectArray keys = newStringArray(environment, snapshot.keys);
    jobjectArray values = newStringMatrix(environment, snapshot.values);
    if (environment->ExceptionCheck() || keys == nullptr || values == nullptr) {
        if (keys != nullptr) environment->DeleteLocalRef(keys);
        if (values != nullptr) environment->DeleteLocalRef(values);
        return nullptr;
    }

    jclass dtoClass = environment->FindClass(
            "io/github/jub0h/taglib/android/internal/NativeWriteResult"
    );
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(keys);
        environment->DeleteLocalRef(values);
        return nullptr;
    }
    jmethodID constructor = environment->GetMethodID(
            dtoClass,
            "<init>",
            "([Ljava/lang/String;[[Ljava/lang/String;)V"
    );
    jobject result = nullptr;
    if (constructor != nullptr && !environment->ExceptionCheck()) {
        result = environment->NewObject(dtoClass, constructor, keys, values);
    }
    environment->DeleteLocalRef(dtoClass);
    environment->DeleteLocalRef(keys);
    environment->DeleteLocalRef(values);
    return result;
}

} // namespace

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(
        JavaVM *vm,
        void *reserved
) {
    (void) vm;
    (void) reserved;
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT jstring JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetBackendVersion(
        JNIEnv *environment,
        jclass bridgeClass
) {
    (void) bridgeClass;

    char version[32] = {};
    const int written = std::snprintf(
            version,
            sizeof(version),
            "%d.%d.%d",
            TAGLIB_MAJOR_VERSION,
            TAGLIB_MINOR_VERSION,
            TAGLIB_PATCH_VERSION
    );

    if (written <= 0 || static_cast<size_t>(written) >= sizeof(version)) {
        return nullptr;
    }

    return environment->NewStringUTF(version);
}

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

extern "C" JNIEXPORT jlong JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeOpen(
        JNIEnv *environment,
        jclass bridgeClass,
        jint borrowedSourceDescriptor,
        jint borrowedWorkingCopyDescriptor,
        jboolean readOnly,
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
        jobject resourceBudgets
) {
    (void) bridgeClass;

    try {
        if (environment->ExceptionCheck()) return 0;
        if (borrowedSourceDescriptor < 0
                || borrowedWorkingCopyDescriptor < -1
                || (readOnly == JNI_TRUE && borrowedWorkingCopyDescriptor != -1)
                || (readOnly == JNI_FALSE && borrowedWorkingCopyDescriptor < 0)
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
                || maxArtworkDescriptionBytes > 1024 * 1024) {
            throw NativeFailure(
                    kInvalidArgument,
                    "open",
                    "The native open arguments are invalid."
            );
        }

        if (resourceBudgets == nullptr) {
            throw NativeFailure(kInvalidArgument, "open", "The resource-budget DTO is required.");
        }
        jclass budgetClass = environment->GetObjectClass(resourceBudgets);
        if (budgetClass == nullptr || environment->ExceptionCheck()) return 0;
        auto readInt = [&](const char *name) -> jint {
            jfieldID field = environment->GetFieldID(budgetClass, name, "I");
            if (field == nullptr || environment->ExceptionCheck()) {
                throw NativeFailure(kInvalidArgument, "open", "A resource-budget field is unavailable.");
            }
            return environment->GetIntField(resourceBudgets, field);
        };
        auto readLong = [&](const char *name) -> jlong {
            jfieldID field = environment->GetFieldID(budgetClass, name, "J");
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
        environment->DeleteLocalRef(budgetClass);
        if (environment->ExceptionCheck()) return 0;
        constexpr jlong kMiB = 1024LL * 1024LL;
        constexpr jlong kGiB = 1024LL * kMiB;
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
            parser = createParser(stream.get(), &format);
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
            if (stream->hasError()) {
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
        if (stream->hasError()) {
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
                std::move(containerState),
                std::move(compressionState),
                scanLimits,
                static_cast<size_t>(maxSingleReadBytes)
        );
        session->verifySourceUnchanged("open");
        return registerSession(std::move(session));
    } catch (...) {
        throwCurrentException(environment, "open");
        return 0;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetAudioProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        TagLib::AudioProperties *properties = session->audioProperties("audioProperties");
        return newAudioProperties(environment, properties);
    } catch (...) {
        throwCurrentException(environment, "audioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMpegAudioProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureOpen("mpegAudioProperties");
        taglib_android::ScopedCompressionBudget compressionScope(session->compressionBudgetState());
        taglib_android::ScopedContainerBudget containerScope(session->containerBudgetState());
        TagLib::MPEG::File *file = session->mpegFile("mpegAudioProperties");
        if (file == nullptr) {
            session->verifyStream("mpegAudioProperties");
            return nullptr;
        }
        TagLib::MPEG::Properties *properties = file->audioProperties();
        if (properties == nullptr) {
            session->verifyStream("mpegAudioProperties");
            return nullptr;
        }

        jlong values[19] = {};
        values[0] = std::max(0, properties->bitrate());
        values[1] = std::max(0, properties->sampleRate());
        values[2] = std::max(0, properties->channels());
        values[3] = static_cast<jint>(properties->version());
        values[4] = properties->layer();
        values[5] = properties->protectionEnabled() ? 1 : 0;
        values[6] = static_cast<jint>(properties->channelMode());
        values[7] = static_cast<jint>(properties->channelConfiguration());
        values[8] = properties->isADTS() ? 1 : 0;
        values[9] = properties->isCopyrighted() ? 1 : 0;
        values[10] = properties->isOriginal() ? 1 : 0;
        values[11] = -1;
        values[12] = -1;
        values[13] = -1;
        values[14] = -1;
        values[15] = -1;
        values[16] = 0;
        values[17] = -1;
        values[18] = -1;

        const TagLib::offset_t firstFrame = file->firstFrameOffset();
        if (firstFrame >= 0) {
            TagLib::MPEG::Header header(file, firstFrame, true);
            if (header.isValid()) {
                values[11] = std::max(0, header.bitrate());
                values[12] = std::max(0, header.sampleRate());
                values[13] = header.isPadded() ? 1 : 0;
                values[14] = std::max(0, header.frameLength());
                values[15] = std::max(0, header.samplesPerFrame());
            }
        }

        const TagLib::MPEG::XingHeader *xing = properties->xingHeader();
        if (xing != nullptr && xing->isValid()) {
            values[16] = static_cast<jlong>(xing->type());
            values[17] = static_cast<jlong>(xing->totalFrames());
            values[18] = static_cast<jlong>(xing->totalSize());
        }

        const jint duration = properties->lengthInMilliseconds();
        jclass dtoClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeMpegAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = environment->GetMethodID(dtoClass, "<init>", "(J[J)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jlongArray data = environment->NewLongArray(19);
        if (data == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        environment->SetLongArrayRegion(data, 0, 19, values);
        jobject result = nullptr;
        if (!environment->ExceptionCheck()) {
            result = environment->NewObject(dtoClass, constructor,
                    static_cast<jlong>(std::max(0, duration)), data);
        }
        environment->DeleteLocalRef(data);
        environment->DeleteLocalRef(dtoClass);
        session->verifyStream("mpegAudioProperties");
        return result;
    } catch (...) {
        throwCurrentException(environment, "mpegAudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetVorbisAudioProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeVorbisAudioProperties properties;
        if (!session->vorbisAudioProperties(&properties)) return nullptr;
        jclass dtoClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeVorbisAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = environment->GetMethodID(dtoClass, "<init>", "(IIII)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject result = environment->NewObject(dtoClass, constructor,
                static_cast<jint>(properties.vorbisVersion),
                static_cast<jint>(properties.bitrateMaximum),
                static_cast<jint>(properties.bitrateNominal),
                static_cast<jint>(properties.bitrateMinimum));
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "vorbisAudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetOpusAudioProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeOpusAudioProperties properties;
        if (!session->opusAudioProperties(&properties)) return nullptr;
        jclass dtoClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeOpusAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = environment->GetMethodID(dtoClass, "<init>", "(III)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject result = environment->NewObject(dtoClass, constructor,
                static_cast<jint>(properties.opusVersion),
                static_cast<jint>(properties.inputSampleRate),
                static_cast<jint>(properties.outputGain));
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "opusAudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetSpeexAudioProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeSpeexAudioProperties properties;
        if (!session->speexAudioProperties(&properties)) return nullptr;
        jclass dtoClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeSpeexAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = environment->GetMethodID(dtoClass, "<init>", "(II)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jobject result = environment->NewObject(dtoClass, constructor,
                static_cast<jint>(properties.speexVersion),
                static_cast<jint>(properties.bitrateNominal));
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "speexAudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetOggFlacAudioProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeFlacAudioProperties properties;
        if (!session->oggFlacAudioProperties(&properties)) return nullptr;
        if (properties.sampleFrames > static_cast<uint64_t>(std::numeric_limits<jlong>::max())
                || properties.signature.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "oggFlacAudioProperties",
                    "Ogg FLAC technical properties exceed the JNI representation limits.");
        }
        jclass dtoClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeFlacAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = environment->GetMethodID(dtoClass, "<init>", "(IJ[B)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jbyteArray signature = environment->NewByteArray(
                static_cast<jsize>(properties.signature.size()));
        if (signature == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        if (!properties.signature.isEmpty()) {
            environment->SetByteArrayRegion(signature, 0,
                    static_cast<jsize>(properties.signature.size()),
                    reinterpret_cast<const jbyte *>(properties.signature.data()));
        }
        jobject result = nullptr;
        if (!environment->ExceptionCheck()) {
            result = environment->NewObject(dtoClass, constructor,
                    static_cast<jint>(properties.bitsPerSample),
                    static_cast<jlong>(properties.sampleFrames), signature);
        }
        environment->DeleteLocalRef(signature);
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "oggFlacAudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetFlacAudioProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeFlacAudioProperties properties;
        if (!session->flacAudioProperties(&properties)) return nullptr;
        if (properties.sampleFrames > static_cast<uint64_t>(std::numeric_limits<jlong>::max())
                || properties.signature.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "flacAudioProperties",
                    "FLAC technical properties exceed the JNI representation limits.");
        }
        jclass dtoClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeFlacAudioProperties");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = environment->GetMethodID(dtoClass, "<init>", "(IJ[B)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        jbyteArray signature = environment->NewByteArray(static_cast<jsize>(properties.signature.size()));
        if (signature == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        if (!properties.signature.isEmpty()) {
            environment->SetByteArrayRegion(signature, 0,
                    static_cast<jsize>(properties.signature.size()),
                    reinterpret_cast<const jbyte *>(properties.signature.data()));
        }
        jobject result = nullptr;
        if (!environment->ExceptionCheck()) {
            result = environment->NewObject(dtoClass, constructor,
                    static_cast<jint>(properties.bitsPerSample),
                    static_cast<jlong>(properties.sampleFrames), signature);
        }
        environment->DeleteLocalRef(signature);
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "flacAudioProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetFlacMetadataInfo(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeFlacMetadataInfo info;
        if (!session->flacMetadataInfo(&info)) return nullptr;
        jclass dtoClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeFlacMetadataInfo");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = environment->GetMethodID(dtoClass, "<init>", "(ZZZZZ)V");
        jobject result = nullptr;
        if (constructor != nullptr && !environment->ExceptionCheck()) {
            result = environment->NewObject(dtoClass, constructor,
                    info.hasID3v1Tag ? JNI_TRUE : JNI_FALSE,
                    info.hasID3v2Tag ? JNI_TRUE : JNI_FALSE,
                    info.hasXiphComment ? JNI_TRUE : JNI_FALSE,
                    info.hasIXMLData ? JNI_TRUE : JNI_FALSE,
                    info.hasBEXTData ? JNI_TRUE : JNI_FALSE);
        }
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "flacMetadataInfo");
        return nullptr;
    }
}


extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetOggContainerInfo(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        std::vector<NativeOggPageRecord> pages;
        std::vector<NativeOggStreamRecord> streams;
        if (!session->oggContainerInfo(&pages, &streams)) return nullptr;

        jclass pageClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeOggPageInfo");
        jclass streamClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeOggLogicalStreamInfo");
        jclass containerClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeOggContainerInfo");
        if (pageClass == nullptr || streamClass == nullptr || containerClass == nullptr
                || environment->ExceptionCheck()) return nullptr;
        jmethodID pageCtor = environment->GetMethodID(pageClass, "<init>",
                "(JIIIJJJZZZZ[I)V");
        jmethodID streamCtor = environment->GetMethodID(streamClass, "<init>",
                "(JIJJJJZZ)V");
        jmethodID containerCtor = environment->GetMethodID(containerClass, "<init>",
                "([Lio/github/jub0h/taglib/android/internal/NativeOggPageInfo;"
                "[Lio/github/jub0h/taglib/android/internal/NativeOggLogicalStreamInfo;)V");
        if (pageCtor == nullptr || streamCtor == nullptr || containerCtor == nullptr
                || environment->ExceptionCheck()) return nullptr;

        jobjectArray pageArray = environment->NewObjectArray(
                static_cast<jsize>(pages.size()), pageClass, nullptr);
        jobjectArray streamArray = environment->NewObjectArray(
                static_cast<jsize>(streams.size()), streamClass, nullptr);
        if (pageArray == nullptr || streamArray == nullptr || environment->ExceptionCheck()) {
            return nullptr;
        }
        for (size_t index = 0; index < pages.size(); ++index) {
            const auto &page = pages[index];
            jintArray fragments = environment->NewIntArray(
                    static_cast<jsize>(page.packetFragmentSizes.size()));
            if (fragments == nullptr || environment->ExceptionCheck()) return nullptr;
            if (!page.packetFragmentSizes.empty()) {
                environment->SetIntArrayRegion(fragments, 0,
                        static_cast<jsize>(page.packetFragmentSizes.size()),
                        page.packetFragmentSizes.data());
            }
            jobject item = environment->NewObject(pageClass, pageCtor,
                    static_cast<jlong>(page.fileOffset),
                    static_cast<jint>(page.pageSizeBytes),
                    static_cast<jint>(page.headerSizeBytes),
                    static_cast<jint>(page.dataSizeBytes),
                    static_cast<jlong>(page.streamSerialNumber),
                    static_cast<jlong>(page.pageSequenceNumber),
                    static_cast<jlong>(page.absoluteGranularPosition),
                    page.firstPacketContinued ? JNI_TRUE : JNI_FALSE,
                    page.lastPacketCompleted ? JNI_TRUE : JNI_FALSE,
                    page.firstPageOfStream ? JNI_TRUE : JNI_FALSE,
                    page.lastPageOfStream ? JNI_TRUE : JNI_FALSE,
                    fragments);
            environment->DeleteLocalRef(fragments);
            if (item == nullptr || environment->ExceptionCheck()) return nullptr;
            environment->SetObjectArrayElement(pageArray, static_cast<jsize>(index), item);
            environment->DeleteLocalRef(item);
            if (environment->ExceptionCheck()) return nullptr;
        }
        for (size_t index = 0; index < streams.size(); ++index) {
            const auto &stream = streams[index];
            jobject item = environment->NewObject(streamClass, streamCtor,
                    static_cast<jlong>(stream.serialNumber),
                    static_cast<jint>(stream.pageCount),
                    static_cast<jlong>(stream.firstPageSequenceNumber),
                    static_cast<jlong>(stream.lastPageSequenceNumber),
                    static_cast<jlong>(stream.firstGranulePosition),
                    static_cast<jlong>(stream.lastGranulePosition),
                    stream.hasBeginningOfStream ? JNI_TRUE : JNI_FALSE,
                    stream.hasEndOfStream ? JNI_TRUE : JNI_FALSE);
            if (item == nullptr || environment->ExceptionCheck()) return nullptr;
            environment->SetObjectArrayElement(streamArray, static_cast<jsize>(index), item);
            environment->DeleteLocalRef(item);
            if (environment->ExceptionCheck()) return nullptr;
        }
        jobject result = environment->NewObject(containerClass, containerCtor,
                pageArray, streamArray);
        environment->DeleteLocalRef(pageArray);
        environment->DeleteLocalRef(streamArray);
        environment->DeleteLocalRef(pageClass);
        environment->DeleteLocalRef(streamClass);
        environment->DeleteLocalRef(containerClass);
        session->verifyStream("oggContainerInfo");
        return result;
    } catch (...) {
        throwCurrentException(environment, "oggContainerInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeReadOggPage(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint index
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeOggPageRecord page;
        TagLib::ByteVector bytes;
        if (!session->readOggPage(index, &page, &bytes)) return nullptr;

        jclass pageClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeOggPageInfo");
        jclass dataClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeOggPageData");
        if (pageClass == nullptr || dataClass == nullptr || environment->ExceptionCheck()) {
            return nullptr;
        }
        jmethodID pageCtor = environment->GetMethodID(pageClass, "<init>",
                "(JIIIJJJZZZZ[I)V");
        jmethodID dataCtor = environment->GetMethodID(dataClass, "<init>",
                "(Lio/github/jub0h/taglib/android/internal/NativeOggPageInfo;[B)V");
        if (pageCtor == nullptr || dataCtor == nullptr || environment->ExceptionCheck()) {
            return nullptr;
        }
        jintArray fragments = environment->NewIntArray(
                static_cast<jsize>(page.packetFragmentSizes.size()));
        if (fragments == nullptr || environment->ExceptionCheck()) return nullptr;
        if (!page.packetFragmentSizes.empty()) {
            environment->SetIntArrayRegion(fragments, 0,
                    static_cast<jsize>(page.packetFragmentSizes.size()),
                    page.packetFragmentSizes.data());
        }
        jobject pageObject = environment->NewObject(pageClass, pageCtor,
                static_cast<jlong>(page.fileOffset),
                static_cast<jint>(page.pageSizeBytes),
                static_cast<jint>(page.headerSizeBytes),
                static_cast<jint>(page.dataSizeBytes),
                static_cast<jlong>(page.streamSerialNumber),
                static_cast<jlong>(page.pageSequenceNumber),
                static_cast<jlong>(page.absoluteGranularPosition),
                page.firstPacketContinued ? JNI_TRUE : JNI_FALSE,
                page.lastPacketCompleted ? JNI_TRUE : JNI_FALSE,
                page.firstPageOfStream ? JNI_TRUE : JNI_FALSE,
                page.lastPageOfStream ? JNI_TRUE : JNI_FALSE,
                fragments);
        environment->DeleteLocalRef(fragments);
        if (pageObject == nullptr || environment->ExceptionCheck()) return nullptr;
        jbyteArray data = environment->NewByteArray(static_cast<jsize>(bytes.size()));
        if (data == nullptr || environment->ExceptionCheck()) return nullptr;
        if (!bytes.isEmpty()) {
            environment->SetByteArrayRegion(data, 0, static_cast<jsize>(bytes.size()),
                    reinterpret_cast<const jbyte *>(bytes.data()));
        }
        jobject result = environment->NewObject(dataClass, dataCtor, pageObject, data);
        environment->DeleteLocalRef(pageObject);
        environment->DeleteLocalRef(data);
        environment->DeleteLocalRef(pageClass);
        environment->DeleteLocalRef(dataClass);
        session->verifyStream("readOggPage");
        return result;
    } catch (...) {
        throwCurrentException(environment, "readOggPage");
        return nullptr;
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetFlacIXMLData(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        std::string value;
        if (!session->flacIXMLData(&value)) return nullptr;
        return newUtf8String(environment, value);
    } catch (...) {
        throwCurrentException(environment, "flacIXMLData");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetFlacIXMLData(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring valueObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string value = valueObject == nullptr ? std::string()
                : readJavaString(environment, valueObject, "iXML data", "setFlacIXMLData",
                        session->maxTextFieldBytes());
        if (environment->ExceptionCheck()) return;
        session->setFlacIXMLData(value);
    } catch (...) {
        throwCurrentException(environment, "setFlacIXMLData");
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetFlacBextData(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        TagLib::ByteVector value;
        if (!session->flacBEXTData(&value)) return nullptr;
        if (value.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "flacBEXTData",
                    "The FLAC BEXT data exceeds the JNI array limit.");
        }
        jbyteArray result = environment->NewByteArray(static_cast<jsize>(value.size()));
        if (result == nullptr || environment->ExceptionCheck()) return nullptr;
        if (!value.isEmpty()) {
            environment->SetByteArrayRegion(result, 0, static_cast<jsize>(value.size()),
                    reinterpret_cast<const jbyte *>(value.data()));
        }
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "flacBEXTData");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetFlacBextData(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jbyteArray valueObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        std::vector<jbyte> bytes;
        if (valueObject != nullptr) {
            const jsize count = environment->GetArrayLength(valueObject);
            if (count < 0 || static_cast<uint64_t>(count) > session->maxMetadataBytes()
                    || static_cast<uint64_t>(count) > 0x00FFFFFFULL - 12ULL) {
                throw NativeFailure(kResourceLimit, "setFlacBEXTData",
                        "The FLAC BEXT data exceeds the configured metadata or FLAC block limit.", 0,
                        "maxMetadataBytes", count,
                        static_cast<jlong>(std::min<uint64_t>(session->maxMetadataBytes(), 0x00FFFFFFULL - 12ULL)));
            }
            bytes.resize(static_cast<size_t>(count));
            if (count > 0) {
                environment->GetByteArrayRegion(valueObject, 0, count, bytes.data());
                if (environment->ExceptionCheck()) return;
            }
        }
        const char *data = bytes.empty() ? "" : reinterpret_cast<const char *>(bytes.data());
        session->setFlacBEXTData(TagLib::ByteVector(data, static_cast<unsigned int>(bytes.size())));
    } catch (...) {
        throwCurrentException(environment, "setFlacBEXTData");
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
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureOpen("formatInfo");
        taglib_android::ScopedContainerBudget containerScope(session->containerBudgetState());
        taglib_android::ScopedCompressionBudget compressionScope(session->compressionBudgetState());
        jobject result = newFormatInfo(environment, *session);
        session->verifyStream("formatInfo");
        return result;
    } catch (...) {
        throwCurrentException(environment, "formatInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetTagSnapshot(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        jobject result = newTagSnapshot(environment, session->tagSnapshot());
        return result;
    } catch (...) {
        throwCurrentException(environment, "readTag");
        return nullptr;
    }
}


extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetTagFamilySnapshots(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        return newTagFamilySnapshotArray(environment, session->tagFamilySnapshots());
    } catch (...) {
        throwCurrentException(environment, "tagSnapshots");
        return nullptr;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeHasTag(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return JNI_FALSE;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "hasTag", session->maxTextFieldBytes());
        return session->hasTag(type) ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "hasTag");
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeCreateTag(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "createTag", session->maxTextFieldBytes());
        session->createTag(type);
    } catch (...) {
        throwCurrentException(environment, "createTag");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeStripTag(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "stripTag", session->maxTextFieldBytes());
        session->stripTag(type);
    } catch (...) {
        throwCurrentException(environment, "stripTag");
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetXiphCommentInfo(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeXiphCommentInfo info;
        if (!session->xiphCommentInfo(&info)) return nullptr;

        jstring vendorId = newUtf8String(environment, info.vendorId);
        if (vendorId == nullptr || environment->ExceptionCheck()) return nullptr;
        jclass dtoClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeXiphCommentInfo");
        if (dtoClass == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(vendorId);
            return nullptr;
        }
        jmethodID constructor = environment->GetMethodID(
                dtoClass, "<init>", "(Ljava/lang/String;J)V");
        jobject result = nullptr;
        if (constructor != nullptr && !environment->ExceptionCheck()) {
            result = environment->NewObject(dtoClass, constructor, vendorId,
                    static_cast<jlong>(info.fieldCount));
        }
        environment->DeleteLocalRef(dtoClass);
        environment->DeleteLocalRef(vendorId);
        return result;
    } catch (...) {
        throwCurrentException(environment, "xiphCommentInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT jintArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetId3v1TagInfo(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::vector<jint> values = session->id3v1TagInfo();
        if (values.empty()) return nullptr;
        jintArray result = environment->NewIntArray(static_cast<jsize>(values.size()));
        if (result == nullptr || environment->ExceptionCheck()) return nullptr;
        environment->SetIntArrayRegion(result, 0, static_cast<jsize>(values.size()), values.data());
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "id3v1TagInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetId3v2TagInfo(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        NativeId3v2Info info;
        if (!session->id3v2TagInfo(&info)) return nullptr;
        return newId3v2Info(environment, info);
    } catch (...) {
        throwCurrentException(environment, "id3v2TagInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetId3v2Frames(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::vector<NativeId3v2FrameRecord> frames = session->id3v2Frames();
        jclass dtoClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeId3v2Frame");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jobjectArray result = environment->NewObjectArray(
                static_cast<jsize>(frames.size()), dtoClass, nullptr);
        if (result == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        for (jsize index = 0; index < static_cast<jsize>(frames.size()); ++index) {
            jobject item = newId3v2Frame(environment, frames[static_cast<size_t>(index)]);
            if (item == nullptr || environment->ExceptionCheck()) {
                environment->DeleteLocalRef(result);
                environment->DeleteLocalRef(dtoClass);
                return nullptr;
            }
            environment->SetObjectArrayElement(result, index, item);
            environment->DeleteLocalRef(item);
            if (environment->ExceptionCheck()) {
                environment->DeleteLocalRef(result);
                environment->DeleteLocalRef(dtoClass);
                return nullptr;
            }
        }
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "id3v2Frames");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeAddId3v2Frame(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jbyteArray frameData
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("addId3v2Frame");
        if (frameData == nullptr) {
            throw NativeFailure(kInvalidArgument, "addId3v2Frame",
                    "The frame byte array must not be null.");
        }
        const jsize count = environment->GetArrayLength(frameData);
        if (count <= 0 || static_cast<uint64_t>(count) > session->maxMetadataBytes()) {
            throw NativeFailure(kResourceLimit, "addId3v2Frame",
                    "The frame byte array is empty or exceeds the configured metadata budget.");
        }
        std::vector<jbyte> bytes(static_cast<size_t>(count));
        environment->GetByteArrayRegion(frameData, 0, count, bytes.data());
        if (environment->ExceptionCheck()) return;
        session->addId3v2Frame(TagLib::ByteVector(
                reinterpret_cast<const char *>(bytes.data()), static_cast<unsigned int>(count)));
    } catch (...) {
        throwCurrentException(environment, "addId3v2Frame");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeReplaceId3v2Frame(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint index, jbyteArray frameData
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("replaceId3v2Frame");
        if (frameData == nullptr) {
            throw NativeFailure(kInvalidArgument, "replaceId3v2Frame",
                    "The frame byte array must not be null.");
        }
        const jsize count = environment->GetArrayLength(frameData);
        if (count <= 0 || static_cast<uint64_t>(count) > session->maxMetadataBytes()) {
            throw NativeFailure(kResourceLimit, "replaceId3v2Frame",
                    "The frame byte array is empty or exceeds the configured metadata budget.");
        }
        std::vector<jbyte> bytes(static_cast<size_t>(count));
        environment->GetByteArrayRegion(frameData, 0, count, bytes.data());
        if (environment->ExceptionCheck()) return;
        session->replaceId3v2Frame(index, TagLib::ByteVector(
                reinterpret_cast<const char *>(bytes.data()), static_cast<unsigned int>(count)));
    } catch (...) {
        throwCurrentException(environment, "replaceId3v2Frame");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveId3v2Frame(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint index
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->removeId3v2Frame(index);
    } catch (...) {
        throwCurrentException(environment, "removeId3v2Frame");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveId3v2Frames(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring frameIdObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string frameId = readJavaString(environment, frameIdObject,
                "An ID3v2 frame ID", "removeId3v2Frames", 4U);
        if (environment->ExceptionCheck()) return;
        session->removeId3v2Frames(frameId);
    } catch (...) {
        throwCurrentException(environment, "removeId3v2Frames");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetId3v1GenreNumber(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint genreNumber
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->setId3v1GenreNumber(genreNumber);
    } catch (...) {
        throwCurrentException(environment, "setId3v1GenreNumber");
    }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetId3v1Genres(
        JNIEnv *environment, jclass bridgeClass
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        const TagLib::StringList genres = TagLib::ID3v1::genreList();
        std::vector<std::string> values;
        values.reserve(static_cast<size_t>(genres.size()));
        for (const TagLib::String &genre : genres) {
            values.push_back(genre.to8Bit(true));
        }
        return newStringArray(environment, values);
    } catch (...) {
        throwCurrentException(environment, "id3v1Genres");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetTagProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "tagProperties", session->maxTextFieldBytes());
        NativeTagFamilyRecord record = session->tagFamilySnapshot(type, "tagProperties");
        return newTagSnapshot(environment, std::move(record.metadata));
    } catch (...) {
        throwCurrentException(environment, "tagProperties");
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
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureOpen("ioMetrics");

        jclass dtoClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeIoMetrics"
        );
        if (dtoClass == nullptr || environment->ExceptionCheck()) {
            return nullptr;
        }

        jmethodID constructor = environment->GetMethodID(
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
                static_cast<jlong>(session->ioBytesRead()),
                static_cast<jlong>(session->ioReadCalls()),
                static_cast<jlong>(session->ioSeekCalls()),
                static_cast<jlong>(session->containerElements()),
                static_cast<jlong>(session->maxContainerDepthReached()),
                static_cast<jlong>(session->decompressionOperations()),
                static_cast<jlong>(session->compressedInputBytes()),
                static_cast<jlong>(session->expandedOutputBytes()),
                static_cast<jlong>(session->artworkCount()),
                static_cast<jlong>(session->artworkBytesTransferred())
        );
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "ioMetrics");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetArtworkInfo(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::vector<NativeArtworkRecord> pictures =
                session->artworkSnapshot("artworkInfo");
        return newArtworkInfoArray(environment, pictures);
    } catch (...) {
        throwCurrentException(environment, "artworkInfo");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetArtwork(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle,
        jint index
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        if (index < 0) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::vector<NativeArtworkRecord> pictures =
                session->artworkSnapshot("getArtwork", index);
        if (static_cast<size_t>(index) >= pictures.size()) {
            return nullptr;
        }
        jobject result = newArtworkObject(environment, pictures[static_cast<size_t>(index)], index);
        if (result != nullptr && !environment->ExceptionCheck()) {
            session->recordArtworkTransfer(pictures[static_cast<size_t>(index)].data.size());
        }
        return result;
    } catch (...) {
        throwCurrentException(environment, "getArtwork");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetComplexPropertyKeys(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const TagLib::StringList keys = session->complexPropertyKeys("complexPropertyKeys");
        ComplexTransportBudget budget;
        budget.addItems(static_cast<uint64_t>(keys.size()), 1U, "complexPropertyKeys", *session);
        std::vector<std::string> result;
        result.reserve(static_cast<size_t>(keys.size()));
        for (const TagLib::String &key : keys) {
            const std::string utf8 = key.to8Bit(true);
            budget.addText(utf8, "A complex-property key", "complexPropertyKeys", *session);
            result.push_back(utf8);
        }
        return newStringArray(environment, result);
    } catch (...) {
        throwCurrentException(environment, "complexPropertyKeys");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetComplexProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle,
        jstring keyObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string keyUtf8 = readJavaString(environment, keyObject,
                "A complex-property key", "complexProperties", session->maxTextFieldBytes());
        ComplexTransportBudget keyBudget;
        keyBudget.addText(keyUtf8, "A complex-property key", "complexProperties", *session);
        const TagLib::String key(keyUtf8, TagLib::String::UTF8);
        const TagLib::List<TagLib::VariantMap> values =
                session->complexProperties(key, "complexProperties");
        validateComplexPropertiesSnapshot(values, *session, "complexProperties");
        return newNativeComplexProperties(environment, values);
    } catch (...) {
        throwCurrentException(environment, "complexProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetComplexProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle,
        jstring keyObject,
        jobjectArray values
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return JNI_FALSE;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("setComplexProperties");
        const std::string keyUtf8 = readJavaString(environment, keyObject,
                "A complex-property key", "setComplexProperties", session->maxTextFieldBytes());
        ComplexTransportBudget keyBudget;
        keyBudget.addText(keyUtf8, "A complex-property key", "setComplexProperties", *session);
        const TagLib::List<TagLib::VariantMap> properties =
                readNativeComplexProperties(environment, values, *session, "setComplexProperties");
        if (environment->ExceptionCheck()) return JNI_FALSE;
        return session->setComplexProperties(
                TagLib::String(keyUtf8, TagLib::String::UTF8), properties) ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "setComplexProperties");
        return JNI_FALSE;
    }
}


extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetTagProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject,
        jobjectArray propertyKeys, jobjectArray propertyValues
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "setTagProperties", session->maxTextFieldBytes());
        session->ensureWritable("setTagProperties");
        TagLib::PropertyMap properties = readPropertyMap(
                environment, propertyKeys, propertyValues, *session, "setTagProperties");
        if (environment->ExceptionCheck()) return nullptr;
        return newNativeWriteResult(environment,
                session->mutateTagProperties(type, "setTagProperties", 0, properties));
    } catch (...) { throwCurrentException(environment, "setTagProperties"); return nullptr; }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeUpdateTagProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject,
        jobjectArray propertyKeys, jobjectArray propertyValues
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "updateTagProperties", session->maxTextFieldBytes());
        TagLib::PropertyMap properties = readPropertyMap(
                environment, propertyKeys, propertyValues, *session, "updateTagProperties");
        if (environment->ExceptionCheck()) return nullptr;
        return newNativeWriteResult(environment,
                session->mutateTagProperties(type, "updateTagProperties", 1, properties));
    } catch (...) { throwCurrentException(environment, "updateTagProperties"); return nullptr; }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeMergeTagProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject,
        jobjectArray propertyKeys, jobjectArray propertyValues
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "mergeTagProperties", session->maxTextFieldBytes());
        TagLib::PropertyMap properties = readPropertyMap(
                environment, propertyKeys, propertyValues, *session, "mergeTagProperties");
        if (environment->ExceptionCheck()) return nullptr;
        return newNativeWriteResult(environment,
                session->mutateTagProperties(type, "mergeTagProperties", 2, properties));
    } catch (...) { throwCurrentException(environment, "mergeTagProperties"); return nullptr; }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveTagProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject,
        jobjectArray propertyKeys
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "removeTagProperties", session->maxTextFieldBytes());
        TagLib::StringList keys = readPropertyKeys(
                environment, propertyKeys, *session, "removeTagProperties");
        if (environment->ExceptionCheck()) return nullptr;
        return newNativeWriteResult(environment,
                session->mutateTagProperties(type, "removeTagProperties", 3,
                        TagLib::PropertyMap(), keys));
    } catch (...) { throwCurrentException(environment, "removeTagProperties"); return nullptr; }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveTagUnsupportedProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject,
        jobjectArray keysObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "removeTagUnsupportedProperties", session->maxTextFieldBytes());
        TagLib::StringList keys = readUnsupportedKeys(environment, keysObject, *session);
        if (environment->ExceptionCheck()) return;
        session->removeTagUnsupportedProperties(type, keys);
    } catch (...) { throwCurrentException(environment, "removeTagUnsupportedProperties"); }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetTagComplexPropertyKeys(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "tagComplexPropertyKeys", session->maxTextFieldBytes());
        const TagLib::StringList keys = session->tagComplexPropertyKeys(type);
        ComplexTransportBudget budget;
        budget.addItems(static_cast<uint64_t>(keys.size()), 1U,
                "tagComplexPropertyKeys", *session);
        std::vector<std::string> result;
        result.reserve(static_cast<size_t>(keys.size()));
        for (const TagLib::String &key : keys) {
            const std::string utf8 = key.to8Bit(true);
            budget.addText(utf8, "A tag-family complex-property key",
                    "tagComplexPropertyKeys", *session);
            result.push_back(utf8);
        }
        return newStringArray(environment, result);
    } catch (...) { throwCurrentException(environment, "tagComplexPropertyKeys"); return nullptr; }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetTagComplexProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject,
        jstring keyObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "tagComplexProperties", session->maxTextFieldBytes());
        const std::string key = readJavaString(environment, keyObject,
                "A complex-property key", "tagComplexProperties", session->maxTextFieldBytes());
        const TagLib::List<TagLib::VariantMap> values =
                session->tagComplexProperties(type, TagLib::String(key, TagLib::String::UTF8));
        validateComplexPropertiesSnapshot(values, *session, "tagComplexProperties");
        return newNativeComplexProperties(environment, values);
    } catch (...) { throwCurrentException(environment, "tagComplexProperties"); return nullptr; }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetTagComplexProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jstring typeObject,
        jstring keyObject, jobjectArray valuesObject
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return JNI_FALSE;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const std::string type = readJavaString(environment, typeObject,
                "A tag-family type", "setTagComplexProperties", session->maxTextFieldBytes());
        const std::string key = readJavaString(environment, keyObject,
                "A complex-property key", "setTagComplexProperties", session->maxTextFieldBytes());
        const TagLib::List<TagLib::VariantMap> values =
                readNativeComplexProperties(environment, valuesObject, *session, "setTagComplexProperties");
        if (environment->ExceptionCheck()) return JNI_FALSE;
        return session->setTagComplexProperties(
                type, TagLib::String(key, TagLib::String::UTF8), values) ? JNI_TRUE : JNI_FALSE;
    } catch (...) { throwCurrentException(environment, "setTagComplexProperties"); return JNI_FALSE; }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle,
        jobjectArray propertyKeys,
        jobjectArray propertyValues
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("setProperties");
        const TagLib::PropertyMap properties = readPropertyMap(
                environment,
                propertyKeys,
                propertyValues,
                *session,
                "setProperties"
        );
        if (environment->ExceptionCheck()) return nullptr;
        const TagLib::PropertyMap unhandled = session->setProperties(properties);
        return newNativeWriteResult(environment, unhandled);
    } catch (...) {
        throwCurrentException(environment, "setProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeUpdateProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle,
        jobjectArray propertyKeys, jobjectArray propertyValues
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("updateProperties");
        const TagLib::PropertyMap properties = readPropertyMap(
                environment, propertyKeys, propertyValues, *session, "updateProperties");
        if (environment->ExceptionCheck()) return nullptr;
        return newNativeWriteResult(environment, session->updateProperties(properties));
    } catch (...) {
        throwCurrentException(environment, "updateProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeMergeProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle,
        jobjectArray propertyKeys, jobjectArray propertyValues
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("mergeProperties");
        const TagLib::PropertyMap properties = readPropertyMap(
                environment, propertyKeys, propertyValues, *session, "mergeProperties");
        if (environment->ExceptionCheck()) return nullptr;
        return newNativeWriteResult(environment, session->mergeProperties(properties));
    } catch (...) {
        throwCurrentException(environment, "mergeProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveProperties(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jobjectArray propertyKeys
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("removeProperties");
        const TagLib::StringList keys = readPropertyKeys(
                environment, propertyKeys, *session, "removeProperties");
        if (environment->ExceptionCheck()) return nullptr;
        return newNativeWriteResult(environment, session->removeProperties(keys));
    } catch (...) {
        throwCurrentException(environment, "removeProperties");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveUnsupportedProperties(
        JNIEnv *environment,
        jclass bridgeClass,
        jlong handle,
        jobjectArray keys
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->ensureWritable("removeUnsupportedProperties");
        const TagLib::StringList unsupportedKeys = readUnsupportedKeys(
                environment,
                keys,
                *session
        );
        if (environment->ExceptionCheck()) return;
        session->removeUnsupportedProperties(unsupportedKeys);
    } catch (...) {
        throwCurrentException(environment, "removeUnsupportedProperties");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSave(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint id3v2Version
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->saveAndVerify(id3v2Version);
    } catch (...) {
        throwCurrentException(environment, "save");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeInvalidateWriteState(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->invalidateWriteState();
    } catch (...) {
        throwCurrentException(environment, "invalidateWriteState");
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeIsWriteFailed(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return JNI_FALSE;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        return session->isWriteFailed() ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "isWriteFailed");
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jint JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativePublish(
        JNIEnv *environment, jclass bridgeClass, jlong handle,
        jint directoryDescriptor, jstring destinationName, jstring temporaryName
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return -1;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        std::shared_ptr<std::mutex> resourceMutex =
                acquireResourceMutex(session->sourceIdentity());
        std::lock_guard<std::mutex> resourceGuard(*resourceMutex);
        const std::string destination = readJavaString(
                environment, destinationName, "destinationName", "publish", 255U);
        const std::string temporary = readJavaString(
                environment, temporaryName, "temporaryName", "publish", 255U);
        if (environment->ExceptionCheck()) return -1;
        return session->publishLocal(
                directoryDescriptor, destination, temporary, resourceMutex);
    } catch (...) {
        throwCurrentException(environment, "publish");
        return -1;
    }
}

extern "C" JNIEXPORT jint JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativePublishContentUri(
        JNIEnv *environment, jclass bridgeClass, jlong handle,
        jint destinationFileDescriptor
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return -1;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        std::shared_ptr<std::mutex> resourceMutex =
                acquireResourceMutex(session->sourceIdentity());
        std::lock_guard<std::mutex> resourceGuard(*resourceMutex);
        return session->publishContentUri(destinationFileDescriptor);
    } catch (...) {
        throwCurrentException(environment, "publishContentUri");
        return -1;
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

        std::shared_ptr<NativeSession> session;
        {
            std::lock_guard<std::mutex> guard(gRegistryMutex);
            const auto iterator = gSessions.find(handle);
            if (iterator == gSessions.end()) {
                return;
            }
            session = std::move(iterator->second);
            gSessions.erase(iterator);
        }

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

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeParseFlacPicture(
        JNIEnv *environment, jclass bridgeClass, jbyteArray payload
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        if (payload == nullptr) {
            throw NativeFailure(kInvalidArgument, "parseFlacPicture", "payload must not be null.");
        }
        const jsize byteCount = environment->GetArrayLength(payload);
        constexpr jsize kMaximumPayload = 0x00FFFFFF;
        if (byteCount < 0 || byteCount > kMaximumPayload) {
            throw NativeFailure(kResourceLimit, "parseFlacPicture",
                    "FLAC metadata block payload exceeds 0xFFFFFF bytes.", 0,
                    "maxFlacMetadataBlockBytes", byteCount, kMaximumPayload);
        }
        std::vector<jbyte> bytes(static_cast<size_t>(byteCount));
        if (byteCount > 0) {
            environment->GetByteArrayRegion(payload, 0, byteCount, bytes.data());
            if (environment->ExceptionCheck()) return nullptr;
        }
        if (bytes.size() < 32U) {
            throw NativeFailure(kInvalidFile, "parseFlacPicture",
                    "The FLAC PICTURE metadata block payload is truncated.");
        }
        const auto readUInt32 = [&bytes](size_t offset) -> uint32_t {
            return (static_cast<uint32_t>(static_cast<uint8_t>(bytes[offset])) << 24U)
                    | (static_cast<uint32_t>(static_cast<uint8_t>(bytes[offset + 1U])) << 16U)
                    | (static_cast<uint32_t>(static_cast<uint8_t>(bytes[offset + 2U])) << 8U)
                    | static_cast<uint32_t>(static_cast<uint8_t>(bytes[offset + 3U]));
        };
        size_t offset = 0U;
        const uint32_t encodedPictureType = readUInt32(offset);
        offset += 4U;
        if (encodedPictureType > 31U) {
            throw NativeFailure(kInvalidFile, "parseFlacPicture",
                    "The FLAC PICTURE type is outside TagLib's supported enum range.");
        }
        const uint32_t mimeLength = readUInt32(offset);
        offset += 4U;
        if (static_cast<uint64_t>(mimeLength) > bytes.size() - offset
                || bytes.size() - offset - static_cast<size_t>(mimeLength) < 24U) {
            throw NativeFailure(kInvalidFile, "parseFlacPicture",
                    "The FLAC PICTURE MIME type length is invalid.");
        }
        offset += static_cast<size_t>(mimeLength);
        const uint32_t descriptionLength = readUInt32(offset);
        offset += 4U;
        if (static_cast<uint64_t>(descriptionLength) > bytes.size() - offset
                || bytes.size() - offset - static_cast<size_t>(descriptionLength) < 20U) {
            throw NativeFailure(kInvalidFile, "parseFlacPicture",
                    "The FLAC PICTURE description length is invalid.");
        }
        offset += static_cast<size_t>(descriptionLength);
        const uint32_t width = readUInt32(offset);
        const uint32_t height = readUInt32(offset + 4U);
        const uint32_t colorDepth = readUInt32(offset + 8U);
        const uint32_t numberOfColors = readUInt32(offset + 12U);
        const uint32_t imageLength = readUInt32(offset + 16U);
        offset += 20U;
        if (width > static_cast<uint32_t>(std::numeric_limits<jint>::max())
                || height > static_cast<uint32_t>(std::numeric_limits<jint>::max())
                || colorDepth > static_cast<uint32_t>(std::numeric_limits<jint>::max())
                || numberOfColors > static_cast<uint32_t>(std::numeric_limits<jint>::max())
                || static_cast<uint64_t>(imageLength) != bytes.size() - offset) {
            throw NativeFailure(kInvalidFile, "parseFlacPicture",
                    "The FLAC PICTURE dimensions or image data length are invalid.");
        }
        const char *inputData = bytes.empty()
                ? "" : reinterpret_cast<const char *>(bytes.data());
        const TagLib::ByteVector input(inputData, static_cast<unsigned int>(bytes.size()));
        TagLib::FLAC::Picture picture;
        if (!picture.parse(input)) {
            throw NativeFailure(kInvalidFile, "parseFlacPicture",
                    "The FLAC PICTURE metadata block payload is malformed.");
        }
        const TagLib::ByteVector image = picture.data();
        if (image.size() > static_cast<unsigned int>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "parseFlacPicture",
                    "The FLAC picture data exceeds the JNI array limit.");
        }
        jclass dtoClass = environment->FindClass(
                "io/github/jub0h/taglib/android/internal/NativeFlacMetadataBlock");
        if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
        jmethodID constructor = environment->GetMethodID(dtoClass, "<init>",
                "(IIJLjava/lang/String;Ljava/lang/String;IIII[B)V");
        if (constructor == nullptr || environment->ExceptionCheck()) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        const std::string mime = picture.mimeType().to8Bit(true);
        const std::string description = picture.description().to8Bit(true);
        jstring mimeString = newUtf8String(environment, mime);
        jstring descriptionString = newUtf8String(environment, description);
        jbyteArray imageData = environment->NewByteArray(static_cast<jsize>(image.size()));
        if (mimeString == nullptr || descriptionString == nullptr || imageData == nullptr
                || environment->ExceptionCheck()) {
            if (mimeString != nullptr) environment->DeleteLocalRef(mimeString);
            if (descriptionString != nullptr) environment->DeleteLocalRef(descriptionString);
            if (imageData != nullptr) environment->DeleteLocalRef(imageData);
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        if (!image.isEmpty()) {
            environment->SetByteArrayRegion(imageData, 0, static_cast<jsize>(image.size()),
                    reinterpret_cast<const jbyte *>(image.data()));
        }
        jobject result = nullptr;
        if (!environment->ExceptionCheck()) {
            result = environment->NewObject(dtoClass, constructor,
                    static_cast<jint>(picture.code()), static_cast<jint>(picture.type()),
                    static_cast<jlong>(input.size()), mimeString, descriptionString,
                    static_cast<jint>(picture.width()), static_cast<jint>(picture.height()),
                    static_cast<jint>(picture.colorDepth()), static_cast<jint>(picture.numColors()),
                    imageData);
        }
        environment->DeleteLocalRef(mimeString);
        environment->DeleteLocalRef(descriptionString);
        environment->DeleteLocalRef(imageData);
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "parseFlacPicture");
        return nullptr;
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRenderFlacPicture(
        JNIEnv *environment, jclass bridgeClass, jint pictureType, jstring mimeType,
        jstring description, jint width, jint height, jint colorDepth,
        jint numberOfColors, jbyteArray data
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        constexpr jsize kMaximumPayload = 0x00FFFFFF;
        constexpr uint64_t kMaximumTextBytes = 1024ULL * 1024ULL;
        if (pictureType < 0 || pictureType > 31 || width < 0 || height < 0
                || colorDepth < 0 || numberOfColors < 0 || data == nullptr) {
            throw NativeFailure(kInvalidArgument, "renderFlacPicture",
                    "The FLAC PICTURE fields contain an invalid value.");
        }
        const std::string mime = readJavaString(environment, mimeType, "mimeType",
                "renderFlacPicture", kMaximumTextBytes);
        const std::string text = readJavaString(environment, description, "description",
                "renderFlacPicture", kMaximumTextBytes);
        if (environment->ExceptionCheck()) return nullptr;
        const jsize byteCount = environment->GetArrayLength(data);
        if (byteCount < 0 || byteCount > kMaximumPayload) {
            throw NativeFailure(kResourceLimit, "renderFlacPicture",
                    "FLAC picture data exceeds 0xFFFFFF bytes.", 0,
                    "maxFlacMetadataBlockBytes", byteCount, kMaximumPayload);
        }
        std::vector<jbyte> bytes(static_cast<size_t>(byteCount));
        if (byteCount > 0) {
            environment->GetByteArrayRegion(data, 0, byteCount, bytes.data());
            if (environment->ExceptionCheck()) return nullptr;
        }
        TagLib::FLAC::Picture picture;
        picture.setType(static_cast<TagLib::FLAC::Picture::Type>(pictureType));
        picture.setMimeType(TagLib::String(mime, TagLib::String::UTF8));
        picture.setDescription(TagLib::String(text, TagLib::String::UTF8));
        picture.setWidth(width);
        picture.setHeight(height);
        picture.setColorDepth(colorDepth);
        picture.setNumColors(numberOfColors);
        const char *imageData = bytes.empty()
                ? "" : reinterpret_cast<const char *>(bytes.data());
        picture.setData(TagLib::ByteVector(imageData, static_cast<unsigned int>(bytes.size())));
        const TagLib::ByteVector rendered = picture.render();
        if (rendered.size() > static_cast<unsigned int>(kMaximumPayload)) {
            throw NativeFailure(kResourceLimit, "renderFlacPicture",
                    "The serialized FLAC PICTURE payload exceeds 0xFFFFFF bytes.", 0,
                    "maxFlacMetadataBlockBytes", static_cast<jlong>(rendered.size()),
                    kMaximumPayload);
        }
        jbyteArray result = environment->NewByteArray(static_cast<jsize>(rendered.size()));
        if (result == nullptr || environment->ExceptionCheck()) return nullptr;
        if (!rendered.isEmpty()) {
            environment->SetByteArrayRegion(result, 0, static_cast<jsize>(rendered.size()),
                    reinterpret_cast<const jbyte *>(rendered.data()));
        }
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "renderFlacPicture");
        return nullptr;
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRenderFlacUnknown(
        JNIEnv *environment, jclass bridgeClass, jint typeCode, jbyteArray payload
) {
    (void) bridgeClass;
    try {
        if (environment->ExceptionCheck()) return nullptr;
        constexpr jsize kMaximumPayload = 0x00FFFFFF;
        if (typeCode < 7 || typeCode > 126 || payload == nullptr) {
            throw NativeFailure(kInvalidArgument, "renderFlacUnknown",
                    "Unknown FLAC metadata block type must be in 7..126 and payload must not be null.");
        }
        const jsize byteCount = environment->GetArrayLength(payload);
        if (byteCount < 0 || byteCount > kMaximumPayload) {
            throw NativeFailure(kResourceLimit, "renderFlacUnknown",
                    "FLAC metadata block payload exceeds 0xFFFFFF bytes.", 0,
                    "maxFlacMetadataBlockBytes", byteCount, kMaximumPayload);
        }
        std::vector<jbyte> bytes(static_cast<size_t>(byteCount));
        if (byteCount > 0) {
            environment->GetByteArrayRegion(payload, 0, byteCount, bytes.data());
            if (environment->ExceptionCheck()) return nullptr;
        }
        const char *inputData = bytes.empty()
                ? "" : reinterpret_cast<const char *>(bytes.data());
        const TagLib::ByteVector input(inputData, static_cast<unsigned int>(bytes.size()));
        const TagLib::FLAC::UnknownMetadataBlock block(typeCode, input);
        const TagLib::ByteVector rendered = block.render();
        jbyteArray result = environment->NewByteArray(static_cast<jsize>(rendered.size()));
        if (result == nullptr || environment->ExceptionCheck()) return nullptr;
        if (!rendered.isEmpty()) {
            environment->SetByteArrayRegion(result, 0, static_cast<jsize>(rendered.size()),
                    reinterpret_cast<const jbyte *>(rendered.data()));
        }
        return environment->ExceptionCheck() ? nullptr : result;
    } catch (...) {
        throwCurrentException(environment, "renderFlacUnknown");
        return nullptr;
    }
}
