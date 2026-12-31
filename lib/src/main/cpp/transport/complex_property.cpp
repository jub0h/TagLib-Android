#include "native_bridge_internal.h"

namespace taglib_android::internal {

jobject newNativeComplexValue(JNIEnv *environment, const TagLib::Variant &value) {
    ScopedJniLocalFrame localFrame(environment, 32);
    if (!localFrame.isActive()) return nullptr;
    jclass dtoClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeComplexValue");
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
    jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>",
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
            stringValue = newUtf8StringOrThrow(environment, utf8);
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
            jclass byteArrayClass = findClassCached(environment, "[B");
            if (byteArrayClass == nullptr || environment->ExceptionCheck()) break;
            bytesValues = environment->NewObjectArray(static_cast<jsize>(list.size()), byteArrayClass, nullptr);
            environment->DeleteLocalRef(byteArrayClass);
            if (bytesValues == nullptr || environment->ExceptionCheck()) break;
            jsize index = 0;
            for (const TagLib::ByteVector &bytes : list) {
                ScopedJniLocalFrame itemFrame(environment, 4);
                if (!itemFrame.isActive()) break;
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
            jclass valueClass = findClassCached(environment,
                    "io/github/jub0h/taglib/android/internal/NativeComplexValue");
            if (valueClass == nullptr || environment->ExceptionCheck()) break;
            listValues = environment->NewObjectArray(static_cast<jsize>(list.size()), valueClass, nullptr);
            environment->DeleteLocalRef(valueClass);
            if (listValues == nullptr || environment->ExceptionCheck()) break;
            jsize index = 0;
            for (const TagLib::Variant &item : list) {
                ScopedJniLocalFrame itemFrame(environment, 16);
                if (!itemFrame.isActive()) break;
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
            jclass valueClass = findClassCached(environment,
                    "io/github/jub0h/taglib/android/internal/NativeComplexValue");
            if (valueClass == nullptr || environment->ExceptionCheck()) break;
            mapValues = environment->NewObjectArray(static_cast<jsize>(map.size()), valueClass, nullptr);
            environment->DeleteLocalRef(valueClass);
            if (mapValues == nullptr || environment->ExceptionCheck()) break;
            jsize index = 0;
            for (auto iterator = map.cbegin(); iterator != map.cend(); ++iterator) {
                ScopedJniLocalFrame itemFrame(environment, 16);
                if (!itemFrame.isActive()) break;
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
    return localFrame.pop(result);
}

jobject newNativeComplexProperty(JNIEnv *environment, const TagLib::VariantMap &property) {
    ScopedJniLocalFrame localFrame(environment, 24);
    if (!localFrame.isActive()) return nullptr;
    std::vector<std::string> keys;
    keys.reserve(static_cast<size_t>(property.size()));
    for (auto iterator = property.cbegin(); iterator != property.cend(); ++iterator) {
        keys.push_back(iterator->first.to8Bit(true));
    }
    jobjectArray keyArray = newStringArray(environment, keys);
    jclass valueClass = findClassCached(environment,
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
        ScopedJniLocalFrame itemFrame(environment, 16);
        if (!itemFrame.isActive()) return nullptr;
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
    jclass dtoClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeComplexProperty");
    if (dtoClass == nullptr || environment->ExceptionCheck()) {
        environment->DeleteLocalRef(keyArray);
        environment->DeleteLocalRef(valueArray);
        return nullptr;
    }
    jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>",
            "([Ljava/lang/String;[Lio/github/jub0h/taglib/android/internal/NativeComplexValue;)V");
    jobject result = constructor == nullptr || environment->ExceptionCheck()
            ? nullptr : environment->NewObject(dtoClass, constructor, keyArray, valueArray);
    environment->DeleteLocalRef(dtoClass);
    environment->DeleteLocalRef(keyArray);
    environment->DeleteLocalRef(valueArray);
    return localFrame.pop(result);
}

jobjectArray newNativeComplexProperties(
        JNIEnv *environment,
        const TagLib::List<TagLib::VariantMap> &properties
) {
    ScopedJniLocalFrame localFrame(environment, 12);
    if (!localFrame.isActive()) return nullptr;
    jclass dtoClass = findClassCached(environment,
            "io/github/jub0h/taglib/android/internal/NativeComplexProperty");
    if (dtoClass == nullptr || environment->ExceptionCheck()) return nullptr;
    jobjectArray result = environment->NewObjectArray(static_cast<jsize>(properties.size()),
            dtoClass, nullptr);
    environment->DeleteLocalRef(dtoClass);
    if (result == nullptr || environment->ExceptionCheck()) return nullptr;
    jsize index = 0;
    for (const TagLib::VariantMap &property : properties) {
        ScopedJniLocalFrame itemFrame(environment, 16);
        if (!itemFrame.isActive()) return nullptr;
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
    return static_cast<jobjectArray>(localFrame.pop(result));
}

jobjectArray newStringMatrix(
        JNIEnv *environment,
        const std::vector<std::vector<std::string>> &rows
) {
    ScopedJniLocalFrame localFrame(environment, 8);
    if (!localFrame.isActive()) return nullptr;
    jclass stringArrayClass = findClassCached(environment, "[Ljava/lang/String;");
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
        ScopedJniLocalFrame rowFrame(environment, 4);
        if (!rowFrame.isActive()) return nullptr;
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

    return static_cast<jobjectArray>(localFrame.pop(matrix));
}


} // namespace taglib_android::internal
