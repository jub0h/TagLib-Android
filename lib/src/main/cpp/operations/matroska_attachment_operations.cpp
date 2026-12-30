#include "native_bridge_internal.h"

#include <algorithm>
#include <limits>
#include <string>

#include "matroska/matroskaattachedfile.h"
#include "matroska/matroskaattachments.h"
#include "matroska/matroskafile.h"

namespace taglib_android::internal {
namespace {

bool addWithin(uint64_t value, uint64_t maximum, uint64_t *total) {
    if (total == nullptr || *total > maximum || value > maximum - *total) {
        return false;
    }
    *total += value;
    return true;
}

TagLib::Matroska::File *attachmentFile(TagLib::File *nativeFile, const char *operation) {
    auto *file = dynamic_cast<TagLib::Matroska::File *>(nativeFile);
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The Matroska session does not contain a valid Matroska file object.");
    }
    return file;
}

void validateAttachmentText(
        const std::string &value,
        const char *field,
        const char *operation,
        const NativeSession &session,
        uint64_t *metadataBytes,
        uint64_t *textFields,
        bool required
) {
    const uint64_t size = static_cast<uint64_t>(value.size());
    if (required && value.empty()) {
        throw NativeFailure(kInvalidArgument, operation,
                std::string("Matroska attachment ") + field + " must not be empty.");
    }
    if (size > session.maxTextFieldBytes()) {
        throw NativeFailure(kResourceLimit, operation,
                std::string("Matroska attachment ") + field + " exceeds maxTextFieldBytes.",
                0, "maxTextFieldBytes", static_cast<jlong>(size),
                static_cast<jlong>(session.maxTextFieldBytes()));
    }
    if (value.find('\0') != std::string::npos) {
        throw NativeFailure(kInvalidArgument, operation,
                std::string("Matroska attachment ") + field + " must not contain NUL.");
    }
    if (!addWithin(size, session.maxMetadataBytes(), metadataBytes)) {
        throw NativeFailure(kResourceLimit, operation,
                "Matroska attachment metadata exceeds maxMetadataBytes.",
                0, "maxMetadataBytes", static_cast<jlong>(size),
                static_cast<jlong>(session.maxMetadataBytes()));
    }
    if (!addWithin(1U, session.maxTextFields(), textFields)) {
        throw NativeFailure(kResourceLimit, operation,
                "Matroska attachment metadata exceeds maxTextFields.",
                0, "maxTextFields", static_cast<jlong>(*textFields),
                static_cast<jlong>(session.maxTextFields()));
    }
}

void validateAttachmentInput(
        const NativeMatroskaAttachmentInputRecord &input,
        const NativeSession &session,
        const char *operation,
        uint64_t *metadataBytes,
        uint64_t *textFields
) {
    validateAttachmentText(input.fileName, "file name", operation, session,
            metadataBytes, textFields, true);
    validateAttachmentText(input.mediaType, "MIME type", operation, session,
            metadataBytes, textFields, true);
    validateAttachmentText(input.description, "description", operation, session,
            metadataBytes, textFields, false);
    const uint64_t bytes = static_cast<uint64_t>(input.data.size());
    if (bytes == 0U) {
        throw NativeFailure(kInvalidArgument, operation,
                "Matroska attachment payloads must not be empty.");
    }
    if (bytes > session.maxAttachmentBytes()) {
        throw NativeFailure(kResourceLimit, operation,
                "The Matroska attachment exceeds maxAttachmentBytes.",
                0, "maxAttachmentBytes", static_cast<jlong>(bytes),
                static_cast<jlong>(session.maxAttachmentBytes()));
    }
    if (bytes > static_cast<uint64_t>(std::numeric_limits<unsigned int>::max())) {
        throw NativeFailure(kResourceLimit, operation,
                "The Matroska attachment exceeds TagLib's ByteVector size range.");
    }
}

uint64_t chooseUid(
        uint64_t requested,
        uint64_t preserved,
        const std::vector<NativeMatroskaAttachmentRecord> &current,
        const char *operation
) {
    const uint64_t candidate = requested != 0U ? requested : preserved;
    if (candidate != 0U) {
        for (const auto &item : current) {
            if (item.uid == candidate && item.uid != preserved) {
                throw NativeFailure(kInvalidArgument, operation,
                        "The Matroska attachment UID is already used by another attachment.");
            }
        }
        return candidate;
    }
    uint64_t generated = 1U;
    for (uint64_t attempt = 0U; attempt <= static_cast<uint64_t>(current.size()); ++attempt) {
        bool used = false;
        for (const auto &item : current) {
            if (item.uid == generated) {
                used = true;
                break;
            }
        }
        if (!used) return generated;
        if (generated == std::numeric_limits<uint64_t>::max()) generated = 1U;
        else ++generated;
    }
    throw NativeFailure(kInvalidArgument, operation,
            "A unique Matroska attachment UID could not be allocated.");
}

TagLib::Matroska::AttachedFile makeAttachedFile(
        const NativeMatroskaAttachmentInputRecord &input,
        uint64_t uid
) {
    TagLib::ByteVector data(
            reinterpret_cast<const char *>(input.data.data()),
            static_cast<unsigned int>(input.data.size()));
    return TagLib::Matroska::AttachedFile(
            data,
            TagLib::String(input.fileName, TagLib::String::UTF8),
            TagLib::String(input.mediaType, TagLib::String::UTF8),
            uid,
            TagLib::String(input.description, TagLib::String::UTF8));
}


} // namespace

std::vector<NativeMatroskaAttachmentRecord> NativeSession::matroskaAttachments() {
    constexpr const char *operation = "matroskaAttachments";
    ensureOpen(operation);
    if (format_ != Format::MATROSKA) {
        throw NativeFailure(kUnsupportedFormat, operation,
                "Matroska attachments are available only for Matroska sessions.");
    }
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);
    auto *file = attachmentFile(file_.get(), operation);
    std::vector<TagLib::Matroska::File::AttachmentInfo> source;
    const uint64_t maximumCount = std::min<uint64_t>({maxAttachmentCount_,
            static_cast<uint64_t>(maxContainerItemsPerLevel()),
            static_cast<uint64_t>(maxTotalContainerItems())});
    if (!file->attachmentInfoList(static_cast<std::size_t>(maximumCount), &source)) {
        const uint64_t exceededCount = maximumCount == std::numeric_limits<uint64_t>::max()
                ? maximumCount : maximumCount + 1U;
        throw NativeFailure(kResourceLimit, operation,
                "Matroska attachment count exceeds the configured count limits.",
                0, "maxAttachmentCount", static_cast<jlong>(std::min<uint64_t>(
                        exceededCount, static_cast<uint64_t>(std::numeric_limits<jlong>::max()))),
                static_cast<jlong>(std::min<uint64_t>(maximumCount,
                        static_cast<uint64_t>(std::numeric_limits<jlong>::max()))));
    }
    std::vector<NativeMatroskaAttachmentRecord> result;
    result.reserve(source.size());
    uint64_t aggregateBytes = 0U;
    uint64_t metadataBytes = 0U;
    uint64_t textFields = 0U;
    for (size_t index = 0; index < source.size(); ++index) {
        const auto &item = source[index];
        if (item.dataSize < 0) {
            throw NativeFailure(kInvalidFile, operation,
                    "A Matroska attachment reports a negative payload size.");
        }
        const uint64_t dataSize = static_cast<uint64_t>(item.dataSize);
        if (!addWithin(dataSize, maxTotalAttachmentBytes_, &aggregateBytes)) {
            throw NativeFailure(kResourceLimit, operation,
                    "Matroska attachment payloads exceed maxTotalAttachmentBytes.",
                    0, "maxTotalAttachmentBytes",
                    static_cast<jlong>(std::min<uint64_t>(
                            dataSize > std::numeric_limits<uint64_t>::max() - aggregateBytes
                                    ? std::numeric_limits<uint64_t>::max() : aggregateBytes + dataSize,
                            static_cast<uint64_t>(std::numeric_limits<jlong>::max()))),
                    static_cast<jlong>(maxTotalAttachmentBytes_));
        }
        NativeMatroskaAttachmentRecord record;
        record.index = static_cast<jint>(index);
        record.fileName = item.fileName.to8Bit(true);
        record.mediaType = item.mediaType.to8Bit(true);
        record.description = item.description.to8Bit(true);
        record.uid = static_cast<uint64_t>(item.uid);
        record.sizeBytes = dataSize;
        validateAttachmentText(record.fileName, "file name", operation, *this,
                &metadataBytes, &textFields, false);
        validateAttachmentText(record.mediaType, "MIME type", operation, *this,
                &metadataBytes, &textFields, false);
        validateAttachmentText(record.description, "description", operation, *this,
                &metadataBytes, &textFields, false);
        result.push_back(std::move(record));
    }
    verifyStream(operation);
    return result;
}

TagLib::ByteVector NativeSession::readMatroskaAttachment(unsigned int index) {
    constexpr const char *operation = "readMatroskaAttachment";
    const auto attachments = matroskaAttachments();
    if (index >= attachments.size()) {
        throw NativeFailure(kInvalidArgument, operation,
                "No Matroska attachment exists at the requested index.");
    }
    const uint64_t size = attachments[index].sizeBytes;
    if (size > maxAttachmentBytes_ || size > maxSingleReadBytes_
            || size > static_cast<uint64_t>(std::numeric_limits<jsize>::max())) {
        const uint64_t maximum = std::min({maxAttachmentBytes_,
                static_cast<uint64_t>(maxSingleReadBytes_),
                static_cast<uint64_t>(std::numeric_limits<jsize>::max())});
        throw NativeFailure(kResourceLimit, operation,
                "The selected Matroska attachment exceeds the configured single-attachment read limit.",
                0, "maxAttachmentBytes", static_cast<jlong>(size),
                static_cast<jlong>(maximum));
    }
    auto *file = attachmentFile(file_.get(), operation);
    TagLib::ByteVector data;
    if (!file->readAttachmentData(index, static_cast<TagLib::offset_t>(maxAttachmentBytes_), &data)
            || static_cast<uint64_t>(data.size()) != size) {
        verifyStream(operation);
        throw NativeFailure(kInvalidFile, operation,
                "TagLib could not read the complete selected Matroska attachment while preserving the stream position.");
    }
    verifyStream(operation);
    return data;
}

bool NativeSession::addMatroskaAttachment(
        const NativeMatroskaAttachmentInputRecord &attachment
) {
    constexpr const char *operation = "addMatroskaAttachment";
    ensureWritable(operation);
    auto current = matroskaAttachments();
    uint64_t metadataBytes = 0U;
    uint64_t textFields = 0U;
    for (const auto &item : current) {
        validateAttachmentText(item.fileName, "file name", operation, *this,
                &metadataBytes, &textFields, false);
        validateAttachmentText(item.mediaType, "MIME type", operation, *this,
                &metadataBytes, &textFields, false);
        validateAttachmentText(item.description, "description", operation, *this,
                &metadataBytes, &textFields, false);
    }
    validateAttachmentInput(attachment, *this, operation, &metadataBytes, &textFields);
    if (current.size() >= maxAttachmentCount_) {
        throw NativeFailure(kResourceLimit, operation,
                "Adding this attachment would exceed maxAttachmentCount.",
                0, "maxAttachmentCount", static_cast<jlong>(current.size() + 1U),
                static_cast<jlong>(maxAttachmentCount_));
    }
    uint64_t aggregate = 0U;
    for (const auto &item : current) {
        if (!addWithin(item.sizeBytes, maxTotalAttachmentBytes_, &aggregate)) {
            throw NativeFailure(kResourceLimit, operation,
                    "Existing Matroska attachments exceed maxTotalAttachmentBytes.");
        }
    }
    if (!addWithin(static_cast<uint64_t>(attachment.data.size()),
            maxTotalAttachmentBytes_, &aggregate)) {
        throw NativeFailure(kResourceLimit, operation,
                "Adding this attachment would exceed maxTotalAttachmentBytes.",
                0, "maxTotalAttachmentBytes", static_cast<jlong>(std::min<uint64_t>(
                        static_cast<uint64_t>(attachment.data.size()) > std::numeric_limits<uint64_t>::max() - aggregate
                                ? std::numeric_limits<uint64_t>::max()
                                : aggregate + static_cast<uint64_t>(attachment.data.size()),
                        static_cast<uint64_t>(std::numeric_limits<jlong>::max()))),
                static_cast<jlong>(maxTotalAttachmentBytes_));
    }
    const uint64_t uid = chooseUid(attachment.uid, 0U, current, operation);
    auto *file = attachmentFile(file_.get(), operation);
    TagLib::Matroska::Attachments *container = file->attachments(true);
    if (container == nullptr) {
        throw NativeFailure(kNativeUnknown, operation,
                "TagLib could not create the Matroska Attachments element.");
    }
    container->addAttachedFile(makeAttachedFile(attachment, uid));
    matroskaAttachmentsModified_ = true;
    saved_ = false;
    hasMutations_ = true;
    verifyStream(operation);
    return true;
}

bool NativeSession::replaceMatroskaAttachment(
        unsigned int index,
        const NativeMatroskaAttachmentInputRecord &attachment
) {
    constexpr const char *operation = "replaceMatroskaAttachment";
    ensureWritable(operation);
    auto current = matroskaAttachments();
    if (index >= current.size()) return false;
    uint64_t metadataBytes = 0U;
    uint64_t textFields = 0U;
    for (size_t itemIndex = 0; itemIndex < current.size(); ++itemIndex) {
        if (itemIndex == index) continue;
        validateAttachmentText(current[itemIndex].fileName, "file name", operation, *this,
                &metadataBytes, &textFields, false);
        validateAttachmentText(current[itemIndex].mediaType, "MIME type", operation, *this,
                &metadataBytes, &textFields, false);
        validateAttachmentText(current[itemIndex].description, "description", operation, *this,
                &metadataBytes, &textFields, false);
    }
    validateAttachmentInput(attachment, *this, operation, &metadataBytes, &textFields);
    uint64_t aggregate = 0U;
    for (size_t itemIndex = 0; itemIndex < current.size(); ++itemIndex) {
        if (itemIndex != index
                && !addWithin(current[itemIndex].sizeBytes, maxTotalAttachmentBytes_, &aggregate)) {
            throw NativeFailure(kResourceLimit, operation,
                    "Existing Matroska attachments exceed maxTotalAttachmentBytes.");
        }
    }
    if (!addWithin(static_cast<uint64_t>(attachment.data.size()),
            maxTotalAttachmentBytes_, &aggregate)) {
        throw NativeFailure(kResourceLimit, operation,
                "Replacing this attachment would exceed maxTotalAttachmentBytes.",
                0, "maxTotalAttachmentBytes", static_cast<jlong>(std::min<uint64_t>(
                        static_cast<uint64_t>(attachment.data.size()) > std::numeric_limits<uint64_t>::max() - aggregate
                                ? std::numeric_limits<uint64_t>::max()
                                : aggregate + static_cast<uint64_t>(attachment.data.size()),
                        static_cast<uint64_t>(std::numeric_limits<jlong>::max()))),
                static_cast<jlong>(maxTotalAttachmentBytes_));
    }
    const uint64_t oldUid = current[index].uid;
    const uint64_t uid = chooseUid(attachment.uid, oldUid, current, operation);
    auto *file = attachmentFile(file_.get(), operation);
    TagLib::Matroska::Attachments *container = file->attachments(true);
    if (container == nullptr) {
        throw NativeFailure(kNativeUnknown, operation,
                "TagLib could not access the Matroska Attachments element.");
    }
    container->removeAttachedFile(oldUid);
    container->addAttachedFile(makeAttachedFile(attachment, uid));
    matroskaAttachmentsModified_ = true;
    saved_ = false;
    hasMutations_ = true;
    verifyStream(operation);
    return true;
}

bool NativeSession::removeMatroskaAttachment(unsigned int index) {
    constexpr const char *operation = "removeMatroskaAttachment";
    ensureWritable(operation);
    const auto current = matroskaAttachments();
    if (index >= current.size()) return false;
    auto *file = attachmentFile(file_.get(), operation);
    TagLib::Matroska::Attachments *container = file->attachments(true);
    if (container == nullptr) return false;
    container->removeAttachedFile(current[index].uid);
    matroskaAttachmentsModified_ = true;
    saved_ = false;
    hasMutations_ = true;
    verifyStream(operation);
    return true;
}

bool NativeSession::removeAllMatroskaAttachments() {
    constexpr const char *operation = "removeAllMatroskaAttachments";
    ensureWritable(operation);
    const auto current = matroskaAttachments();
    if (current.empty()) return false;
    auto *file = attachmentFile(file_.get(), operation);
    TagLib::Matroska::Attachments *container = file->attachments(true);
    if (container == nullptr) return false;
    container->clear();
    matroskaAttachmentsModified_ = true;
    saved_ = false;
    hasMutations_ = true;
    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
