#include "native_bridge_internal.h"

#include "formats/mp4/mp4_chapters.h"

namespace taglib_android::internal {
namespace {

TagLib::MP4::File *chapterFile(TagLib::File *nativeFile, Format format, const char *operation) {
    if (format != Format::MP4) {
        throw NativeFailure(kInvalidArgument, operation,
                "The requested operation is available only for MP4 sessions.");
    }
    auto *file = dynamic_cast<TagLib::MP4::File *>(nativeFile);
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The MP4 parser did not expose an MP4 file.");
    }
    return file;
}

} // namespace

NativeMp4ChapterListRecord NativeSession::mp4Chapters(jint system) {
    ensureOpen("mp4Chapters");
    if (system < 0 || system >= static_cast<jint>(hasStagedMp4Chapters_.size())) {
        throw NativeFailure(kInvalidArgument, "mp4Chapters",
                "The MP4 chapter system must be NERO or QUICKTIME.");
    }
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("mp4Chapters");
    if (hasStagedMp4Chapters_[static_cast<size_t>(system)]) {
        verifyBudgetState("mp4Chapters");
        verifyStream("mp4Chapters");
        return stagedMp4Chapters_[static_cast<size_t>(system)];
    }
    TagLib::MP4::File *file = chapterFile(file_.get(), format_, "mp4Chapters");
    NativeMp4ChapterListRecord result = readMp4Chapters(
            *file, system, maxMetadataBytes_, maxTextFieldBytes_, maxTextFields_);
    verifyBudgetState("mp4Chapters");
    verifyStream("mp4Chapters");
    return result;
}

void NativeSession::setMp4Chapters(
        jint system,
        const std::vector<std::string> &titles,
        const std::vector<int64_t> &startTimesMillis
) {
    ensureWritable("setMp4Chapters");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("setMp4Chapters");
    TagLib::MP4::File *file = chapterFile(file_.get(), format_, "setMp4Chapters");
    if (system < 0 || system >= 2) {
        throw NativeFailure(kInvalidArgument, "setMp4Chapters",
                "The MP4 chapter system must be NERO or QUICKTIME.");
    }
    if (titles.size() != startTimesMillis.size()) {
        throw NativeFailure(kInvalidArgument, "setMp4Chapters",
                "MP4 chapter title and start-time counts do not match.");
    }
    if (static_cast<uint64_t>(titles.size()) > maxTextFields_) {
        throw NativeFailure(kResourceLimit, "setMp4Chapters",
                "The MP4 chapter count exceeds maxTextFields.", 0,
                "maxTextFields", static_cast<jlong>(titles.size()),
                static_cast<jlong>(maxTextFields_));
    }
    int64_t previousStart = -1;
    for (const int64_t start : startTimesMillis) {
        if (start < 0 || start <= previousStart) {
            throw NativeFailure(kInvalidArgument, "setMp4Chapters",
                    "MP4 chapter start times must be non-negative and strictly increasing.");
        }
        previousStart = start;
    }
    bool mutationStarted = false;
    try {
        NativeMp4ChapterListRecord staged;
        staged.system = system;
        staged.state = titles.empty() ? 0 : 1;
        staged.chapters.reserve(titles.size());
        for (size_t index = 0; index < titles.size(); ++index) {
            staged.chapters.push_back({titles[index], startTimesMillis[index], -1});
        }
        if (!titles.empty()) {
            deriveMp4ChapterDurations(*file, &staged, maxMetadataBytes_);
        }
        stageMp4Chapters(*file, system, titles, startTimesMillis,
                maxMetadataBytes_, maxTextFieldBytes_, maxTextFields_, &mutationStarted);
        if (mutationStarted) {
            saved_ = false;
            hasMutations_ = true;
            const size_t slot = static_cast<size_t>(system);
            stagedMp4Chapters_[slot] = std::move(staged);
            hasStagedMp4Chapters_[slot] = true;
        }
        verifyBudgetState("setMp4Chapters");
        verifyStream("setMp4Chapters");
    } catch (...) {
        if (mutationStarted) {
            saved_ = false;
            hasMutations_ = true;
            writeFailed_ = true;
        }
        throw;
    }
}

void NativeSession::removeMp4Chapters(jint system) {
    ensureWritable("removeMp4Chapters");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("removeMp4Chapters");
    TagLib::MP4::File *file = chapterFile(file_.get(), format_, "removeMp4Chapters");
    if (system < 0 || system >= 2) {
        throw NativeFailure(kInvalidArgument, "removeMp4Chapters",
                "The MP4 chapter system must be NERO or QUICKTIME.");
    }
    bool mutationStarted = false;
    try {
        (void) taglib_android::internal::removeMp4Chapters(
                *file, system, maxMetadataBytes_, maxTextFieldBytes_, maxTextFields_,
                &mutationStarted);
        if (mutationStarted) {
            saved_ = false;
            hasMutations_ = true;
            const size_t slot = static_cast<size_t>(system);
            NativeMp4ChapterListRecord staged;
            staged.system = system;
            staged.state = 0;
            stagedMp4Chapters_[slot] = std::move(staged);
            hasStagedMp4Chapters_[slot] = true;
        }
        verifyBudgetState("removeMp4Chapters");
        verifyStream("removeMp4Chapters");
    } catch (...) {
        if (mutationStarted) {
            saved_ = false;
            hasMutations_ = true;
            writeFailed_ = true;
        }
        throw;
    }
}

} // namespace taglib_android::internal
