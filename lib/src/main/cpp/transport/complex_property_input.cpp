#include "native_bridge_internal.h"

namespace taglib_android::internal {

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

void ComplexTransportBudget::addText(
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

void ComplexTransportBudget::addBytes(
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

void ComplexTransportBudget::addItems(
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
    jfieldID keysField = getFieldIdCached(environment, type, "keys", "[Ljava/lang/String;");
    jfieldID valuesField = getFieldIdCached(environment, type, "values",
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
    const jfieldID typeField = getFieldIdCached(environment, type, "type", "I");
    const jfieldID booleanField = getFieldIdCached(environment, type, "booleanValue", "Z");
    const jfieldID integerField = getFieldIdCached(environment, type, "integerValue", "J");
    const jfieldID decimalField = getFieldIdCached(environment, type, "decimalValue", "D");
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
        const jfieldID field = getFieldIdCached(environment, type, name, signature);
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

} // namespace taglib_android::internal
