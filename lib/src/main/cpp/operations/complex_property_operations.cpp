#include "native_bridge_internal.h"

namespace taglib_android::internal {

TagLib::List<TagLib::VariantMap> NativeSession::complexProperties(
        const TagLib::String &key,
        const char *operation,
        bool validateArtwork
) {
    ensureOpen(operation);
    ensureCommonTagRead(operation);
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState(operation);
    ensureSupportedComplexKey(key, operation);
    TagLib::List<TagLib::VariantMap> values;
    if (format_ == Format::MP4) {
        auto *mp4File = dynamic_cast<TagLib::MP4::File *>(file_.get());
        TagLib::MP4::Tag *mp4Tag = mp4File == nullptr ? nullptr : mp4File->tag();
        if (mp4Tag == nullptr) {
            throw NativeFailure(kInvalidFile, operation,
                    "The MP4 parser did not expose an MP4 tag.");
        }
        const TagLib::MP4::ItemMap &items = mp4Tag->itemMap();
        if (key.upper() == "PICTURE" && items.contains("covr")
                && items.value("covr").type() != TagLib::MP4::Item::Type::CoverArtList) {
            // The item API can preserve malformed recognized atoms opaquely.
            // Do not ask TagLib's complex-property adapter to cast that value.
            verifyStream(operation);
            return values;
        }
        if (key.upper() == "STEM" && items.contains("stem")
                && (items.value("stem").type() != TagLib::MP4::Item::Type::Stem
                    || Mp4ItemFactory::isOpaque(items.value("stem")))) {
            verifyStream(operation);
            return values;
        }
    }
    if ((format_ == Format::MPEG || format_ == Format::DSDIFF)
            && key.upper() == "PICTURE") {
        // MPEG artwork is deliberately scoped to ID3v2 APIC frames. Going
        // through TagUnion would merge families on read and fan writes out
        // to every underlying tag family.
        TagLib::ID3v2::Tag *id3v2 = nullptr;
        if (format_ == Format::MPEG) {
            auto *mpegFile = dynamic_cast<TagLib::MPEG::File *>(file_.get());
            id3v2 = mpegFile == nullptr ? nullptr : mpegFile->ID3v2Tag(false);
        } else {
            auto *dsdiffFile = dynamic_cast<TagLib::DSDIFF::File *>(file_.get());
            id3v2 = dsdiffFile == nullptr ? nullptr : dsdiffFile->ID3v2Tag();
            if (id3v2 != nullptr && !dsdiffFile->hasID3v2Tag()
                    && !dsdiffId3v2TagCreated_ && id3v2->isEmpty()) {
                id3v2 = nullptr;
            }
        }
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


bool NativeSession::setComplexProperties(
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
    TagLib::MP4::Tag *mp4Tag = nullptr;
    if (format_ == Format::MP4 && key.upper() == "PICTURE") {
        auto *mp4File = dynamic_cast<TagLib::MP4::File *>(file_.get());
        mp4Tag = mp4File == nullptr ? nullptr : mp4File->tag();
        if (mp4Tag == nullptr) {
            throw NativeFailure(kInvalidFile, "setComplexProperties",
                    "The MP4 parser did not expose an MP4 tag.");
        }
        const TagLib::MP4::ItemMap &items = mp4Tag->itemMap();
        if (!values.isEmpty() && items.contains("covr")) {
            const TagLib::MP4::Item existing = items.value("covr");
            if (existing.type() != TagLib::MP4::Item::Type::CoverArtList
                    || Mp4ItemFactory::isOpaque(existing)) {
                verifyStream("setComplexProperties");
                return false;
            }
        }
    }
    saved_ = false;
    hasMutations_ = true;
    try {
        bool applied = false;
        if (format_ == Format::MP4 && key.upper() == "PICTURE") {
            if (values.isEmpty()) {
                // An empty common artwork collection is an explicit removal,
                // including when the existing covr item is preserved opaquely.
                mp4Tag->removeItem("covr");
                applied = true;
            } else {
                applied = mp4Tag->setComplexProperties(key, values);
            }
        } else if ((format_ == Format::MPEG || format_ == Format::DSDIFF)
                && key.upper() == "PICTURE") {
            // Scope picture mutation to ID3v2 and preserve every other tag family.
            TagLib::ID3v2::Tag *id3v2 = nullptr;
            if (format_ == Format::MPEG) {
                auto *mpegFile = dynamic_cast<TagLib::MPEG::File *>(file_.get());
                id3v2 = mpegFile == nullptr ? nullptr : mpegFile->ID3v2Tag(!values.isEmpty());
            } else {
                auto *dsdiffFile = dynamic_cast<TagLib::DSDIFF::File *>(file_.get());
                id3v2 = dsdiffFile == nullptr ? nullptr : dsdiffFile->ID3v2Tag(!values.isEmpty());
                if (id3v2 != nullptr && !values.isEmpty()) dsdiffId3v2TagCreated_ = true;
            }
            // Removing artwork without an existing ID3v2 tag is a successful
            // no-op; do not create an otherwise empty tag.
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


void NativeSession::ensureSupportedComplexKey(const TagLib::String &key, const char *operation) const {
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
        case Format::DSDIFF:
            supported = normalized == "PICTURE";
            break;
        case Format::SHORTEN:
        case Format::MOD:
        case Format::IT:
        case Format::S3M:
        case Format::XM:
        case Format::MATROSKA:
            supported = false;
            break;
    }
    if (!supported) {
        throw NativeFailure(kInvalidArgument, operation,
                "The requested complex-property key is not supported by the active TagLib format.");
    }
}

} // namespace taglib_android::internal
