#include "native_bridge_internal.h"

#include "mod/modfile.h"
#include "it/itfile.h"
#include "s3m/s3mfile.h"
#include "xm/xmfile.h"

namespace taglib_android::internal {

bool NativeSession::modAudioProperties(NativeModAudioPropertiesRecord *result) {
    const char *operation = "modAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The MOD audio-properties output record is missing.");
    }
    if (format_ != Format::MOD) {
        verifyStream(operation);
        return false;
    }

    auto *file = dynamic_cast<TagLib::Mod::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The MOD session does not contain a valid MOD file object.");
    }
    TagLib::Mod::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }

    result->instrumentCount = static_cast<jlong>(properties->instrumentCount());
    result->lengthInPatterns = static_cast<jint>(properties->lengthInPatterns());

    verifyStream(operation);
    return true;
}

bool NativeSession::itAudioProperties(NativeItAudioPropertiesRecord *result) {
    const char *operation = "itAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The IT audio-properties output record is missing.");
    }
    if (format_ != Format::IT) {
        verifyStream(operation);
        return false;
    }

    auto *file = dynamic_cast<TagLib::IT::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The IT session does not contain a valid IT file object.");
    }
    TagLib::IT::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }

    result->lengthInPatterns = static_cast<jint>(properties->lengthInPatterns());
    result->stereo = properties->stereo();
    result->instrumentCount = static_cast<jint>(properties->instrumentCount());
    result->sampleCount = static_cast<jint>(properties->sampleCount());
    result->patternCount = static_cast<jint>(properties->patternCount());
    result->version = static_cast<jint>(properties->version());
    result->compatibleVersion = static_cast<jint>(properties->compatibleVersion());
    result->flags = static_cast<jint>(properties->flags());
    result->special = static_cast<jint>(properties->special());
    result->globalVolume = static_cast<jint>(properties->globalVolume());
    result->mixVolume = static_cast<jint>(properties->mixVolume());
    result->tempo = static_cast<jint>(properties->tempo());
    result->bpmSpeed = static_cast<jint>(properties->bpmSpeed());
    result->panningSeparation = static_cast<jint>(properties->panningSeparation());
    result->pitchWheelDepth = static_cast<jint>(properties->pitchWheelDepth());

    verifyStream(operation);
    return true;
}

bool NativeSession::s3mAudioProperties(NativeS3mAudioPropertiesRecord *result) {
    const char *operation = "s3mAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The S3M audio-properties output record is missing.");
    }
    if (format_ != Format::S3M) {
        verifyStream(operation);
        return false;
    }

    auto *file = dynamic_cast<TagLib::S3M::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The S3M session does not contain a valid S3M file object.");
    }
    TagLib::S3M::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }

    result->lengthInPatterns = static_cast<jint>(properties->lengthInPatterns());
    result->stereo = properties->stereo();
    result->sampleCount = static_cast<jint>(properties->sampleCount());
    result->patternCount = static_cast<jint>(properties->patternCount());
    result->flags = static_cast<jint>(properties->flags());
    result->trackerVersion = static_cast<jint>(properties->trackerVersion());
    result->fileFormatVersion = static_cast<jint>(properties->fileFormatVersion());
    result->globalVolume = static_cast<jint>(properties->globalVolume());
    result->masterVolume = static_cast<jint>(properties->masterVolume());
    result->tempo = static_cast<jint>(properties->tempo());
    result->bpmSpeed = static_cast<jint>(properties->bpmSpeed());

    verifyStream(operation);
    return true;
}

bool NativeSession::xmAudioProperties(NativeXmAudioPropertiesRecord *result) {
    const char *operation = "xmAudioProperties";
    ensureOpen(operation);
    if (result == nullptr) {
        throw NativeFailure(kInvalidArgument, operation,
                "The XM audio-properties output record is missing.");
    }
    if (format_ != Format::XM) {
        verifyStream(operation);
        return false;
    }

    auto *file = dynamic_cast<TagLib::XM::File *>(file_.get());
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The XM session does not contain a valid XM file object.");
    }
    TagLib::XM::Properties *properties = file->audioProperties();
    if (properties == nullptr) {
        verifyStream(operation);
        return false;
    }

    result->lengthInPatterns = static_cast<jint>(properties->lengthInPatterns());
    result->version = static_cast<jint>(properties->version());
    result->restartPosition = static_cast<jint>(properties->restartPosition());
    result->patternCount = static_cast<jint>(properties->patternCount());
    result->instrumentCount = static_cast<jint>(properties->instrumentCount());
    result->sampleCount = static_cast<jlong>(properties->sampleCount());
    result->flags = static_cast<jint>(properties->flags());
    result->tempo = static_cast<jint>(properties->tempo());
    result->bpmSpeed = static_cast<jint>(properties->bpmSpeed());

    verifyStream(operation);
    return true;
}

} // namespace taglib_android::internal
