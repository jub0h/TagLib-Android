#include "native_bridge_internal.h"

#include <limits>
#include <string>
#include <utility>
#include <vector>

using namespace taglib_android::internal;

namespace {

constexpr const char *kMp4ChapterListClass =
        "io/github/jub0h/taglib/android/internal/NativeMp4ChapterList";

bool pending(JNIEnv *environment) {
    return environment->ExceptionCheck();
}

jobject newChapterList(JNIEnv *environment, const NativeMp4ChapterListRecord &record) {
    if (record.chapters.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw NativeFailure(kResourceLimit, "mp4Chapters",
                "The MP4 chapter count exceeds the JNI array limit.");
    }
    jclass dtoClass = findClassCached(environment, kMp4ChapterListClass);
    if (dtoClass == nullptr || pending(environment)) return nullptr;
    const jmethodID constructor = getMethodIdCached(environment, dtoClass, "<init>",
            "(I[Ljava/lang/String;[J[J)V");
    if (constructor == nullptr || pending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }

    jclass stringClass = findClassCached(environment, "java/lang/String");
    if (stringClass == nullptr || pending(environment)) {
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jobjectArray titles = environment->NewObjectArray(
            static_cast<jsize>(record.chapters.size()), stringClass, nullptr);
    if (titles == nullptr || pending(environment)) {
        environment->DeleteLocalRef(stringClass);
        environment->DeleteLocalRef(dtoClass);
        return nullptr;
    }
    jlongArray starts = environment->NewLongArray(static_cast<jsize>(record.chapters.size()));
    jlongArray durations = environment->NewLongArray(static_cast<jsize>(record.chapters.size()));
    std::vector<jlong> startValues;
    std::vector<jlong> durationValues;
    startValues.reserve(record.chapters.size());
    durationValues.reserve(record.chapters.size());

    bool failed = starts == nullptr || durations == nullptr || pending(environment);
    if (!failed) {
        for (jsize index = 0; index < static_cast<jsize>(record.chapters.size()); ++index) {
            ScopedJniLocalFrame itemFrame(environment, 4);
            if (!itemFrame.isActive()) return nullptr;
            const auto &chapter = record.chapters[static_cast<size_t>(index)];
            jstring title = newUtf8StringOrThrow(environment, chapter.title);
            if (title == nullptr || pending(environment)) {
                failed = true;
                break;
            }
            environment->SetObjectArrayElement(titles, index, title);
            environment->DeleteLocalRef(title);
            if (pending(environment)) {
                failed = true;
                break;
            }
            startValues.push_back(static_cast<jlong>(chapter.startTimeMillis));
            durationValues.push_back(static_cast<jlong>(chapter.durationMillis));
        }
        if (!failed) {
            if (!startValues.empty()) {
                environment->SetLongArrayRegion(starts, 0,
                        static_cast<jsize>(startValues.size()), startValues.data());
                environment->SetLongArrayRegion(durations, 0,
                        static_cast<jsize>(durationValues.size()), durationValues.data());
            }
            failed = pending(environment);
        }
    }

    jobject result = nullptr;
    if (!failed) {
        result = environment->NewObject(dtoClass, constructor,
                record.state, titles, starts, durations);
    }
    if (titles != nullptr) environment->DeleteLocalRef(titles);
    if (starts != nullptr) environment->DeleteLocalRef(starts);
    if (durations != nullptr) environment->DeleteLocalRef(durations);
    if (stringClass != nullptr) environment->DeleteLocalRef(stringClass);
    environment->DeleteLocalRef(dtoClass);
    return pending(environment) ? nullptr : result;
}

void readChapterInputs(
        JNIEnv *environment,
        jobjectArray titleArray,
        jlongArray startArray,
        NativeSession &session,
        std::vector<std::string> *titles,
        std::vector<int64_t> *starts
) {
    if (titleArray == nullptr || startArray == nullptr || titles == nullptr || starts == nullptr) {
        throw NativeFailure(kInvalidArgument, "setMp4Chapters",
                "MP4 chapter arrays must not be null.");
    }
    const jsize titleCount = environment->GetArrayLength(titleArray);
    const jsize startCount = environment->GetArrayLength(startArray);
    if (pending(environment)) return;
    if (titleCount < 0 || startCount < 0 || titleCount != startCount) {
        throw NativeFailure(kInvalidArgument, "setMp4Chapters",
                "MP4 chapter title and start-time arrays must have matching lengths.");
    }
    if (static_cast<uint64_t>(titleCount) > session.maxTextFields()) {
        throw NativeFailure(kResourceLimit, "setMp4Chapters",
                "The MP4 chapter count exceeds maxTextFields.", 0,
                "maxTextFields", static_cast<jlong>(titleCount),
                static_cast<jlong>(session.maxTextFields()));
    }

    std::vector<jlong> startValues(static_cast<size_t>(startCount));
    if (startCount > 0) {
        environment->GetLongArrayRegion(startArray, 0, startCount, startValues.data());
        if (pending(environment)) return;
    }
    titles->reserve(static_cast<size_t>(titleCount));
    starts->reserve(static_cast<size_t>(startCount));
    uint64_t totalTitleBytes = 0U;
    for (jsize index = 0; index < titleCount; ++index) {
        auto title = static_cast<jstring>(environment->GetObjectArrayElement(titleArray, index));
        if (title == nullptr || pending(environment)) {
            if (title != nullptr) environment->DeleteLocalRef(title);
            throw NativeFailure(kInvalidArgument, "setMp4Chapters",
                    "MP4 chapter titles must not contain null entries.");
        }
        std::string value = readJavaString(environment, title,
                "An MP4 chapter title", "setMp4Chapters", session.maxTextFieldBytes());
        environment->DeleteLocalRef(title);
        if (pending(environment)) return;
        const uint64_t valueBytes = static_cast<uint64_t>(value.size());
        if (valueBytes > session.maxMetadataBytes()
                || totalTitleBytes > session.maxMetadataBytes() - valueBytes) {
            throw NativeFailure(kResourceLimit, "setMp4Chapters",
                    "MP4 chapter titles exceed maxMetadataBytes.", 0,
                    "maxMetadataBytes", static_cast<jlong>(totalTitleBytes + valueBytes),
                    static_cast<jlong>(session.maxMetadataBytes()));
        }
        totalTitleBytes += valueBytes;
        titles->push_back(std::move(value));
        starts->push_back(static_cast<int64_t>(startValues[static_cast<size_t>(index)]));
    }
}

} // namespace

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMp4Chapters(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint system
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return nullptr;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        NativeMp4ChapterListRecord record;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            record = session->mp4Chapters(system);
        }
        return newChapterList(environment, record);
    } catch (...) {
        throwCurrentException(environment, "mp4Chapters");
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeSetMp4Chapters(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint system,
        jobjectArray titlesArray, jlongArray startsArray
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        std::vector<std::string> titles;
        std::vector<int64_t> starts;
        readChapterInputs(environment, titlesArray, startsArray, *session, &titles, &starts);
        if (pending(environment)) return;
        session->setMp4Chapters(system, titles, starts);
    } catch (...) {
        throwCurrentException(environment, "setMp4Chapters");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeRemoveMp4Chapters(
        JNIEnv *environment, jclass bridgeClass, jlong handle, jint system
) {
    (void) bridgeClass;
    try {
        if (pending(environment)) return;
        std::shared_ptr<NativeSession> session = acquireSession(handle);
        std::lock_guard<std::mutex> guard(session->mutex());
        session->removeMp4Chapters(system);
    } catch (...) {
        throwCurrentException(environment, "removeMp4Chapters");
    }
}
