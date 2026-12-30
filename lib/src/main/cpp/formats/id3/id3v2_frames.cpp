#include "native_bridge_internal.h"

namespace taglib_android::internal {

std::vector<NativeId3v2FrameRecord> NativeSession::id3v2Frames() {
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


void NativeSession::addId3v2Frame(const TagLib::ByteVector &data) {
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
    hasMutations_ = true;
    try {
        tag->addFrame(frame.release());
        verifyStream("addId3v2Frame");
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}


void NativeSession::replaceId3v2Frame(jint index, const TagLib::ByteVector &data) {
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
    hasMutations_ = true;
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


void NativeSession::removeId3v2Frame(jint index) {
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
    hasMutations_ = true;
    try {
        tag->removeFrame(target);
        verifyStream("removeId3v2Frame");
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}


void NativeSession::removeId3v2Frames(const std::string &frameId) {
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
    hasMutations_ = true;
    try {
        tag->removeFrames(id);
        verifyStream("removeId3v2Frames");
    } catch (...) {
        writeFailed_ = true;
        throw;
    }
}

} // namespace taglib_android::internal
