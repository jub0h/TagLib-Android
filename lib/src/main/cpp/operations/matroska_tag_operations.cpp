#include "native_bridge_internal.h"

#include "matroska/matroskafile.h"
#include "matroska/matroskasimpletag.h"
#include "matroska/matroskatag.h"

namespace taglib_android::internal {
namespace {

bool addWithin(uint64_t value, uint64_t maximum, uint64_t *total) {
    if (total == nullptr || value > maximum - std::min(*total, maximum)) {
        return false;
    }
    *total += value;
    return true;
}

bool isValidTargetType(jint value) {
    switch (value) {
        case 0:
        case 10:
        case 20:
        case 30:
        case 40:
        case 50:
        case 60:
        case 70:
            return true;
        default:
            return false;
    }
}

std::string toUtf8(const TagLib::String &value) {
    return value.to8Bit(true);
}

void validateText(
        const std::string &value,
        const char *fieldName,
        const char *operation,
        uint64_t maxTextFieldBytes,
        uint64_t maxMetadataBytes,
        uint64_t *totalBytes,
        uint64_t *totalFields,
        uint64_t maxTextFields,
        bool rejectNul
) {
    const uint64_t size = static_cast<uint64_t>(value.size());
    if (size > maxTextFieldBytes) {
        throw NativeFailure(kResourceLimit, operation,
                std::string("Matroska SimpleTag ") + fieldName
                        + " exceeds maxTextFieldBytes.",
                0, "maxTextFieldBytes", static_cast<jlong>(size),
                static_cast<jlong>(maxTextFieldBytes));
    }
    if (rejectNul && value.find('\0') != std::string::npos) {
        throw NativeFailure(kInvalidArgument, operation,
                std::string("Matroska SimpleTag ") + fieldName
                        + " must not contain NUL characters.");
    }
    if (!addWithin(size, maxMetadataBytes, totalBytes)) {
        throw NativeFailure(kResourceLimit, operation,
                "Matroska SimpleTag data exceeds maxMetadataBytes.",
                0, "maxMetadataBytes", static_cast<jlong>(size),
                static_cast<jlong>(maxMetadataBytes));
    }
    if (!addWithin(1U, maxTextFields, totalFields)) {
        throw NativeFailure(kResourceLimit, operation,
                "Matroska SimpleTag text fields exceed maxTextFields.",
                0, "maxTextFields", static_cast<jlong>(*totalFields + 1U),
                static_cast<jlong>(maxTextFields));
    }
}

void validateRecord(
        const NativeMatroskaSimpleTagRecord &record,
        uint64_t maxTextFieldBytes,
        uint64_t maxMetadataBytes,
        uint64_t maxTextFields,
        const char *operation,
        bool forWrite,
        uint64_t *totalBytes,
        uint64_t *totalFields
) {
    if (forWrite && record.name.empty()) {
        throw NativeFailure(kInvalidArgument, operation,
                "Matroska SimpleTag names must not be empty.");
    }
    validateText(record.name, "name", operation, maxTextFieldBytes,
            maxMetadataBytes, totalBytes, totalFields, maxTextFields, forWrite);
    validateText(record.language, "language", operation, maxTextFieldBytes,
            maxMetadataBytes, totalBytes, totalFields, maxTextFields, forWrite);
    if (record.isBinary) {
        if (!record.value.empty()) {
            throw NativeFailure(kInvalidArgument, operation,
                    "Binary Matroska SimpleTags must not also contain a text value.");
        }
        if (!addWithin(static_cast<uint64_t>(record.binaryValue.size()),
                maxMetadataBytes, totalBytes)) {
            throw NativeFailure(kResourceLimit, operation,
                    "Matroska SimpleTag binary data exceeds maxMetadataBytes.",
                    0, "maxMetadataBytes",
                    static_cast<jlong>(record.binaryValue.size()),
                    static_cast<jlong>(maxMetadataBytes));
        }
    } else {
        if (!record.binaryValue.empty()) {
            throw NativeFailure(kInvalidArgument, operation,
                    "Text Matroska SimpleTags must not also contain binary data.");
        }
        validateText(record.value, "value", operation, maxTextFieldBytes,
                maxMetadataBytes, totalBytes, totalFields, maxTextFields, forWrite);
    }
    if (forWrite && !isValidTargetType(record.targetTypeValue)) {
        throw NativeFailure(kInvalidArgument, operation,
                "The Matroska SimpleTag target type is not a defined TagLib 2.3.2 value.");
    }
}

void validateCollection(
        const std::vector<NativeMatroskaSimpleTagRecord> &records,
        const NativeSession &session,
        const char *operation
) {
    const uint64_t count = static_cast<uint64_t>(records.size());
    if (count > session.maxContainerItemsPerLevel()
            || count > session.maxTotalContainerItems()) {
        throw NativeFailure(kResourceLimit, operation,
                "Matroska SimpleTag count exceeds the configured container item limits.",
                0, "maxContainerItemsPerLevel", static_cast<jlong>(count),
                static_cast<jlong>(std::min(session.maxContainerItemsPerLevel(),
                        session.maxTotalContainerItems())));
    }
    if (count > 0U && session.maxContainerDepth() < 1U) {
        throw NativeFailure(kResourceLimit, operation,
                "Matroska SimpleTags exceed maxContainerDepth.", 0,
                "maxContainerDepth", 1, static_cast<jlong>(session.maxContainerDepth()));
    }
    uint64_t totalBytes = 0U;
    uint64_t totalFields = 0U;
    for (const NativeMatroskaSimpleTagRecord &record : records) {
        validateRecord(record, session.maxTextFieldBytes(), session.maxMetadataBytes(),
                session.maxTextFields(), operation, false, &totalBytes, &totalFields);
    }
}

TagLib::Matroska::SimpleTag makeSimpleTag(const NativeMatroskaSimpleTagRecord &record) {
    const TagLib::String name(record.name, TagLib::String::UTF8);
    const TagLib::String language(record.language, TagLib::String::UTF8);
    const auto target = static_cast<TagLib::Matroska::SimpleTag::TargetTypeValue>(
            record.targetTypeValue);
    if (record.isBinary) {
        TagLib::ByteVector data;
        if (!record.binaryValue.empty()) {
            data = TagLib::ByteVector(
                    reinterpret_cast<const char *>(record.binaryValue.data()),
                    static_cast<unsigned int>(record.binaryValue.size()));
        }
        return TagLib::Matroska::SimpleTag(name, data, target, language,
                record.defaultLanguage, record.trackUid, record.editionUid,
                record.chapterUid, record.attachmentUid);
    }
    const TagLib::String value(record.value, TagLib::String::UTF8);
    return TagLib::Matroska::SimpleTag(name, value, target, language,
            record.defaultLanguage, record.trackUid, record.editionUid,
            record.chapterUid, record.attachmentUid);
}

} // namespace

std::vector<NativeMatroskaSimpleTagRecord> NativeSession::matroskaSimpleTags() {
    ensureOpen("matroskaSimpleTags");
    if (format_ != Format::MATROSKA) {
        throw NativeFailure(kUnsupportedFormat, "matroskaSimpleTags",
                "Matroska SimpleTags are available only for Matroska sessions.");
    }
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("matroskaSimpleTags");

    auto *file = dynamic_cast<TagLib::Matroska::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, "matroskaSimpleTags",
                "The Matroska parser is unavailable.");
    }
    TagLib::Matroska::Tag *tag = file->tag(false);
    if (tag == nullptr) {
        verifyStream("matroskaSimpleTags");
        return {};
    }

    const TagLib::Matroska::SimpleTagsList &simpleTags = tag->simpleTagsList();
    const uint64_t count = static_cast<uint64_t>(simpleTags.size());
    if (count > maxContainerItemsPerLevel()
            || count > maxTotalContainerItems()) {
        throw NativeFailure(kResourceLimit, "matroskaSimpleTags",
                "Matroska SimpleTag count exceeds the configured container item limits.",
                0, "maxContainerItemsPerLevel", static_cast<jlong>(count),
                static_cast<jlong>(std::min(maxContainerItemsPerLevel(), maxTotalContainerItems())));
    }
    if (count > 0U && maxContainerDepth() < 1U) {
        throw NativeFailure(kResourceLimit, "matroskaSimpleTags",
                "Matroska SimpleTags exceed maxContainerDepth.", 0,
                "maxContainerDepth", 1, static_cast<jlong>(maxContainerDepth()));
    }

    std::vector<NativeMatroskaSimpleTagRecord> result;
    result.reserve(simpleTags.size());
    for (const TagLib::Matroska::SimpleTag &simpleTag : simpleTags) {
        NativeMatroskaSimpleTagRecord record;
        record.name = toUtf8(simpleTag.name());
        record.language = toUtf8(simpleTag.language());
        record.defaultLanguage = simpleTag.defaultLanguageFlag();
        record.targetTypeValue = static_cast<jint>(simpleTag.targetTypeValue());
        record.trackUid = static_cast<uint64_t>(simpleTag.trackUid());
        record.editionUid = static_cast<uint64_t>(simpleTag.editionUid());
        record.chapterUid = static_cast<uint64_t>(simpleTag.chapterUid());
        record.attachmentUid = static_cast<uint64_t>(simpleTag.attachmentUid());
        record.isBinary = simpleTag.type() == TagLib::Matroska::SimpleTag::BinaryType;
        if (record.isBinary) {
            const TagLib::ByteVector data = simpleTag.toByteVector();
            record.binaryValue.reserve(data.size());
            for (unsigned int index = 0; index < data.size(); ++index) {
                record.binaryValue.push_back(static_cast<uint8_t>(
                        static_cast<unsigned char>(data[index])));
            }
        } else {
            record.value = toUtf8(simpleTag.toString());
        }
        result.push_back(std::move(record));
    }
    validateCollection(result, *this, "matroskaSimpleTags");
    verifyStream("matroskaSimpleTags");
    return result;
}

bool NativeSession::addMatroskaSimpleTag(const NativeMatroskaSimpleTagRecord &record) {
    ensureWritable("addMatroskaSimpleTag");
    if (format_ != Format::MATROSKA) {
        throw NativeFailure(kUnsupportedFormat, "addMatroskaSimpleTag",
                "Matroska SimpleTags are available only for Matroska sessions.");
    }
    uint64_t inputBytes = 0U;
    uint64_t inputFields = 0U;
    validateRecord(record, maxTextFieldBytes(), maxMetadataBytes(), maxTextFields(),
            "addMatroskaSimpleTag", true, &inputBytes, &inputFields);
    auto *file = dynamic_cast<TagLib::Matroska::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, "addMatroskaSimpleTag",
                "The Matroska parser is unavailable.");
    }
    auto resultingTags = matroskaSimpleTags();
    resultingTags.push_back(record);
    validateCollection(resultingTags, *this, "addMatroskaSimpleTag");
    try {
        TagLib::Matroska::Tag *tag = file->tag(true);
        if (tag == nullptr) {
            throw NativeFailure(kInvalidFile, "addMatroskaSimpleTag",
                    "TagLib could not create the Matroska Tags container.");
        }
        if (static_cast<uint64_t>(tag->simpleTagsList().size())
                >= maxContainerItemsPerLevel()) {
            throw NativeFailure(kResourceLimit, "addMatroskaSimpleTag",
                    "The Matroska SimpleTag count would exceed maxContainerItemsPerLevel.");
        }
        tag->addSimpleTag(makeSimpleTag(record));
        matroskaTagsModified_ = true;
        saved_ = false;
        hasMutations_ = true;
        verifyStream("addMatroskaSimpleTag");
        return true;
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

bool NativeSession::replaceMatroskaSimpleTag(
        unsigned int index,
        const NativeMatroskaSimpleTagRecord &record
) {
    ensureWritable("replaceMatroskaSimpleTag");
    if (format_ != Format::MATROSKA) {
        throw NativeFailure(kUnsupportedFormat, "replaceMatroskaSimpleTag",
                "Matroska SimpleTags are available only for Matroska sessions.");
    }
    uint64_t inputBytes = 0U;
    uint64_t inputFields = 0U;
    validateRecord(record, maxTextFieldBytes(), maxMetadataBytes(), maxTextFields(),
            "replaceMatroskaSimpleTag", true, &inputBytes, &inputFields);
    auto *file = dynamic_cast<TagLib::Matroska::File *>(file_.get());
    TagLib::Matroska::Tag *tag = file == nullptr ? nullptr : file->tag(false);
    if (tag == nullptr || index >= tag->simpleTagsList().size()) return false;
    auto resultingTags = matroskaSimpleTags();
    resultingTags[index] = record;
    validateCollection(resultingTags, *this, "replaceMatroskaSimpleTag");
    try {
        tag->removeSimpleTag(index);
        tag->insertSimpleTag(index, makeSimpleTag(record));
        matroskaTagsModified_ = true;
        saved_ = false;
        hasMutations_ = true;
        verifyStream("replaceMatroskaSimpleTag");
        return true;
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

bool NativeSession::removeMatroskaSimpleTag(unsigned int index) {
    ensureWritable("removeMatroskaSimpleTag");
    if (format_ != Format::MATROSKA) {
        throw NativeFailure(kUnsupportedFormat, "removeMatroskaSimpleTag",
                "Matroska SimpleTags are available only for Matroska sessions.");
    }
    auto *file = dynamic_cast<TagLib::Matroska::File *>(file_.get());
    TagLib::Matroska::Tag *tag = file == nullptr ? nullptr : file->tag(false);
    if (tag == nullptr || index >= tag->simpleTagsList().size()) return false;
    try {
        tag->removeSimpleTag(index);
        matroskaTagsModified_ = true;
        saved_ = false;
        hasMutations_ = true;
        verifyStream("removeMatroskaSimpleTag");
        return true;
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

bool NativeSession::removeAllMatroskaSimpleTags() {
    ensureWritable("removeAllMatroskaSimpleTags");
    if (format_ != Format::MATROSKA) {
        throw NativeFailure(kUnsupportedFormat, "removeAllMatroskaSimpleTags",
                "Matroska SimpleTags are available only for Matroska sessions.");
    }
    auto *file = dynamic_cast<TagLib::Matroska::File *>(file_.get());
    TagLib::Matroska::Tag *tag = file == nullptr ? nullptr : file->tag(false);
    if (tag == nullptr || tag->simpleTagsList().isEmpty()) return false;
    try {
        tag->clearSimpleTags();
        matroskaTagsModified_ = true;
        saved_ = false;
        hasMutations_ = true;
        verifyStream("removeAllMatroskaSimpleTags");
        return true;
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

} // namespace taglib_android::internal
