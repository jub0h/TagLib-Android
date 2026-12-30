#include "native_bridge_internal.h"

#include "formats/wav/wav_info_fields.h"
#include "riff/wav/wavfile.h"

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace taglib_android::internal {
namespace {

bool addWithin(uint64_t amount, uint64_t maximum, uint64_t *total) {
    if (amount > maximum || *total > maximum - amount) return false;
    *total += amount;
    return true;
}

TagLib::RIFF::Info::Tag *wavInfoTag(
        NativeSession *session,
        bool create,
        const char *operation
) {
    TagLib::Tag *base = create
            ? session->tagForType("RIFF_INFO", true, operation)
            : session->tagForTypeIfPresent("RIFF_INFO", operation);
    if (base == nullptr) return nullptr;
    auto *tag = dynamic_cast<TagLib::RIFF::Info::Tag *>(base);
    if (tag == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The detected WAV file did not expose a compatible RIFF INFO tag.");
    }
    return tag;
}

void validateFieldId(
        const std::string &id,
        uint64_t maxTextFieldBytes,
        const char *operation
) {
    if (!isValidWavInfoFieldId(id)) {
        throw NativeFailure(kInvalidArgument, operation,
                "A WAV INFO field ID must contain exactly four valid ASCII bytes.");
    }
    if (static_cast<uint64_t>(id.size()) > maxTextFieldBytes) {
        throw NativeFailure(kResourceLimit, operation,
                "A WAV INFO field ID exceeds maxTextFieldBytes.");
    }
}

void validateFieldValue(
        const std::string &value,
        uint64_t maxTextFieldBytes,
        const char *operation
) {
    if (value.find('\0') != std::string::npos) {
        throw NativeFailure(kInvalidArgument, operation,
                "A WAV INFO field value must not contain NUL characters.");
    }
    if (static_cast<uint64_t>(value.size()) > maxTextFieldBytes) {
        throw NativeFailure(kResourceLimit, operation,
                "A WAV INFO field value exceeds maxTextFieldBytes.");
    }
}

uint64_t validateFieldMap(
        const TagLib::RIFF::Info::FieldListMap &fields,
        NativeSession &session,
        const char *operation
) {
    const uint64_t count = static_cast<uint64_t>(fields.size());
    if (count > session.maxContainerItemsPerLevel()
            || count > session.maxTotalContainerItems()) {
        throw NativeFailure(kResourceLimit, operation,
                "WAV INFO fields exceed the configured container item limits.");
    }
    if (count > session.maxTextFields()) {
        throw NativeFailure(kResourceLimit, operation,
                "WAV INFO fields exceed maxTextFields.");
    }

    uint64_t totalBytes = 0U;
    for (const auto &entry : fields) {
        const TagLib::ByteVector &fieldId = entry.first;
        if (fieldId.size() != 4U) {
            throw NativeFailure(kInvalidFile, operation,
                    "TagLib exposed a WAV INFO field ID with an invalid byte length.");
        }
        const std::string id(fieldId.data(), fieldId.size());
        if (static_cast<uint64_t>(id.size()) > session.maxTextFieldBytes()) {
            throw NativeFailure(kResourceLimit, operation,
                    "An existing WAV INFO field ID exceeds maxTextFieldBytes.");
        }
        if (!isValidWavInfoFieldId(id)) {
            throw NativeFailure(kInvalidFile, operation,
                    "TagLib exposed a WAV INFO field ID containing invalid ASCII bytes.");
        }
        const std::string value = wavInfoFieldValueUtf8(entry.second);
        if (static_cast<uint64_t>(value.size()) > session.maxTextFieldBytes()) {
            throw NativeFailure(kResourceLimit, operation,
                    "An existing WAV INFO value exceeds maxTextFieldBytes.");
        }
        if (value.find('\0') != std::string::npos) {
            throw NativeFailure(kInvalidFile, operation,
                    "An existing WAV INFO value contains an embedded NUL character.");
        }
        if (!addWithin(static_cast<uint64_t>(id.size()), session.maxMetadataBytes(),
                        &totalBytes)
                || !addWithin(static_cast<uint64_t>(value.size()), session.maxMetadataBytes(),
                        &totalBytes)) {
            throw NativeFailure(kResourceLimit, operation,
                    "WAV INFO fields exceed maxMetadataBytes.");
        }
    }
    return totalBytes;
}

std::vector<NativeWavInfoFieldRecord> snapshotFields(
        const TagLib::RIFF::Info::Tag &tag,
        NativeSession &session,
        const char *operation
) {
    // TagLib returns this map by value; all limits are checked before JNI DTO allocation.
    const TagLib::RIFF::Info::FieldListMap fields = tag.fieldListMap();
    validateFieldMap(fields, session, operation);

    std::vector<NativeWavInfoFieldRecord> result;
    if (fields.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw NativeFailure(kResourceLimit, operation,
                "The WAV INFO field count exceeds the JNI array limit.");
    }
    result.reserve(fields.size());
    for (const auto &entry : fields) {
        result.push_back(NativeWavInfoFieldRecord{
                std::string(entry.first.data(), entry.first.size()),
                wavInfoFieldValueUtf8(entry.second)
        });
    }
    return result;
}

void validateCandidateFieldMap(
        const TagLib::RIFF::Info::FieldListMap &current,
        const std::string &id,
        const std::string &value,
        NativeSession &session,
        const char *operation
) {
    uint64_t totalBytes = validateFieldMap(current, session, operation);
    const TagLib::ByteVector key = wavInfoFieldIdBytes(id);
    const auto found = current.find(key);
    const bool existed = found != current.end();
    uint64_t candidateCount = static_cast<uint64_t>(current.size());

    if (existed) {
        const uint64_t oldBytes = wavInfoFieldValueUtf8(found->second).size();
        totalBytes -= static_cast<uint64_t>(id.size());
        totalBytes -= oldBytes;
        --candidateCount;
    }
    if (!value.empty()) {
        if (!addWithin(static_cast<uint64_t>(id.size()), session.maxMetadataBytes(),
                        &totalBytes)
                || !addWithin(static_cast<uint64_t>(value.size()), session.maxMetadataBytes(),
                        &totalBytes)) {
            throw NativeFailure(kResourceLimit, operation,
                    "The resulting WAV INFO fields exceed maxMetadataBytes.");
        }
        ++candidateCount;
    }
    if (candidateCount > session.maxContainerItemsPerLevel()
            || candidateCount > session.maxTotalContainerItems()) {
        throw NativeFailure(kResourceLimit, operation,
                "The resulting WAV INFO fields exceed the configured container item limits.");
    }
    if (candidateCount > session.maxTextFields()) {
        throw NativeFailure(kResourceLimit, operation,
                "The resulting WAV INFO fields exceed maxTextFields.");
    }
}

} // namespace

std::vector<NativeWavInfoFieldRecord> NativeSession::wavInfoFields() {
    const char *operation = "wavInfoFields";
    ensureOpen(operation);
    if (format_ != Format::WAV) {
        throw NativeFailure(kInvalidArgument, operation,
                "WAV INFO fields are available only for WAV sessions.");
    }
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);
    TagLib::RIFF::Info::Tag *tag = wavInfoTag(this, false, operation);
    if (tag == nullptr) {
        verifyStream(operation);
        return {};
    }
    std::vector<NativeWavInfoFieldRecord> result = snapshotFields(*tag, *this, operation);
    verifyStream(operation);
    return result;
}

bool NativeSession::wavInfoField(
        const std::string &id,
        NativeWavInfoFieldRecord *result
) {
    const char *operation = "wavInfoField";
    ensureOpen(operation);
    if (format_ != Format::WAV) {
        throw NativeFailure(kInvalidArgument, operation,
                "WAV INFO fields are available only for WAV sessions.");
    }
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The WAV INFO field output record is missing.");
    }
    validateFieldId(id, maxTextFieldBytes_, operation);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);
    TagLib::RIFF::Info::Tag *tag = wavInfoTag(this, false, operation);
    if (tag == nullptr) {
        verifyStream(operation);
        return false;
    }
    const TagLib::RIFF::Info::FieldListMap fields = tag->fieldListMap();
    validateFieldMap(fields, *this, operation);
    const auto found = fields.find(wavInfoFieldIdBytes(id));
    if (found == fields.end()) {
        verifyStream(operation);
        return false;
    }
    result->id = id;
    result->value = wavInfoFieldValueUtf8(found->second);
    verifyStream(operation);
    return true;
}

void NativeSession::setWavInfoField(const std::string &id, const std::string &value) {
    const char *operation = "setWavInfoField";
    ensureWritable(operation);
    if (format_ != Format::WAV) {
        throw NativeFailure(kInvalidArgument, operation,
                "WAV INFO fields are available only for WAV sessions.");
    }
    validateFieldId(id, maxTextFieldBytes_, operation);
    validateFieldValue(value, maxTextFieldBytes_, operation);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);

    TagLib::RIFF::Info::Tag *tag = wavInfoTag(this, true, operation);
    if (tag == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "TagLib could not provide the WAV INFO tag.");
    }
    const TagLib::RIFF::Info::FieldListMap current = tag->fieldListMap();
    const TagLib::ByteVector key = wavInfoFieldIdBytes(id);
    const bool fieldExists = current.find(key) != current.end();
    validateCandidateFieldMap(current, id, value, *this, operation);
    if (value.empty() && !fieldExists) {
        verifyStream(operation);
        return;
    }

    bool mutationStarted = false;
    try {
        mutationStarted = true;
        tag->setFieldText(wavInfoFieldIdBytes(id), TagLib::String(value, TagLib::String::UTF8));
        const TagLib::RIFF::Info::FieldListMap actual = tag->fieldListMap();
        validateFieldMap(actual, *this, operation);
        const auto found = actual.find(wavInfoFieldIdBytes(id));
        if (value.empty()) {
            if (found != actual.end()) {
                throw NativeFailure(kNativeUnknown, operation,
                        "TagLib did not remove the empty WAV INFO field.");
            }
        } else if (found == actual.end() || wavInfoFieldValueUtf8(found->second) != value) {
            throw NativeFailure(kNativeUnknown, operation,
                    "TagLib did not retain the requested WAV INFO field value.");
        }
        saved_ = false;
        hasMutations_ = true;
        verifyStream(operation);
    } catch (...) {
        if (mutationStarted) writeFailed_ = true;
        throw;
    }
}

void NativeSession::removeWavInfoField(const std::string &id) {
    const char *operation = "removeWavInfoField";
    ensureWritable(operation);
    if (format_ != Format::WAV) {
        throw NativeFailure(kInvalidArgument, operation,
                "WAV INFO fields are available only for WAV sessions.");
    }
    validateFieldId(id, maxTextFieldBytes_, operation);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);

    TagLib::RIFF::Info::Tag *tag = wavInfoTag(this, true, operation);
    if (tag == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "TagLib could not provide the WAV INFO tag.");
    }
    const TagLib::RIFF::Info::FieldListMap current = tag->fieldListMap();
    validateFieldMap(current, *this, operation);
    const TagLib::ByteVector key = wavInfoFieldIdBytes(id);
    const bool existed = current.find(key) != current.end();
    if (!existed) {
        verifyStream(operation);
        return;
    }

    bool mutationStarted = false;
    try {
        mutationStarted = true;
        tag->removeField(key);
        const TagLib::RIFF::Info::FieldListMap actual = tag->fieldListMap();
        validateFieldMap(actual, *this, operation);
        if (actual.find(key) != actual.end()) {
            throw NativeFailure(kNativeUnknown, operation,
                    "TagLib did not remove the requested WAV INFO field.");
        }
        saved_ = false;
        hasMutations_ = true;
        verifyStream(operation);
    } catch (...) {
        if (mutationStarted) writeFailed_ = true;
        throw;
    }
}

} // namespace taglib_android::internal
