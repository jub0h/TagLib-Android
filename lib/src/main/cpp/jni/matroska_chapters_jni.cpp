#include "native_bridge_internal.h"

#include <limits>
#include <string>
#include <vector>

using namespace taglib_android::internal;

namespace {

constexpr const char *kDisplayClass =
        "io/github/jub0h/taglib/android/internal/NativeMatroskaChapterDisplay";
constexpr const char *kChapterClass =
        "io/github/jub0h/taglib/android/internal/NativeMatroskaChapter";
constexpr const char *kEditionClass =
        "io/github/jub0h/taglib/android/internal/NativeMatroskaChapterEdition";

bool pending(JNIEnv *environment) {
    return environment->ExceptionCheck();
}

jlong toJLongBits(uint64_t value) {
    static_assert(sizeof(jlong) == sizeof(uint64_t), "JNI long must be 64-bit.");
    jlong result = 0;
    std::memcpy(&result, &value, sizeof(result));
    return result;
}

uint64_t fromJLongBits(jlong value) {
    uint64_t result = 0U;
    std::memcpy(&result, &value, sizeof(result));
    return result;
}

jobject newDisplay(JNIEnv *environment, const NativeMatroskaChapterDisplayRecord &record) {
    jclass dtoClass = findClassCached(environment, kDisplayClass);
    if (dtoClass == nullptr || pending(environment)) return nullptr;
    const jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>",
            "(Ljava/lang/String;Ljava/lang/String;)V");
    if (constructor == nullptr || pending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jstring text = newUtf8StringOrThrow(environment, record.text);
    jstring language = newUtf8StringOrThrow(environment, record.language);
    jobject result = nullptr;
    if (text != nullptr && language != nullptr && !pending(environment)) {
        result = environment->NewObject(dtoClass, constructor, text, language);
    }
    if (text != nullptr) environment->DeleteLocalRef(text);
    if (language != nullptr) environment->DeleteLocalRef(language);
    environment->DeleteLocalRef(dtoClass);
    return pending(environment) ? nullptr : result;
}

jobject newChapter(JNIEnv *environment, const NativeMatroskaChapterRecord &record) {
    if (record.displays.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw NativeFailure(kResourceLimit, "matroskaChapters",
                "Matroska chapter display count exceeds the JNI array limit.");
    }
    jclass dtoClass = findClassCached(environment, kChapterClass);
    jclass displayClass = findClassCached(environment, kDisplayClass);
    if (dtoClass == nullptr || displayClass == nullptr || pending(environment)) {
        if (dtoClass != nullptr) environment->DeleteLocalRef(dtoClass);
        if (displayClass != nullptr) environment->DeleteLocalRef(displayClass);
        return nullptr;
    }
    const jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>",
            "(JJJZ[Lio/github/jub0h/taglib/android/internal/NativeMatroskaChapterDisplay;)V");
    if (constructor == nullptr || pending(environment)) {
        environment->DeleteLocalRef(displayClass);
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jobjectArray displays = environment->NewObjectArray(
            static_cast<jsize>(record.displays.size()), displayClass, nullptr);
    bool failed = displays == nullptr || pending(environment);
    if (!failed) {
        for (jsize index = 0; index < static_cast<jsize>(record.displays.size()); ++index) {
            ScopedJniLocalFrame itemFrame(environment, 16);
            if (!itemFrame.isActive()) return nullptr;
            jobject display = newDisplay(environment, record.displays[static_cast<size_t>(index)]);
            if (display == nullptr || pending(environment)) {
                if (display != nullptr) environment->DeleteLocalRef(display);
                failed = true;
                break;
            }
            environment->SetObjectArrayElement(displays, index, display);
            environment->DeleteLocalRef(display);
            if (pending(environment)) {
                failed = true;
                break;
            }
        }
    }
    jobject result = nullptr;
    if (!failed) {
        result = environment->NewObject(dtoClass, constructor,
                static_cast<jlong>(record.timeStartNanoseconds),
                static_cast<jlong>(record.timeEndNanoseconds),
                toJLongBits(record.uid), record.hidden ? JNI_TRUE : JNI_FALSE, displays);
    }
    if (displays != nullptr) environment->DeleteLocalRef(displays);
    environment->DeleteLocalRef(displayClass);
    environment->DeleteLocalRef(dtoClass);
    return pending(environment) ? nullptr : result;
}

jobject newEdition(JNIEnv *environment, const NativeMatroskaChapterEditionRecord &record) {
    if (record.chapters.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw NativeFailure(kResourceLimit, "matroskaChapters",
                "Matroska chapter count exceeds the JNI array limit.");
    }
    jclass dtoClass = findClassCached(environment, kEditionClass);
    jclass chapterClass = findClassCached(environment, kChapterClass);
    if (dtoClass == nullptr || chapterClass == nullptr || pending(environment)) {
        if (dtoClass != nullptr) environment->DeleteLocalRef(dtoClass);
        if (chapterClass != nullptr) environment->DeleteLocalRef(chapterClass);
        return nullptr;
    }
    const jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>",
            "(JZZ[Lio/github/jub0h/taglib/android/internal/NativeMatroskaChapter;)V");
    if (constructor == nullptr || pending(environment)) {
        environment->DeleteLocalRef(chapterClass);
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jobjectArray chapters = environment->NewObjectArray(
            static_cast<jsize>(record.chapters.size()), chapterClass, nullptr);
    bool failed = chapters == nullptr || pending(environment);
    if (!failed) {
        for (jsize index = 0; index < static_cast<jsize>(record.chapters.size()); ++index) {
            ScopedJniLocalFrame itemFrame(environment, 16);
            if (!itemFrame.isActive()) return nullptr;
            jobject chapter = newChapter(environment, record.chapters[static_cast<size_t>(index)]);
            if (chapter == nullptr || pending(environment)) {
                if (chapter != nullptr) environment->DeleteLocalRef(chapter);
                failed = true;
                break;
            }
            environment->SetObjectArrayElement(chapters, index, chapter);
            environment->DeleteLocalRef(chapter);
            if (pending(environment)) {
                failed = true;
                break;
            }
        }
    }
    jobject result = nullptr;
    if (!failed) {
        result = environment->NewObject(dtoClass, constructor, toJLongBits(record.uid),
                record.isDefault ? JNI_TRUE : JNI_FALSE,
                record.isOrdered ? JNI_TRUE : JNI_FALSE, chapters);
    }
    if (chapters != nullptr) environment->DeleteLocalRef(chapters);
    environment->DeleteLocalRef(chapterClass);
    environment->DeleteLocalRef(dtoClass);
    return pending(environment) ? nullptr : result;
}

struct InputBudget {
    uint64_t metadataBytes = 0U;
    uint64_t textFields = 0U;
    uint64_t nodes = 0U;
};

void addTextBudget(
        const std::string &value,
        NativeSession &session,
        InputBudget *budget
) {
    const uint64_t size = static_cast<uint64_t>(value.size());
    if (size > session.maxTextFieldBytes()) {
        throw NativeFailure(kResourceLimit, "setMatroskaChapterEditions",
                "A Matroska chapter display field exceeds maxTextFieldBytes.",
                0, "maxTextFieldBytes", static_cast<jlong>(size),
                static_cast<jlong>(session.maxTextFieldBytes()));
    }
    if (value.find('\0') != std::string::npos) {
        throw NativeFailure(kInvalidArgument, "setMatroskaChapterEditions",
                "Matroska chapter display fields must not contain NUL.");
    }
    if (size > session.maxMetadataBytes() - budget->metadataBytes) {
        throw NativeFailure(kResourceLimit, "setMatroskaChapterEditions",
                "Matroska chapter display data exceeds maxMetadataBytes.");
    }
    budget->metadataBytes += size;
    if (++budget->textFields > session.maxTextFields()) {
        throw NativeFailure(kResourceLimit, "setMatroskaChapterEditions",
                "Matroska chapter displays exceed maxTextFields.");
    }
}

std::string readChapterText(
        JNIEnv *environment,
        jobject object,
        jfieldID field,
        const char *description,
        NativeSession &session,
        InputBudget *budget
) {
    auto value = static_cast<jstring>(environment->GetObjectField(object, field));
    if (value == nullptr || pending(environment)) {
        if (value != nullptr) environment->DeleteLocalRef(value);
        throw NativeFailure(kInvalidArgument, "setMatroskaChapterEditions",
                std::string(description) + " must not be null.");
    }
    std::string result = readJavaString(environment, value, description,
            "setMatroskaChapterEditions", session.maxTextFieldBytes());
    environment->DeleteLocalRef(value);
    if (pending(environment)) return {};
    addTextBudget(result, session, budget);
    return result;
}

std::vector<NativeMatroskaChapterDisplayRecord> readDisplayArray(
        JNIEnv *environment,
        jobjectArray array,
        NativeSession &session,
        InputBudget *budget
) {
    if (array == nullptr) {
        throw NativeFailure(kInvalidArgument, "setMatroskaChapterEditions",
                "Matroska chapter display arrays must not be null.");
    }
    const jsize count = environment->GetArrayLength(array);
    if (pending(environment)) return {};
    if (count < 0 || static_cast<uint64_t>(count) > session.maxContainerItemsPerLevel()) {
        throw NativeFailure(kResourceLimit, "setMatroskaChapterEditions",
                "Matroska chapter display count exceeds maxContainerItemsPerLevel.");
    }
    if (count > 0 && session.maxContainerDepth() < 3U) {
        throw NativeFailure(kResourceLimit, "setMatroskaChapterEditions",
                "Matroska chapter displays exceed maxContainerDepth.");
    }
    if (static_cast<uint64_t>(count) > session.maxTotalContainerItems() - budget->nodes) {
        throw NativeFailure(kResourceLimit, "setMatroskaChapterEditions",
                "Matroska chapter nodes exceed maxTotalContainerItems.");
    }
    budget->nodes += static_cast<uint64_t>(count);
    std::vector<NativeMatroskaChapterDisplayRecord> result;
    result.reserve(static_cast<size_t>(count));
    for (jsize index = 0; index < count; ++index) {
        jobject display = environment->GetObjectArrayElement(array, index);
        if (display == nullptr || pending(environment)) {
            if (display != nullptr) environment->DeleteLocalRef(display);
            throw NativeFailure(kInvalidArgument, "setMatroskaChapterEditions",
                    "Matroska chapter display arrays must not contain null entries.");
        }
        jclass dtoClass = environment->GetObjectClass(display);
        if (dtoClass == nullptr || pending(environment)) {
            environment->DeleteLocalRef(display);
            throw NativeFailure(kNativeUnknown, "setMatroskaChapterEditions",
                    "Could not inspect a Matroska chapter display DTO.");
        }
        const jfieldID textField = getFieldIdCached(environment, dtoClass, "text", "Ljava/lang/String;");
        const jfieldID languageField = getFieldIdCached(environment, dtoClass, "language", "Ljava/lang/String;");
        if (textField == nullptr || languageField == nullptr || pending(environment)) {
            environment->DeleteLocalRef(dtoClass);
            environment->DeleteLocalRef(display);
            throw NativeFailure(kNativeUnknown, "setMatroskaChapterEditions",
                    "The Matroska chapter display DTO layout is invalid.");
        }
        NativeMatroskaChapterDisplayRecord record;
        record.text = readChapterText(environment, display, textField,
                "A Matroska chapter display text", session, budget);
        record.language = readChapterText(environment, display, languageField,
                "A Matroska chapter display language", session, budget);
        environment->DeleteLocalRef(dtoClass);
        environment->DeleteLocalRef(display);
        if (pending(environment)) return {};
        if (record.text.empty()) {
            throw NativeFailure(kInvalidArgument, "setMatroskaChapterEditions",
                    "Matroska chapter display text must not be empty.");
        }
        result.push_back(std::move(record));
    }
    return result;
}

std::vector<NativeMatroskaChapterRecord> readChapterArray(
        JNIEnv *environment,
        jobjectArray array,
        NativeSession &session,
        InputBudget *budget
) {
    if (array == nullptr) {
        throw NativeFailure(kInvalidArgument, "setMatroskaChapterEditions",
                "Matroska chapter arrays must not be null.");
    }
    const jsize count = environment->GetArrayLength(array);
    if (pending(environment)) return {};
    if (count < 0 || static_cast<uint64_t>(count) > session.maxContainerItemsPerLevel()) {
        throw NativeFailure(kResourceLimit, "setMatroskaChapterEditions",
                "Matroska chapter count exceeds maxContainerItemsPerLevel.");
    }
    if (count > 0 && session.maxContainerDepth() < 2U) {
        throw NativeFailure(kResourceLimit, "setMatroskaChapterEditions",
                "Matroska chapters exceed maxContainerDepth.");
    }
    if (static_cast<uint64_t>(count) > session.maxTotalContainerItems() - budget->nodes) {
        throw NativeFailure(kResourceLimit, "setMatroskaChapterEditions",
                "Matroska chapter nodes exceed maxTotalContainerItems.");
    }
    budget->nodes += static_cast<uint64_t>(count);
    std::vector<NativeMatroskaChapterRecord> result;
    result.reserve(static_cast<size_t>(count));
    for (jsize index = 0; index < count; ++index) {
        jobject chapter = environment->GetObjectArrayElement(array, index);
        if (chapter == nullptr || pending(environment)) {
            if (chapter != nullptr) environment->DeleteLocalRef(chapter);
            throw NativeFailure(kInvalidArgument, "setMatroskaChapterEditions",
                    "Matroska chapter arrays must not contain null entries.");
        }
        jclass dtoClass = environment->GetObjectClass(chapter);
        if (dtoClass == nullptr || pending(environment)) {
            environment->DeleteLocalRef(chapter);
            throw NativeFailure(kNativeUnknown, "setMatroskaChapterEditions",
                    "Could not inspect a Matroska chapter DTO.");
        }
        const jfieldID startField = getFieldIdCached(environment, dtoClass, "timeStartNanoseconds", "J");
        const jfieldID endField = getFieldIdCached(environment, dtoClass, "timeEndNanoseconds", "J");
        const jfieldID uidField = getFieldIdCached(environment, dtoClass, "uid", "J");
        const jfieldID hiddenField = getFieldIdCached(environment, dtoClass, "hidden", "Z");
        const jfieldID displaysField = getFieldIdCached(environment, dtoClass, "displays",
                "[Lio/github/jub0h/taglib/android/internal/NativeMatroskaChapterDisplay;");
        if (startField == nullptr || endField == nullptr || uidField == nullptr
                || hiddenField == nullptr || displaysField == nullptr || pending(environment)) {
            environment->DeleteLocalRef(dtoClass);
            environment->DeleteLocalRef(chapter);
            throw NativeFailure(kNativeUnknown, "setMatroskaChapterEditions",
                    "The Matroska chapter DTO layout is invalid.");
        }
        const jlong start = environment->GetLongField(chapter, startField);
        const jlong end = environment->GetLongField(chapter, endField);
        NativeMatroskaChapterRecord record;
        if (start < 0 || end < 0 || (end != 0 && end < start)) {
            environment->DeleteLocalRef(dtoClass);
            environment->DeleteLocalRef(chapter);
            throw NativeFailure(kInvalidArgument, "setMatroskaChapterEditions",
                    "Matroska chapter timestamps must be non-negative and the end must not precede the start.");
        }
        record.timeStartNanoseconds = static_cast<uint64_t>(start);
        record.timeEndNanoseconds = static_cast<uint64_t>(end);
        record.uid = fromJLongBits(environment->GetLongField(chapter, uidField));
        record.hidden = environment->GetBooleanField(chapter, hiddenField) == JNI_TRUE;
        auto displays = static_cast<jobjectArray>(environment->GetObjectField(chapter, displaysField));
        if (pending(environment)) {
            environment->DeleteLocalRef(dtoClass);
            environment->DeleteLocalRef(chapter);
            if (displays != nullptr) environment->DeleteLocalRef(displays);
            return {};
        }
        record.displays = readDisplayArray(environment, displays, session, budget);
        if (displays != nullptr) environment->DeleteLocalRef(displays);
        environment->DeleteLocalRef(dtoClass);
        environment->DeleteLocalRef(chapter);
        if (pending(environment)) return {};
        result.push_back(std::move(record));
    }
    return result;
}

std::vector<NativeMatroskaChapterEditionRecord> readEditionArray(
        JNIEnv *environment,
        jobjectArray array,
        NativeSession &session
) {
    if (array == nullptr) {
        throw NativeFailure(kInvalidArgument, "setMatroskaChapterEditions",
                "The Matroska chapter edition array must not be null.");
    }
    const jsize count = environment->GetArrayLength(array);
    if (pending(environment)) return {};
    if (count < 0 || static_cast<uint64_t>(count) > session.maxContainerItemsPerLevel()
            || static_cast<uint64_t>(count) > session.maxTotalContainerItems()) {
        throw NativeFailure(kResourceLimit, "setMatroskaChapterEditions",
                "Matroska chapter edition count exceeds the configured container item limits.");
    }
    if (count > 0 && session.maxContainerDepth() < 1U) {
        throw NativeFailure(kResourceLimit, "setMatroskaChapterEditions",
                "Matroska chapter editions exceed maxContainerDepth.");
    }
    InputBudget budget;
    budget.nodes = static_cast<uint64_t>(count);
    std::vector<NativeMatroskaChapterEditionRecord> result;
    result.reserve(static_cast<size_t>(count));
    for (jsize index = 0; index < count; ++index) {
        jobject edition = environment->GetObjectArrayElement(array, index);
        if (edition == nullptr || pending(environment)) {
            if (edition != nullptr) environment->DeleteLocalRef(edition);
            throw NativeFailure(kInvalidArgument, "setMatroskaChapterEditions",
                    "Matroska chapter edition arrays must not contain null entries.");
        }
        jclass dtoClass = environment->GetObjectClass(edition);
        if (dtoClass == nullptr || pending(environment)) {
            environment->DeleteLocalRef(edition);
            throw NativeFailure(kNativeUnknown, "setMatroskaChapterEditions",
                    "Could not inspect a Matroska chapter edition DTO.");
        }
        const jfieldID uidField = getFieldIdCached(environment, dtoClass, "uid", "J");
        const jfieldID defaultField = getFieldIdCached(environment, dtoClass, "isDefault", "Z");
        const jfieldID orderedField = getFieldIdCached(environment, dtoClass, "isOrdered", "Z");
        const jfieldID chaptersField = getFieldIdCached(environment, dtoClass, "chapters",
                "[Lio/github/jub0h/taglib/android/internal/NativeMatroskaChapter;");
        if (uidField == nullptr || defaultField == nullptr || orderedField == nullptr
                || chaptersField == nullptr || pending(environment)) {
            environment->DeleteLocalRef(dtoClass);
            environment->DeleteLocalRef(edition);
            throw NativeFailure(kNativeUnknown, "setMatroskaChapterEditions",
                    "The Matroska chapter edition DTO layout is invalid.");
        }
        NativeMatroskaChapterEditionRecord record;
        record.uid = fromJLongBits(environment->GetLongField(edition, uidField));
        record.isDefault = environment->GetBooleanField(edition, defaultField) == JNI_TRUE;
        record.isOrdered = environment->GetBooleanField(edition, orderedField) == JNI_TRUE;
        auto chapters = static_cast<jobjectArray>(environment->GetObjectField(edition, chaptersField));
        if (pending(environment)) {
            environment->DeleteLocalRef(dtoClass);
            environment->DeleteLocalRef(edition);
            if (chapters != nullptr) environment->DeleteLocalRef(chapters);
            return {};
        }
        record.chapters = readChapterArray(environment, chapters, session, &budget);
        if (chapters != nullptr) environment->DeleteLocalRef(chapters);
        environment->DeleteLocalRef(dtoClass);
        environment->DeleteLocalRef(edition);
        if (pending(environment)) return {};
        if (record.chapters.empty()) {
            throw NativeFailure(kInvalidArgument, "setMatroskaChapterEditions",
                    "Matroska chapter editions must contain at least one direct chapter.");
        }
        result.push_back(std::move(record));
    }
    return result;
}

} // namespace

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMatroskaChapterEditions(
        JNIEnv *environment, jclass bridgeClass, jlong handle
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::vector<NativeMatroskaChapterEditionRecord> editions;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            editions = session->matroskaChapterEditions();
        }
        jclass dtoClass = findClassCached(environment, kEditionClass);
        if (dtoClass == nullptr || pending(environment)) return nullptr;
        if (editions.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
            environment->DeleteLocalRef(dtoClass);
            throw NativeFailure(kResourceLimit, "matroskaChapterEditions",
                    "Matroska chapter edition count exceeds the JNI array limit.");
        }
        jobjectArray result = environment->NewObjectArray(
                static_cast<jsize>(editions.size()), dtoClass, nullptr);
        if (result == nullptr || pending(environment)) {
            environment->DeleteLocalRef(dtoClass);
            return nullptr;
        }
        for (jsize index = 0; index < static_cast<jsize>(editions.size()); ++index) {
            ScopedJniLocalFrame itemFrame(environment, 16);
            if (!itemFrame.isActive()) return nullptr;
            jobject edition = newEdition(environment, editions[static_cast<size_t>(index)]);
            if (edition == nullptr || pending(environment)) {
                if (edition != nullptr) environment->DeleteLocalRef(edition);
                environment->DeleteLocalRef(dtoClass);
                environment->DeleteLocalRef(result);
                return nullptr;
            }
            environment->SetObjectArrayElement(result, index, edition);
            environment->DeleteLocalRef(edition);
            if (pending(environment)) {
                environment->DeleteLocalRef(dtoClass);
                environment->DeleteLocalRef(result);
                return nullptr;
            }
        }
        environment->DeleteLocalRef(dtoClass);
        return result;
    } catch (...) {
        throwCurrentException(environment, "matroskaChapterEditions");
        return nullptr;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetMatroskaChapterEditions(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jobjectArray editionsArray
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return JNI_FALSE;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        const auto editions = readEditionArray(environment, editionsArray, *session);
        if (pending(environment)) return JNI_FALSE;
        return session->setMatroskaChapterEditions(editions) ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        throwCurrentException(environment, "setMatroskaChapterEditions");
        return JNI_FALSE;
    }
}
