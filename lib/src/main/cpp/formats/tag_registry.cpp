#include "native_bridge_internal.h"

#include "it/itfile.h"
#include "mod/modfile.h"
#include "mod/modtag.h"
#include "s3m/s3mfile.h"
#include "xm/xmfile.h"

namespace taglib_android::internal {
namespace {

bool supportsApeItems(Format format) {
    return format == Format::MPEG || format == Format::APE
            || format == Format::MPC || format == Format::WAVPACK;
}

bool supportsUnknownMetadataPreservation(Format format) {
    // These serializers retain opaque records outside the fields explicitly
    // replaced by the binding. Matroska and Ogg are excluded because their
    // complete unknown-payload preservation is not established here.
    switch (format) {
        case Format::MPEG:
        case Format::FLAC:
        case Format::MP4:
        case Format::APE:
        case Format::ASF:
        case Format::WAV:
        case Format::AIFF:
        case Format::DSF:
        case Format::MPC:
        case Format::DSDIFF:
        case Format::TRUEAUDIO:
        case Format::WAVPACK:
            return true;
        case Format::OGG_OPUS:
        case Format::OGG_VORBIS:
        case Format::OGG_FLAC:
        case Format::OGG_SPEEX:
        case Format::SHORTEN:
        case Format::MOD:
        case Format::IT:
        case Format::S3M:
        case Format::XM:
        case Format::MATROSKA:
            return false;
    }
    return false;
}

} // namespace

FormatDescription NativeSession::formatDescription() const {
    return describeFormat(format_);
}

NativeFormatInfoSnapshot NativeSession::formatInfoSnapshot() const {
    const FormatDescription description = formatDescription();
    NativeFormatInfoSnapshot result;
    result.formatName = description.name;
    result.mimeType = description.mimeType;
    result.formatCapabilities = formatCapabilities();
    result.sessionCapabilities = sessionCapabilities();
    result.writerCapabilities = writerCapabilities();
    result.tagTypes = presentTagTypes();
    result.availableTagTypes = availableTagTypes();
    result.strippableTagTypes = strippableTagTypes();
    result.presentStructures = presentFileStructures();
    result.limitations = capabilityLimitations();
    result.sessionWritable = hasSessionWritePermission();
    return result;
}


std::vector<std::string> NativeSession::formatCapabilities() const {
    std::vector<std::string> result;
    if (format_ == Format::MATROSKA) {
        result = {
                "COMMON_TAG_READ", "MULTI_VALUE_PROPERTIES",
                "MATROSKA_AUDIO_PROPERTIES_READ", "MATROSKA_SIMPLE_TAGS_READ",
                "CHAPTERS_READ", "MATROSKA_ATTACHMENTS_READ",
                "MATROSKA_TRACKS_READ", "MATROSKA_CUES_READ",
                "MATROSKA_SEEK_HEAD_READ", "MATROSKA_EBML_ELEMENTS_READ",
                "MATROSKA_EBML_BINARY_READ", "EMBEDDED_PICTURES_READ"
        };
    } else {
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
            case Format::DSDIFF:
            case Format::TRUEAUDIO:
            case Format::WAVPACK:
                result.emplace_back("COMMON_TAG_READ");
                result.emplace_back("MULTI_VALUE_PROPERTIES");
                if (format_ != Format::SHORTEN) {
                    result.emplace_back("EMBEDDED_PICTURES_READ");
                }
                if (supportsApeItems(format_)) {
                    result.emplace_back("APE_ITEMS_READ");
                }
                if (format_ == Format::ASF) {
                    result.emplace_back("ASF_ATTRIBUTES_READ");
                    result.emplace_back("ASF_AUDIO_PROPERTIES_READ");
                }
                if (format_ == Format::WAV) {
                    result.emplace_back("RIFF_INFO_FIELDS_READ");
                    result.emplace_back("WAV_BROADCAST_METADATA_READ");
                    result.emplace_back("RIFF_CHUNKS_READ");
                    result.emplace_back("WAV_AUDIO_PROPERTIES_READ");
                }
                if (format_ == Format::APE) {
                    result.emplace_back("APE_FILE_INFO_READ");
                    result.emplace_back("APE_AUDIO_PROPERTIES_READ");
                }
                if (format_ == Format::AIFF) {
                    result.emplace_back("AIFF_AUDIO_PROPERTIES_READ");
                }
                if (format_ == Format::DSF) {
                    result.emplace_back("DSF_AUDIO_PROPERTIES_READ");
                }
                if (format_ == Format::DSDIFF) {
                    result.emplace_back("DSDIFF_AUDIO_PROPERTIES_READ");
                    result.emplace_back("CONTAINER_CHUNKS_READ");
                }
                if (format_ == Format::MPC) {
                    result.emplace_back("MPC_AUDIO_PROPERTIES_READ");
                }
                if (format_ == Format::TRUEAUDIO) {
                    result.emplace_back("TTA_AUDIO_PROPERTIES_READ");
                }
                if (format_ == Format::WAVPACK) {
                    result.emplace_back("WAVPACK_AUDIO_PROPERTIES_READ");
                }
                if (format_ == Format::SHORTEN) {
                    result.emplace_back("SHORTEN_AUDIO_PROPERTIES_READ");
                }
                if (format_ == Format::MP4) {
                    result.emplace_back("MP4_ITEMS_READ");
                    result.emplace_back("CHAPTERS_READ");
                    result.emplace_back("MP4_ATOMS_READ");
                    result.emplace_back("ADVANCED_PROPERTIES_READ");
                }
                break;
            case Format::MOD:
            case Format::IT:
            case Format::S3M:
            case Format::XM:
                result.emplace_back("COMMON_TAG_READ");
                if (format_ == Format::MOD) {
                    result.emplace_back("MOD_AUDIO_PROPERTIES_READ");
                } else if (format_ == Format::IT) {
                    result.emplace_back("IT_AUDIO_PROPERTIES_READ");
                } else if (format_ == Format::S3M) {
                    result.emplace_back("S3M_AUDIO_PROPERTIES_READ");
                } else {
                    result.emplace_back("XM_AUDIO_PROPERTIES_READ");
                }
                break;
            case Format::MATROSKA:
                break;
        }
    }

    // The common audio-properties getter is implemented for every parser
    // family, independently of each format's specialized property snapshot.
    result.emplace_back("AUDIO_PROPERTIES_READ");

    // Preserve the original format-level API contract while keeping the
    // concrete serialization routes in one independently inspectable set.
    const std::vector<std::string> writers = writerCapabilities();
    result.insert(result.end(), writers.begin(), writers.end());
    return result;
}


std::vector<std::string> NativeSession::writerCapabilities() const {
    if (format_ == Format::MATROSKA) {
        return {
                "COMMON_TAG_WRITE", "MATROSKA_SIMPLE_TAGS_WRITE",
                "CHAPTERS_WRITE", "CHAPTERS_CREATE", "CHAPTERS_REMOVE",
                "MATROSKA_ATTACHMENTS_WRITE", "MATROSKA_ATTACHMENTS_CREATE",
                "MATROSKA_ATTACHMENTS_REMOVE"
        };
    }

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
        case Format::TRUEAUDIO:
        case Format::WAVPACK:
        case Format::DSDIFF:
            result.emplace_back("COMMON_TAG_WRITE");
            if (supportsApeItems(format_)) {
                result.emplace_back("APE_ITEMS_CREATE");
                result.emplace_back("APE_ITEMS_WRITE");
                result.emplace_back("APE_ITEMS_REMOVE");
            }
            if (format_ == Format::ASF) {
                result.emplace_back("ASF_ATTRIBUTES_CREATE");
                result.emplace_back("ASF_ATTRIBUTES_WRITE");
                result.emplace_back("ASF_ATTRIBUTES_REMOVE");
            }
            if (format_ == Format::WAV) {
                result.emplace_back("RIFF_INFO_FIELDS_CREATE");
                result.emplace_back("RIFF_INFO_FIELDS_WRITE");
                result.emplace_back("RIFF_INFO_FIELDS_REMOVE");
                result.emplace_back("WAV_BROADCAST_METADATA_CREATE");
                result.emplace_back("WAV_BROADCAST_METADATA_WRITE");
                result.emplace_back("WAV_BROADCAST_METADATA_REMOVE");
            }
            if (format_ == Format::MP4) {
                result.emplace_back("MP4_ITEMS_CREATE");
                result.emplace_back("MP4_ITEMS_WRITE");
                result.emplace_back("MP4_ITEMS_REMOVE");
                result.emplace_back("CHAPTERS_WRITE");
                result.emplace_back("CHAPTERS_CREATE");
                result.emplace_back("CHAPTERS_REMOVE");
                result.emplace_back("FORMAT_SPECIFIC_METADATA_REMOVE");
            }
            if (supportsArtworkMutation()) {
                result.emplace_back("EMBEDDED_PICTURES_WRITE");
                result.emplace_back("EMBEDDED_PICTURES_CREATE");
                result.emplace_back("EMBEDDED_PICTURES_REPLACE");
                result.emplace_back("EMBEDDED_PICTURES_REMOVE");
            }
            break;
        case Format::MOD:
        case Format::IT:
        case Format::S3M:
        case Format::XM:
            // Tracker parsers expose common fields through their native save methods.
            result.emplace_back("COMMON_TAG_WRITE");
            break;
        case Format::SHORTEN:
        case Format::MATROSKA:
            break;
    }
    if (supportsUnknownMetadataPreservation(format_)) {
        result.emplace_back("UNKNOWN_METADATA_PRESERVATION");
    }
    return result;
}


std::vector<std::string> NativeSession::sessionCapabilities() const {
    std::vector<std::string> result;
    if (format_ == Format::MATROSKA) {
        result = {
                "COMMON_TAG_READ", "MULTI_VALUE_PROPERTIES",
                "MATROSKA_AUDIO_PROPERTIES_READ", "MATROSKA_SIMPLE_TAGS_READ",
                "CHAPTERS_READ", "MATROSKA_ATTACHMENTS_READ", "EMBEDDED_PICTURES_READ",
                "MATROSKA_TRACKS_READ", "MATROSKA_CUES_READ",
                "MATROSKA_SEEK_HEAD_READ", "MATROSKA_EBML_ELEMENTS_READ",
                "MATROSKA_EBML_BINARY_READ"
        };
    } else if (format_ == Format::MOD || format_ == Format::IT
            || format_ == Format::S3M || format_ == Format::XM) {
        result.emplace_back("COMMON_TAG_READ");
        if (format_ == Format::MOD) {
            result.emplace_back("MOD_AUDIO_PROPERTIES_READ");
        } else if (format_ == Format::IT) {
            result.emplace_back("IT_AUDIO_PROPERTIES_READ");
        } else if (format_ == Format::S3M) {
            result.emplace_back("S3M_AUDIO_PROPERTIES_READ");
        } else {
            result.emplace_back("XM_AUDIO_PROPERTIES_READ");
        }
    } else {
        result = {
                "COMMON_TAG_READ", "MULTI_VALUE_PROPERTIES",
                "EMBEDDED_PICTURES_READ"
        };
        if (supportsApeItems(format_)) {
            result.emplace_back("APE_ITEMS_READ");
        }
        if (format_ == Format::ASF) {
            result.emplace_back("ASF_ATTRIBUTES_READ");
            result.emplace_back("ASF_AUDIO_PROPERTIES_READ");
        }
        if (format_ == Format::WAV) {
            result.emplace_back("RIFF_INFO_FIELDS_READ");
            result.emplace_back("WAV_BROADCAST_METADATA_READ");
            result.emplace_back("RIFF_CHUNKS_READ");
            result.emplace_back("WAV_AUDIO_PROPERTIES_READ");
        }
        if (format_ == Format::APE) {
            result.emplace_back("APE_FILE_INFO_READ");
            result.emplace_back("APE_AUDIO_PROPERTIES_READ");
        }
        if (format_ == Format::AIFF) {
            result.emplace_back("AIFF_AUDIO_PROPERTIES_READ");
        }
        if (format_ == Format::DSF) {
            result.emplace_back("DSF_AUDIO_PROPERTIES_READ");
        }
        if (format_ == Format::DSDIFF) {
            result.emplace_back("DSDIFF_AUDIO_PROPERTIES_READ");
            result.emplace_back("CONTAINER_CHUNKS_READ");
        }
        if (format_ == Format::MPC) {
            result.emplace_back("MPC_AUDIO_PROPERTIES_READ");
        }
        if (format_ == Format::TRUEAUDIO) {
            result.emplace_back("TTA_AUDIO_PROPERTIES_READ");
        }
        if (format_ == Format::WAVPACK) {
            result.emplace_back("WAVPACK_AUDIO_PROPERTIES_READ");
        }
        if (format_ == Format::SHORTEN) {
            result.emplace_back("SHORTEN_AUDIO_PROPERTIES_READ");
        }
        if (format_ == Format::MP4) {
            result.emplace_back("MP4_ITEMS_READ");
            result.emplace_back("CHAPTERS_READ");
            result.emplace_back("MP4_ATOMS_READ");
            result.emplace_back("ADVANCED_PROPERTIES_READ");
        }
    }

    // The common audio-properties getter is implemented for every open
    // session, including parsers with additional format-specific properties.
    result.emplace_back("AUDIO_PROPERTIES_READ");

    if (hasWritableTagSession()) {
        const std::vector<std::string> writers = writerCapabilities();
        result.insert(result.end(), writers.begin(), writers.end());
    }

    // Ogg FLAC exposes an in-memory XiphComment even when its comment packet
    // is absent. Its writer cannot create that packet in TagLib 2.3.2.
    if (format_ == Format::OGG_FLAC) {
        auto *file = dynamic_cast<TagLib::Ogg::FLAC::File *>(file_.get());
        if (file == nullptr || !file->hasXiphComment()) {
            result.erase(std::remove(result.begin(), result.end(), "COMMON_TAG_WRITE"), result.end());
        }
    }
    return result;
}


std::vector<std::string> NativeSession::presentFileStructures() const {
    std::vector<std::string> result;
    if (format_ == Format::MATROSKA) {
        if (matroskaSourceHadTags_) result.emplace_back("MATROSKA_TAGS");
        if (matroskaSourceHadChapters_) result.emplace_back("MATROSKA_CHAPTERS");
        if (matroskaSourceHadAttachments_) result.emplace_back("MATROSKA_ATTACHMENTS");
        if (matroskaSourceHadOtherComplexElements_) {
            result.emplace_back("MATROSKA_OTHER_COMPLEX_ELEMENTS");
        }
    } else if (format_ == Format::WAV) {
        auto *file = dynamic_cast<TagLib::RIFF::WAV::File *>(file_.get());
        if (file != nullptr) {
            if (file->hasBEXTData()) result.emplace_back("WAV_BEXT");
            if (file->hasiXMLData()) result.emplace_back("WAV_IXML");
        }
    } else if (format_ == Format::FLAC) {
        auto *file = dynamic_cast<TagLib::FLAC::File *>(file_.get());
        if (file != nullptr) {
            if (file->hasBEXTData()) result.emplace_back("FLAC_BEXT");
            if (file->hasiXMLData()) result.emplace_back("FLAC_IXML");
        }
    }
    return result;
}


std::vector<std::string> NativeSession::capabilityLimitations() const {
    std::vector<std::string> result;
    const std::vector<std::string> formats = formatCapabilities();
    const bool picturesReadable = std::find(
            formats.begin(), formats.end(), "EMBEDDED_PICTURES_READ") != formats.end();
    if (picturesReadable && !supportsArtworkMutation()) {
        result.emplace_back("ARTWORK_WRITER_UNAVAILABLE");
    }

    if (format_ == Format::MATROSKA) {
        if (file_->readOnly() || stream_->readOnly()) {
            result.emplace_back("SESSION_READ_ONLY");
        }
        if (matroskaFastScanMayBeIncomplete_) {
            result.emplace_back("MATROSKA_FAST_SCAN_INCOMPLETE");
        }
        if (matroskaSourceHadTags_ || matroskaSourceHadChapters_
                || matroskaSourceHadAttachments_ || matroskaSourceHadOtherComplexElements_) {
            result.emplace_back("MATROSKA_SOURCE_HAS_UNSUPPORTED_ELEMENTS");
        }
        return result;
    }

    if (file_->readOnly() || stream_->readOnly()) {
        result.emplace_back("SESSION_READ_ONLY");
    }
    if (format_ == Format::SHORTEN) {
        result.emplace_back("SHORTEN_READ_ONLY");
    } else if (file_->tag() == nullptr) {
        result.emplace_back("COMMON_TAG_UNAVAILABLE");
    }
    if (format_ == Format::OGG_FLAC) {
        auto *file = dynamic_cast<TagLib::Ogg::FLAC::File *>(file_.get());
        if (file == nullptr || !file->hasXiphComment()) {
            result.emplace_back("OGG_FLAC_COMMENT_PACKET_REQUIRED");
        }
    }
    return result;
}


bool NativeSession::supportsArtworkMutation() const {
    switch (format_) {
        case Format::MPEG: // The adapter writes only ID3v2 APIC frames.
        case Format::FLAC:
        case Format::OGG_OPUS:
        case Format::OGG_VORBIS:
        case Format::OGG_SPEEX:
        case Format::MP4:
        case Format::ASF:
        case Format::DSDIFF: // The adapter scopes artwork to the embedded ID3v2 tag.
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
        case Format::MOD:
        case Format::IT:
        case Format::S3M:
        case Format::XM:
        case Format::MATROSKA:
            return false;
    }
    return false;
}


std::vector<std::string> NativeSession::presentTagTypes() const {
    return sourcePresentTagTypes_;
}


std::vector<std::string> NativeSession::availableTagTypes() const {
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
        case Format::SHORTEN: return {"SHORTEN_TAG"};
        case Format::DSDIFF: return {"ID3V2", "DIIN"};
        case Format::MOD:
        case Format::IT:
        case Format::S3M:
        case Format::XM: return {"TRACKER_METADATA"};
        case Format::MATROSKA: return {};
    }
    return {};
}


std::vector<std::string> NativeSession::strippableTagTypes() const {
    switch (format_) {
        case Format::MPEG: return {"ID3V1", "ID3V2", "APE_V2"};
        case Format::FLAC: return {"XIPH_COMMENT", "ID3V1", "ID3V2"};
        case Format::MP4: return {"MP4_ITEM_LIST"};
        case Format::APE: return {"APE_V2", "ID3V1"};
        case Format::WAV: return {"ID3V2", "RIFF_INFO"};
        case Format::AIFF: return {"ID3V2"};
        case Format::DSF: return {"ID3V2"};
        case Format::MPC: return {"APE_V2", "ID3V1"};
        case Format::TRUEAUDIO: return {"ID3V1", "ID3V2"};
        case Format::WAVPACK: return {"ID3V1", "APE_V2"};
        case Format::DSDIFF: return {"ID3V2", "DIIN"};
        case Format::OGG_OPUS:
        case Format::OGG_VORBIS:
        case Format::OGG_FLAC:
        case Format::OGG_SPEEX:
        case Format::ASF:
        case Format::SHORTEN:
        case Format::MOD:
        case Format::IT:
        case Format::S3M:
        case Format::XM:
        case Format::MATROSKA: return {};
    }
    return {};
}


bool NativeSession::hasTag(const std::string &typeName) const {
    ensureOpen("hasTag");
    return std::find(sourcePresentTagTypes_.begin(), sourcePresentTagTypes_.end(),
                     typeName) != sourcePresentTagTypes_.end();
}


TagLib::Tag *NativeSession::tagForType(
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
        case Format::DSDIFF: {
            auto *file = dynamic_cast<TagLib::DSDIFF::File *>(file_.get());
            if (file == nullptr) break;
            if (typeName == "ID3V2") {
                TagLib::ID3v2::Tag *tag = file->ID3v2Tag(create);
                if (tag != nullptr && (create || file->hasID3v2Tag()
                        || dsdiffId3v2TagCreated_ || !tag->isEmpty())) return tag;
                break;
            }
            if (typeName == "DIIN") {
                TagLib::DSDIFF::DIIN::Tag *tag = file->DIINTag(create);
                if (tag != nullptr && (create || file->hasDIINTag()
                        || dsdiffDiinTagCreated_)) return tag;
                break;
            }
            break;
        }
        case Format::MOD: {
            auto *file = dynamic_cast<TagLib::Mod::File *>(file_.get());
            if (file != nullptr && typeName == "TRACKER_METADATA" && !create) return file->tag();
            break;
        }
        case Format::IT: {
            auto *file = dynamic_cast<TagLib::IT::File *>(file_.get());
            if (file != nullptr && typeName == "TRACKER_METADATA" && !create) return file->tag();
            break;
        }
        case Format::S3M: {
            auto *file = dynamic_cast<TagLib::S3M::File *>(file_.get());
            if (file != nullptr && typeName == "TRACKER_METADATA" && !create) return file->tag();
            break;
        }
        case Format::XM: {
            auto *file = dynamic_cast<TagLib::XM::File *>(file_.get());
            if (file != nullptr && typeName == "TRACKER_METADATA" && !create) return file->tag();
            break;
        }
        case Format::MATROSKA:
            break;
        case Format::SHORTEN: {
            auto *file = dynamic_cast<TagLib::Shorten::File *>(file_.get());
            if (file != nullptr && typeName == "SHORTEN_TAG" && !create) {
                if (TagLib::Tag *tag = file->tag()) return tag;
            }
            break;
        }
    }

    throw NativeFailure(kInvalidArgument, operation,
            create
                ? "TagLib could not create the requested tag family."
                : "The requested tag family is not present in the parsed file.");
}


TagLib::Tag *NativeSession::tagForTypeIfPresent(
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


void NativeSession::createTag(const std::string &typeName) {
    ensureWritable("createTag");
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("createTag");
    const std::vector<std::string> available = availableTagTypes();
    if (std::find(available.begin(), available.end(), typeName) == available.end()) {
        throw NativeFailure(kInvalidArgument, "createTag",
                "The requested tag family is not available for the detected format.");
    }
    if (typeName == "TRACKER_METADATA") {
        throw NativeFailure(kInvalidArgument, "createTag",
                "Tracker metadata is intrinsic to the module header and cannot be created as a separate tag family.");
    }
    if ((format_ == Format::OGG_OPUS || format_ == Format::OGG_VORBIS
            || format_ == Format::OGG_SPEEX) && file_->tag() == nullptr) {
        throw NativeFailure(kInvalidArgument, "createTag",
                "TagLib 2.3.2 does not expose a public accessor to create a missing Ogg comment before save.");
    }
    try {
        (void) tagForType(typeName, true, "createTag");
        if (format_ == Format::DSF && typeName == "ID3V2") {
            dsfId3v2TagCreated_ = true;
        }
        if (format_ == Format::DSDIFF && typeName == "ID3V2") {
            dsdiffId3v2TagCreated_ = true;
        }
        if (format_ == Format::DSDIFF && typeName == "DIIN") {
            dsdiffDiinTagCreated_ = true;
        }
        if (format_ == Format::MP4 && typeName == "MP4_ITEM_LIST") {
            markMp4TagModified();
        }
        saved_ = false;
        hasMutations_ = true;
        verifyStream("createTag");
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}


void NativeSession::stripTag(const std::string &typeName) {
    const bool strippingMp4ItemList = format_ == Format::MP4 && typeName == "MP4_ITEM_LIST";
    ensureWritable("stripTag", !strippingMp4ItemList);
    taglib_android::ScopedCompressionBudget compressionScope(compressionBudget_);
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("stripTag");
    const std::vector<std::string> strippable = strippableTagTypes();
    if (std::find(strippable.begin(), strippable.end(), typeName) == strippable.end()) {
        throw NativeFailure(kInvalidArgument, "stripTag",
                "TagLib 2.3.2 does not expose a verified selective strip operation for this tag family.");
    }
    if (strippingMp4ItemList) {
        validateMp4TagStrip();
        invalidateMp4AtomSnapshot();
    }
    saved_ = false;
    hasMutations_ = true;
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
            case Format::AIFF: {
                auto *file = dynamic_cast<TagLib::RIFF::AIFF::File *>(file_.get());
                if (file == nullptr || typeName != "ID3V2") {
                    throw std::runtime_error("AIFF ID3v2 strip failed");
                }
                TagLib::ID3v2::Tag *tag = file->tag();
                if (tag == nullptr) throw std::runtime_error("AIFF ID3v2 tag is unavailable");
                std::vector<TagLib::ID3v2::Frame *> frames;
                const TagLib::ID3v2::FrameList &tagFrames = tag->frameList();
                frames.reserve(tagFrames.size());
                for (TagLib::ID3v2::Frame *frame : tagFrames) {
                    frames.push_back(frame);
                }
                for (TagLib::ID3v2::Frame *frame : frames) {
                    tag->removeFrame(frame);
                }
                break;
            }
            case Format::DSF: {
                auto *file = dynamic_cast<TagLib::DSF::File *>(file_.get());
                if (file == nullptr || typeName != "ID3V2") {
                    throw std::runtime_error("DSF ID3v2 strip failed");
                }
                TagLib::ID3v2::Tag *tag = file->tag();
                if (tag == nullptr) throw std::runtime_error("DSF ID3v2 tag is unavailable");
                std::vector<TagLib::ID3v2::Frame *> frames;
                const TagLib::ID3v2::FrameList &tagFrames = tag->frameList();
                frames.reserve(tagFrames.size());
                for (TagLib::ID3v2::Frame *frame : tagFrames) {
                    if (frame != nullptr) frames.push_back(frame);
                }
                for (TagLib::ID3v2::Frame *frame : frames) {
                    tag->removeFrame(frame);
                }
                dsfId3v2TagCreated_ = false;
                break;
            }
            case Format::DSDIFF: {
                auto *file = dynamic_cast<TagLib::DSDIFF::File *>(file_.get());
                if (file == nullptr) throw std::runtime_error("DSDIFF strip failed");
                if (typeName == "ID3V2") {
                    file->strip(TagLib::DSDIFF::File::ID3v2);
                    dsdiffId3v2TagCreated_ = false;
                    if (file->hasID3v2Tag()) throw std::runtime_error("DSDIFF ID3v2 strip was not reflected by TagLib");
                } else if (typeName == "DIIN") {
                    file->strip(TagLib::DSDIFF::File::DIIN);
                    dsdiffDiinTagCreated_ = false;
                    if (file->hasDIINTag()) throw std::runtime_error("DSDIFF DIIN strip was not reflected by TagLib");
                } else {
                    throw std::runtime_error("DSDIFF tag-family strip failed");
                }
                break;
            }
            case Format::MP4: {
                auto *file = dynamic_cast<TagLib::MP4::File *>(file_.get());
                if (file == nullptr || !file->strip(TagLib::MP4::File::MP4)) {
                    throw std::runtime_error("MP4 strip failed");
                }
                if (file->hasMP4Tag() || !verifyMp4TagStripped()) {
                    throw std::runtime_error("MP4 strip did not remove ilst and stem completely");
                }
                mp4TagStripPending_ = true;
                break;
            }
            case Format::OGG_OPUS:
            case Format::OGG_VORBIS:
            case Format::OGG_FLAC:
            case Format::OGG_SPEEX:
            case Format::ASF:
            case Format::SHORTEN:
            case Format::MOD:
            case Format::IT:
            case Format::S3M:
            case Format::XM:
            case Format::MATROSKA:
                throw std::runtime_error("Unsupported selective strip operation");
        }
        verifyStream("stripTag");
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}


std::vector<std::string> NativeSession::detectPresentTagTypes() {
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
    } else if (auto *dsdiff = dynamic_cast<TagLib::DSDIFF::File *>(file_.get())) {
        if (dsdiff->hasID3v2Tag()) result.emplace_back("ID3V2");
        if (dsdiff->hasDIINTag()) result.emplace_back("DIIN");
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
    } else if (format_ == Format::MOD || format_ == Format::IT
            || format_ == Format::S3M || format_ == Format::XM) {
        auto *tag = dynamic_cast<TagLib::Mod::Tag *>(file_->tag());
        if (tag != nullptr) {
            bool hasCommentLine = false;
            for (const TagLib::String &line : tag->comment().split("\n")) {
                if (!line.isEmpty()) {
                    hasCommentLine = true;
                    break;
                }
            }
            const bool hasPersistedTrackerName = format_ == Format::XM
                    && !tag->trackerName().isEmpty();
            if (!tag->title().isEmpty() || hasCommentLine || hasPersistedTrackerName) {
                result.emplace_back("TRACKER_METADATA");
            }
        }
    }

    verifyStream("formatInfo");
    return result;
}

} // namespace taglib_android::internal
