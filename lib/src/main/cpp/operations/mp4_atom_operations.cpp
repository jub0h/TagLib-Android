#include "native_bridge_internal.h"

#include "formats/mp4/mp4_atoms.h"

#include <algorithm>
#include <limits>
#include <new>

namespace taglib_android::internal {
namespace {

[[noreturn]] void throwAtomScanFailure(
        const char *operation,
        const Mp4AtomScanException &failure,
        const taglib_android::CheckedFdIOStream &stream
) {
    if (stream.hasError()) {
        throwStreamFailure(operation, stream);
    }
    if (failure.isResourceLimit()) {
        throw NativeFailure(kResourceLimit, operation, failure.what(), 0,
                failure.resourceName(),
                static_cast<jlong>(failure.actualValue()),
                static_cast<jlong>(failure.maximumValue()));
    }
    throw NativeFailure(kParserIncomplete, operation, failure.what());
}

} // namespace

std::vector<NativeMp4AtomRecord> NativeSession::mp4Atoms() {
    ensureOpen("mp4Atoms");
    if (format_ != Format::MP4 || dynamic_cast<TagLib::MP4::File *>(file_.get()) == nullptr) {
        throw NativeFailure(kInvalidArgument, "mp4Atoms",
                "MP4 atom inspection is available only for MP4 sessions.");
    }
    if (mp4AtomChangesPending_) {
        throw NativeFailure(kInvalidArgument, "mp4Atoms",
                "MP4 atom inspection is unavailable while Working Copy changes are pending; save the session first.");
    }
    verifyBudgetState("mp4Atoms");
    verifySourceUnchanged("mp4Atoms");

    if (!mp4AtomSnapshotValid_) {
        const Mp4AtomScanLimits limits{
                maxContainerDepth(),
                maxContainerItemsPerLevel(),
                maxTotalContainerItems(),
                maxTextFields_,
                maxSingleReadBytes_
        };
        try {
            std::vector<NativeMp4AtomRecord> snapshot = scanMp4Atoms(*stream_, limits);
            if (stream_->hasError()) {
                throwStreamFailure("mp4Atoms", *stream_);
            }
            if (snapshot.size() > static_cast<size_t>(std::numeric_limits<jint>::max())) {
                throw NativeFailure(kResourceLimit, "mp4Atoms",
                        "The MP4 atom snapshot exceeds the JNI index range.");
            }
            for (size_t index = 0U; index < snapshot.size(); ++index) {
                snapshot[index].snapshotGeneration = mp4AtomSnapshotGeneration_;
                snapshot[index].snapshotIndex = static_cast<jint>(index);
            }
            mp4AtomSnapshot_ = std::move(snapshot);
            mp4AtomSnapshotValid_ = true;
        } catch (const Mp4AtomScanException &failure) {
            throwAtomScanFailure("mp4Atoms", failure, *stream_);
        } catch (const std::bad_alloc &) {
            throw NativeFailure(kResourceLimit, "mp4Atoms",
                    "Unable to allocate the bounded MP4 atom snapshot.");
        }
    }

    verifyStream("mp4Atoms");
    return mp4AtomSnapshot_;
}

std::vector<uint8_t> NativeSession::mp4AtomPayload(
        uint64_t snapshotGeneration,
        jint snapshotIndex
) {
    ensureOpen("mp4AtomPayload");
    if (format_ != Format::MP4 || dynamic_cast<TagLib::MP4::File *>(file_.get()) == nullptr) {
        throw NativeFailure(kInvalidArgument, "mp4AtomPayload",
                "MP4 atom payload reads are available only for MP4 sessions.");
    }
    if (mp4AtomChangesPending_) {
        throw NativeFailure(kInvalidArgument, "mp4AtomPayload",
                "The MP4 atom snapshot was invalidated by pending Working Copy changes; save the session and enumerate atoms again.");
    }
    verifyBudgetState("mp4AtomPayload");
    if (!mp4AtomSnapshotValid_ || snapshotGeneration != mp4AtomSnapshotGeneration_
            || snapshotIndex < 0
            || static_cast<size_t>(snapshotIndex) >= mp4AtomSnapshot_.size()) {
        throw NativeFailure(kInvalidArgument, "mp4AtomPayload",
                "The MP4 atom reference is stale or does not belong to the latest session snapshot.");
    }

    const NativeMp4AtomRecord &atom = mp4AtomSnapshot_[static_cast<size_t>(snapshotIndex)];
    if (atom.snapshotGeneration != snapshotGeneration || atom.snapshotIndex != snapshotIndex) {
        throw NativeFailure(kInvalidArgument, "mp4AtomPayload",
                "The MP4 atom reference does not match the current snapshot.");
    }
    if (atom.isContainer || atom.type == "mdat") {
        throw NativeFailure(kInvalidArgument, "mp4AtomPayload",
                "Payload reads are not supported for MP4 containers or mdat.");
    }
    if (atom.payloadSizeBytes > maxMetadataBytes_
            || atom.payloadSizeBytes > static_cast<uint64_t>(std::numeric_limits<jint>::max())) {
        throw NativeFailure(kResourceLimit, "mp4AtomPayload",
                "The MP4 atom payload exceeds maxMetadataBytes or the JNI byte-array limit.", 0,
                "maxMetadataBytes",
                static_cast<jlong>(atom.payloadSizeBytes),
                static_cast<jlong>(std::min<uint64_t>(
                        maxMetadataBytes_, static_cast<uint64_t>(std::numeric_limits<jint>::max()))));
    }

    verifySourceUnchanged("mp4AtomPayload");
    try {
        std::vector<uint8_t> payload = readMp4AtomPayload(
                *stream_, atom, maxMetadataBytes_, maxSingleReadBytes_);
        verifyStream("mp4AtomPayload");
        return payload;
    } catch (const Mp4AtomScanException &failure) {
        throwAtomScanFailure("mp4AtomPayload", failure, *stream_);
    } catch (const std::bad_alloc &) {
        throw NativeFailure(kResourceLimit, "mp4AtomPayload",
                "Unable to allocate the bounded MP4 atom payload.", 0,
                "maxMetadataBytes", static_cast<jlong>(atom.payloadSizeBytes),
                static_cast<jlong>(maxMetadataBytes_));
    }
}

} // namespace taglib_android::internal
