#include "native_bridge_internal.h"

#include <algorithm>
#include <limits>
#include <string>

#include "matroska/matroskachapter.h"
#include "matroska/matroskachapteredition.h"
#include "matroska/matroskachapters.h"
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

void validateChapterText(
        const std::string &value,
        const char *field,
        const char *operation,
        const NativeSession &session,
        uint64_t *metadataBytes,
        uint64_t *textFields
) {
    const uint64_t size = static_cast<uint64_t>(value.size());
    if (size > session.maxTextFieldBytes()) {
        throw NativeFailure(kResourceLimit, operation,
                std::string("Matroska chapter ") + field + " exceeds maxTextFieldBytes.",
                0, "maxTextFieldBytes", static_cast<jlong>(size),
                static_cast<jlong>(session.maxTextFieldBytes()));
    }
    if (value.find('\0') != std::string::npos) {
        throw NativeFailure(kInvalidArgument, operation,
                std::string("Matroska chapter ") + field + " must not contain NUL.");
    }
    if (!addWithin(size, session.maxMetadataBytes(), metadataBytes)) {
        throw NativeFailure(kResourceLimit, operation,
                "Matroska chapter display data exceeds maxMetadataBytes.",
                0, "maxMetadataBytes", static_cast<jlong>(size),
                static_cast<jlong>(session.maxMetadataBytes()));
    }
    if (!addWithin(1U, session.maxTextFields(), textFields)) {
        throw NativeFailure(kResourceLimit, operation,
                "Matroska chapter displays exceed maxTextFields.",
                0, "maxTextFields", static_cast<jlong>(*textFields),
                static_cast<jlong>(session.maxTextFields()));
    }
}

void validateChapterCollection(
        const std::vector<NativeMatroskaChapterEditionRecord> &editions,
        const NativeSession &session,
        const char *operation,
        bool forWrite
) {
    const uint64_t editionCount = static_cast<uint64_t>(editions.size());
    if (editionCount > session.maxContainerItemsPerLevel()
            || editionCount > session.maxTotalContainerItems()) {
        throw NativeFailure(kResourceLimit, operation,
                "Matroska chapter edition count exceeds the configured container item limits.",
                0, "maxContainerItemsPerLevel", static_cast<jlong>(editionCount),
                static_cast<jlong>(std::min(session.maxContainerItemsPerLevel(),
                        session.maxTotalContainerItems())));
    }
    uint64_t nodes = editionCount;
    uint64_t metadataBytes = 0U;
    uint64_t textFields = 0U;
    for (const auto &edition : editions) {
        const uint64_t chapterCount = static_cast<uint64_t>(edition.chapters.size());
        if (chapterCount == 0U && forWrite) {
            throw NativeFailure(kInvalidArgument, operation,
                    "Matroska chapter editions must contain at least one direct chapter.");
        }
        if (chapterCount > 0U && session.maxContainerDepth() < 2U) {
            throw NativeFailure(kResourceLimit, operation,
                    "Matroska chapters exceed maxContainerDepth.",
                    0, "maxContainerDepth", 2,
                    static_cast<jlong>(session.maxContainerDepth()));
        }
        if (chapterCount > session.maxContainerItemsPerLevel()) {
            throw NativeFailure(kResourceLimit, operation,
                    "Matroska chapter count exceeds maxContainerItemsPerLevel.",
                    0, "maxContainerItemsPerLevel", static_cast<jlong>(chapterCount),
                    static_cast<jlong>(session.maxContainerItemsPerLevel()));
        }
        if (!addWithin(chapterCount, session.maxTotalContainerItems(), &nodes)) {
            throw NativeFailure(kResourceLimit, operation,
                    "Matroska chapter nodes exceed maxTotalContainerItems.",
                    0, "maxTotalContainerItems", static_cast<jlong>(nodes),
                    static_cast<jlong>(session.maxTotalContainerItems()));
        }
        for (const auto &chapter : edition.chapters) {
            if (chapter.timeStartNanoseconds
                    > static_cast<uint64_t>(std::numeric_limits<int64_t>::max())
                    || chapter.timeEndNanoseconds
                    > static_cast<uint64_t>(std::numeric_limits<int64_t>::max())) {
                throw NativeFailure(kInvalidArgument, operation,
                        "Matroska chapter timestamps exceed the signed Kotlin Long range.");
            }
            if (chapter.timeEndNanoseconds != 0U
                    && chapter.timeEndNanoseconds < chapter.timeStartNanoseconds) {
                throw NativeFailure(kInvalidArgument, operation,
                        "Matroska chapter end time must not precede its start time.");
            }
            const uint64_t displayCount = static_cast<uint64_t>(chapter.displays.size());
            if (displayCount > session.maxContainerItemsPerLevel()) {
                throw NativeFailure(kResourceLimit, operation,
                        "Matroska chapter display count exceeds maxContainerItemsPerLevel.",
                        0, "maxContainerItemsPerLevel", static_cast<jlong>(displayCount),
                        static_cast<jlong>(session.maxContainerItemsPerLevel()));
            }
            if (displayCount > 0U && session.maxContainerDepth() < 3U) {
                throw NativeFailure(kResourceLimit, operation,
                        "Matroska chapter displays exceed maxContainerDepth.",
                        0, "maxContainerDepth", 3,
                        static_cast<jlong>(session.maxContainerDepth()));
            }
            if (!addWithin(displayCount, session.maxTotalContainerItems(), &nodes)) {
                throw NativeFailure(kResourceLimit, operation,
                        "Matroska chapter nodes exceed maxTotalContainerItems.",
                        0, "maxTotalContainerItems", static_cast<jlong>(nodes),
                        static_cast<jlong>(session.maxTotalContainerItems()));
            }
            for (const auto &display : chapter.displays) {
                if (forWrite && display.text.empty()) {
                    throw NativeFailure(kInvalidArgument, operation,
                            "Matroska chapter display text must not be empty.");
                }
                validateChapterText(display.text, "display text", operation, session,
                        &metadataBytes, &textFields);
                validateChapterText(display.language, "display language", operation, session,
                        &metadataBytes, &textFields);
            }
        }
    }
    if (!editions.empty() && session.maxContainerDepth() < 1U) {
        throw NativeFailure(kResourceLimit, operation,
                "Matroska chapter editions exceed maxContainerDepth.",
                0, "maxContainerDepth", 1,
                static_cast<jlong>(session.maxContainerDepth()));
    }
    if (nodes > session.maxTotalContainerItems()) {
        throw NativeFailure(kResourceLimit, operation,
                "Matroska chapter nodes exceed maxTotalContainerItems.",
                0, "maxTotalContainerItems", static_cast<jlong>(nodes),
                static_cast<jlong>(session.maxTotalContainerItems()));
    }
}

TagLib::Matroska::File *matroskaChapterFile(
        TagLib::File *nativeFile,
        const char *operation
) {
    auto *file = dynamic_cast<TagLib::Matroska::File *>(nativeFile);
    if (file == nullptr) {
        throw NativeFailure(kInvalidFile, operation,
                "The Matroska parser did not expose a Matroska file.");
    }
    return file;
}

} // namespace

std::vector<NativeMatroskaChapterEditionRecord> NativeSession::matroskaChapterEditions() {
    ensureOpen("matroskaChapterEditions");
    if (format_ != Format::MATROSKA) {
        throw NativeFailure(kUnsupportedFormat, "matroskaChapterEditions",
                "Matroska chapters are available only for Matroska sessions.");
    }
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("matroskaChapterEditions");
    TagLib::Matroska::File *file = matroskaChapterFile(file_.get(), "matroskaChapterEditions");
    TagLib::Matroska::Chapters *chapters = file->chapters(false);
    std::vector<NativeMatroskaChapterEditionRecord> result;
    uint64_t nodes = 0U;
    uint64_t metadataBytes = 0U;
    uint64_t textFields = 0U;
    if (chapters != nullptr) {
        const auto &sourceEditions = chapters->chapterEditionList();
        const uint64_t editionCount = static_cast<uint64_t>(sourceEditions.size());
        if (editionCount > maxContainerItemsPerLevel()
                || !addWithin(editionCount, maxTotalContainerItems(), &nodes)) {
            throw NativeFailure(kResourceLimit, "matroskaChapterEditions",
                    "Matroska chapter edition count exceeds the configured container item limits.",
                    0, "maxContainerItemsPerLevel", static_cast<jlong>(editionCount),
                    static_cast<jlong>(std::min(maxContainerItemsPerLevel(),
                            maxTotalContainerItems())));
        }
        if (editionCount > 0U && maxContainerDepth() < 1U) {
            throw NativeFailure(kResourceLimit, "matroskaChapterEditions",
                    "Matroska chapter editions exceed maxContainerDepth.",
                    0, "maxContainerDepth", 1, static_cast<jlong>(maxContainerDepth()));
        }
        result.reserve(static_cast<size_t>(editionCount));
        for (const auto &sourceEdition : sourceEditions) {
            NativeMatroskaChapterEditionRecord edition;
            edition.uid = static_cast<uint64_t>(sourceEdition.uid());
            edition.isDefault = sourceEdition.isDefault();
            edition.isOrdered = sourceEdition.isOrdered();
            const auto &sourceChapters = sourceEdition.chapterList();
            const uint64_t chapterCount = static_cast<uint64_t>(sourceChapters.size());
            if (chapterCount > maxContainerItemsPerLevel()
                    || !addWithin(chapterCount, maxTotalContainerItems(), &nodes)) {
                throw NativeFailure(kResourceLimit, "matroskaChapterEditions",
                        "Matroska chapter count exceeds the configured container item limits.",
                        0, "maxContainerItemsPerLevel", static_cast<jlong>(chapterCount),
                        static_cast<jlong>(maxContainerItemsPerLevel()));
            }
            if (chapterCount > 0U && maxContainerDepth() < 2U) {
                throw NativeFailure(kResourceLimit, "matroskaChapterEditions",
                        "Matroska chapters exceed maxContainerDepth.",
                        0, "maxContainerDepth", 2, static_cast<jlong>(maxContainerDepth()));
            }
            edition.chapters.reserve(static_cast<size_t>(chapterCount));
            for (const auto &sourceChapter : sourceChapters) {
                NativeMatroskaChapterRecord chapter;
                chapter.timeStartNanoseconds = static_cast<uint64_t>(sourceChapter.timeStart());
                chapter.timeEndNanoseconds = static_cast<uint64_t>(sourceChapter.timeEnd());
                if (chapter.timeStartNanoseconds
                        > static_cast<uint64_t>(std::numeric_limits<int64_t>::max())
                        || chapter.timeEndNanoseconds
                        > static_cast<uint64_t>(std::numeric_limits<int64_t>::max())) {
                    throw NativeFailure(kInvalidFile, "matroskaChapterEditions",
                            "A Matroska chapter timestamp exceeds the supported Kotlin Long range.");
                }
                chapter.uid = static_cast<uint64_t>(sourceChapter.uid());
                chapter.hidden = sourceChapter.isHidden();
                const auto &sourceDisplays = sourceChapter.displayList();
                const uint64_t displayCount = static_cast<uint64_t>(sourceDisplays.size());
                if (displayCount > maxContainerItemsPerLevel()
                        || !addWithin(displayCount, maxTotalContainerItems(), &nodes)) {
                    throw NativeFailure(kResourceLimit, "matroskaChapterEditions",
                            "Matroska chapter display count exceeds the configured container item limits.",
                            0, "maxContainerItemsPerLevel", static_cast<jlong>(displayCount),
                            static_cast<jlong>(maxContainerItemsPerLevel()));
                }
                if (displayCount > 0U && maxContainerDepth() < 3U) {
                    throw NativeFailure(kResourceLimit, "matroskaChapterEditions",
                            "Matroska chapter displays exceed maxContainerDepth.",
                            0, "maxContainerDepth", 3, static_cast<jlong>(maxContainerDepth()));
                }
                chapter.displays.reserve(static_cast<size_t>(displayCount));
                for (const auto &sourceDisplay : sourceDisplays) {
                    NativeMatroskaChapterDisplayRecord display;
                    display.text = sourceDisplay.string().to8Bit(true);
                    display.language = sourceDisplay.language().to8Bit(true);
                    validateChapterText(display.text, "display text", "matroskaChapterEditions",
                            *this, &metadataBytes, &textFields);
                    validateChapterText(display.language, "display language",
                            "matroskaChapterEditions", *this, &metadataBytes, &textFields);
                    chapter.displays.push_back(std::move(display));
                }
                edition.chapters.push_back(std::move(chapter));
            }
            result.push_back(std::move(edition));
        }
    }
    validateChapterCollection(result, *this, "matroskaChapterEditions", false);
    verifyBudgetState("matroskaChapterEditions");
    verifyStream("matroskaChapterEditions");
    return result;
}

bool NativeSession::setMatroskaChapterEditions(
        const std::vector<NativeMatroskaChapterEditionRecord> &editions
) {
    if (format_ != Format::MATROSKA) {
        throw NativeFailure(kUnsupportedFormat, "setMatroskaChapterEditions",
                "Matroska chapters can be modified only in Matroska sessions.");
    }
    ensureWritable("setMatroskaChapterEditions");
    taglib_android::ScopedContainerBudget containerScope(containerBudget_);
    verifyBudgetState("setMatroskaChapterEditions");
    TagLib::Matroska::File *file = matroskaChapterFile(
            file_.get(), "setMatroskaChapterEditions");
    validateChapterCollection(editions, *this, "setMatroskaChapterEditions", true);
    TagLib::Matroska::Chapters *existing = file->chapters(false);
    if (editions.empty() && (existing == nullptr
            || existing->chapterEditionList().isEmpty())) {
        verifyStream("setMatroskaChapterEditions");
        return false;
    }

    bool mutationStarted = false;
    try {
        TagLib::Matroska::Chapters *destination = file->chapters(true);
        if (destination == nullptr) {
            throw NativeFailure(kNativeUnknown, "setMatroskaChapterEditions",
                    "TagLib could not create the Matroska Chapters element.");
        }
        mutationStarted = true;
        destination->clear();
        for (const auto &sourceEdition : editions) {
            TagLib::List<TagLib::Matroska::Chapter> nativeChapters;
            for (const auto &sourceChapter : sourceEdition.chapters) {
                TagLib::List<TagLib::Matroska::Chapter::Display> displays;
                for (const auto &sourceDisplay : sourceChapter.displays) {
                    displays.append(TagLib::Matroska::Chapter::Display(
                            TagLib::String(sourceDisplay.text, TagLib::String::UTF8),
                            TagLib::String(sourceDisplay.language, TagLib::String::UTF8)));
                }
                nativeChapters.append(TagLib::Matroska::Chapter(
                        static_cast<TagLib::Matroska::Chapter::Time>(
                                sourceChapter.timeStartNanoseconds),
                        static_cast<TagLib::Matroska::Chapter::Time>(
                                sourceChapter.timeEndNanoseconds),
                        displays,
                        static_cast<TagLib::Matroska::Chapter::UID>(sourceChapter.uid),
                        sourceChapter.hidden));
            }
            destination->addChapterEdition(TagLib::Matroska::ChapterEdition(
                    nativeChapters, sourceEdition.isDefault, sourceEdition.isOrdered,
                    static_cast<TagLib::Matroska::ChapterEdition::UID>(sourceEdition.uid)));
        }
        matroskaChaptersModified_ = true;
        saved_ = false;
        hasMutations_ = true;
        verifyBudgetState("setMatroskaChapterEditions");
        verifyStream("setMatroskaChapterEditions");
        return true;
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
