#include "native_bridge_internal.h"

#include <cstring>
#include <limits>
#include <vector>

using namespace taglib_android::internal;

namespace {

bool pending(JNIEnv *env) { return env->ExceptionCheck(); }

jlong toBits(uint64_t value) {
    jlong result = 0;
    static_assert(sizeof(result) == sizeof(value), "JNI long must be 64-bit.");
    std::memcpy(&result, &value, sizeof(result));
    return result;
}

jobject newTrack(JNIEnv *env, const NativeMatroskaTrackRecord &r) {
    jclass cls = findClassCached(env, "io/github/jub0h/taglib/android/internal/NativeMatroskaTrack");
    if (!cls || pending(env)) return nullptr;
    jmethodID ctor = getMethodIdCached(env, cls, "<init>", "([J[Z[D[Z[Ljava/lang/String;[Z)V");
    if (!ctor || pending(env)) { env->DeleteLocalRef(cls); return nullptr; }
    jlong nums[13] = {toBits(r.trackNumber), toBits(r.trackUid), toBits(r.trackType),
        toBits(r.defaultDurationNanoseconds), toBits(r.codecDelayNanoseconds),
        toBits(r.seekPreRollNanoseconds), toBits(r.audioChannels), toBits(r.audioBitDepth),
        toBits(r.videoPixelWidth), toBits(r.videoPixelHeight), toBits(r.videoDisplayWidth),
        toBits(r.videoDisplayHeight), toBits(r.videoDisplayUnit)};
    jboolean present[13] = {r.hasTrackNumber, r.hasTrackUid, r.hasTrackType,
        r.hasDefaultDurationNanoseconds, r.hasCodecDelayNanoseconds, r.hasSeekPreRollNanoseconds,
        r.hasAudioChannels, r.hasAudioBitDepth, r.hasVideoPixelWidth, r.hasVideoPixelHeight,
        r.hasVideoDisplayWidth, r.hasVideoDisplayHeight, r.hasVideoDisplayUnit};
    jdouble doubles[2] = {r.audioSamplingFrequencyHz, r.audioOutputSamplingFrequencyHz};
    jboolean doublesPresent[2] = {r.hasAudioSamplingFrequencyHz, r.hasAudioOutputSamplingFrequencyHz};
    jboolean flags[3] = {r.enabled, r.defaultTrack, r.forced};
    jlongArray numArray = env->NewLongArray(13);
    jbooleanArray presentArray = env->NewBooleanArray(13);
    jdoubleArray doubleArray = env->NewDoubleArray(2);
    jbooleanArray doublePresentArray = env->NewBooleanArray(2);
    jbooleanArray flagArray = env->NewBooleanArray(3);
    jclass stringClass = findClassCached(env, "java/lang/String");
    jobjectArray strings = stringClass ? env->NewObjectArray(3, stringClass, nullptr) : nullptr;
    if (!numArray || !presentArray || !doubleArray || !doublePresentArray || !flagArray || !strings || pending(env)) {
        if (numArray) env->DeleteLocalRef(numArray);
        if (presentArray) env->DeleteLocalRef(presentArray);
        if (doubleArray) env->DeleteLocalRef(doubleArray);
        if (doublePresentArray) env->DeleteLocalRef(doublePresentArray);
        if (flagArray) env->DeleteLocalRef(flagArray);
        if (strings) env->DeleteLocalRef(strings);
        if (stringClass) env->DeleteLocalRef(stringClass);
        env->DeleteLocalRef(cls); return nullptr;
    }
    env->SetLongArrayRegion(numArray, 0, 13, nums);
    env->SetBooleanArrayRegion(presentArray, 0, 13, present);
    env->SetDoubleArrayRegion(doubleArray, 0, 2, doubles);
    env->SetBooleanArrayRegion(doublePresentArray, 0, 2, doublesPresent);
    env->SetBooleanArrayRegion(flagArray, 0, 3, flags);
    const std::string textValues[3] = {r.codecId, r.name, r.language};
    for (jsize i = 0; i < 3 && !pending(env); ++i) {
        jstring value = newUtf8StringOrThrow(env, textValues[i]);
        if (!value) break;
        env->SetObjectArrayElement(strings, i, value);
        env->DeleteLocalRef(value);
    }
    jobject result = nullptr;
    if (!pending(env)) result = env->NewObject(cls, ctor, numArray, presentArray,
            doubleArray, doublePresentArray, strings, flagArray);
    env->DeleteLocalRef(numArray); env->DeleteLocalRef(presentArray);
    env->DeleteLocalRef(doubleArray); env->DeleteLocalRef(doublePresentArray);
    env->DeleteLocalRef(flagArray); env->DeleteLocalRef(strings);
    env->DeleteLocalRef(stringClass); env->DeleteLocalRef(cls);
    return pending(env) ? nullptr : result;
}

jobject newCuePosition(JNIEnv *env, const NativeMatroskaCuePositionRecord &r) {
    jclass cls = findClassCached(env, "io/github/jub0h/taglib/android/internal/NativeMatroskaCueTrackPosition");
    if (!cls || pending(env)) return nullptr;
    jmethodID ctor = getMethodIdCached(env, cls, "<init>", "([J[Z[J)V");
    if (!ctor || pending(env)) { env->DeleteLocalRef(cls); return nullptr; }
    jlong values[6] = {toBits(r.trackNumber), toBits(r.clusterPosition), toBits(r.relativePosition),
        toBits(r.blockNumber), toBits(r.durationSegmentTicks), toBits(r.codecStatePosition)};
    jboolean present[6] = {JNI_TRUE, JNI_TRUE, r.hasRelativePosition, r.hasBlockNumber,
        r.hasDurationSegmentTicks, r.hasCodecStatePosition};
    jlongArray valueArray = env->NewLongArray(6);
    jbooleanArray presentArray = env->NewBooleanArray(6);
    jlongArray references = env->NewLongArray(static_cast<jsize>(r.referenceTimes.size()));
    if (!valueArray || !presentArray || !references || pending(env)) {
        if (valueArray) env->DeleteLocalRef(valueArray);
        if (presentArray) env->DeleteLocalRef(presentArray);
        if (references) env->DeleteLocalRef(references);
        env->DeleteLocalRef(cls); return nullptr;
    }
    env->SetLongArrayRegion(valueArray, 0, 6, values);
    env->SetBooleanArrayRegion(presentArray, 0, 6, present);
    std::vector<jlong> refs; refs.reserve(r.referenceTimes.size());
    for (uint64_t value : r.referenceTimes) refs.push_back(toBits(value));
    if (!refs.empty()) env->SetLongArrayRegion(references, 0, static_cast<jsize>(refs.size()), refs.data());
    jobject result = pending(env) ? nullptr : env->NewObject(cls, ctor, valueArray, presentArray, references);
    env->DeleteLocalRef(valueArray); env->DeleteLocalRef(presentArray);
    env->DeleteLocalRef(references); env->DeleteLocalRef(cls);
    return pending(env) ? nullptr : result;
}

jobject newCuePoint(JNIEnv *env, const NativeMatroskaCuePointRecord &r) {
    jclass cls = findClassCached(env, "io/github/jub0h/taglib/android/internal/NativeMatroskaCuePoint");
    jclass positionClass = findClassCached(env, "io/github/jub0h/taglib/android/internal/NativeMatroskaCueTrackPosition");
    if (!cls || !positionClass || pending(env)) { if (cls) env->DeleteLocalRef(cls); if (positionClass) env->DeleteLocalRef(positionClass); return nullptr; }
    jmethodID ctor = getMethodIdCached(env, cls, "<init>", "(J[Lio/github/jub0h/taglib/android/internal/NativeMatroskaCueTrackPosition;)V");
    jobjectArray positions = env->NewObjectArray(static_cast<jsize>(r.positions.size()), positionClass, nullptr);
    if (!ctor || !positions || pending(env)) { if (positions) env->DeleteLocalRef(positions); env->DeleteLocalRef(positionClass); env->DeleteLocalRef(cls); return nullptr; }
    for (jsize i = 0; i < static_cast<jsize>(r.positions.size()); ++i) {
        ScopedJniLocalFrame itemFrame(env, 12);
        if (!itemFrame.isActive()) return nullptr;
        jobject value = newCuePosition(env, r.positions[static_cast<size_t>(i)]);
        if (!value || pending(env)) { if (value) env->DeleteLocalRef(value); env->DeleteLocalRef(positions); env->DeleteLocalRef(positionClass); env->DeleteLocalRef(cls); return nullptr; }
        env->SetObjectArrayElement(positions, i, value); env->DeleteLocalRef(value);
        if (pending(env)) { env->DeleteLocalRef(positions); env->DeleteLocalRef(positionClass); env->DeleteLocalRef(cls); return nullptr; }
    }
    jobject result = env->NewObject(cls, ctor, toBits(r.timeTicks), positions);
    env->DeleteLocalRef(positions); env->DeleteLocalRef(positionClass); env->DeleteLocalRef(cls);
    return pending(env) ? nullptr : result;
}

jobject newSeekEntry(JNIEnv *env, const NativeMatroskaSeekHeadEntryRecord &r) {
    jclass cls = findClassCached(env, "io/github/jub0h/taglib/android/internal/NativeMatroskaSeekHeadEntry");
    if (!cls || pending(env)) return nullptr;
    jmethodID ctor = getMethodIdCached(env, cls, "<init>", "(IJJZ)V");
    jobject result = ctor ? env->NewObject(cls, ctor, static_cast<jint>(r.elementId),
            toBits(r.relativePosition), toBits(r.absolutePosition),
            r.hasAbsolutePosition ? JNI_TRUE : JNI_FALSE) : nullptr;
    env->DeleteLocalRef(cls);
    return pending(env) ? nullptr : result;
}

jobject newEbmlElement(JNIEnv *env, const NativeMatroskaEbmlElementRecord &r) {
    jclass cls = findClassCached(env, "io/github/jub0h/taglib/android/internal/NativeMatroskaEbmlElement");
    if (!cls || pending(env)) return nullptr;
    jmethodID ctor = getMethodIdCached(env, cls, "<init>",
            "(IJJJJIIIIIZZZZJZDZLjava/lang/String;Z)V");
    jstring stringValue = r.hasStringValue ? newUtf8StringOrThrow(env, r.stringValue) : nullptr;
    jobject result = ctor && (!r.hasStringValue || stringValue != nullptr)
            ? env->NewObject(cls, ctor, static_cast<jint>(r.elementId),
                    toBits(r.offset), toBits(r.headerSize), toBits(r.dataSize), toBits(r.totalSize),
                    static_cast<jint>(r.depth), static_cast<jint>(r.parentElementId),
                    static_cast<jint>(r.payloadKind), static_cast<jint>(r.idLengthBytes),
                    static_cast<jint>(r.sizeLengthBytes), r.valueDecoded ? JNI_TRUE : JNI_FALSE,
                    r.payloadBytesExposed ? JNI_TRUE : JNI_FALSE,
                    r.hasUnknownSize ? JNI_TRUE : JNI_FALSE,
                    r.binaryPayloadReadable ? JNI_TRUE : JNI_FALSE, toBits(r.unsignedValue),
                    r.hasUnsignedValue ? JNI_TRUE : JNI_FALSE, static_cast<jdouble>(r.floatingValue),
                    r.hasFloatingValue ? JNI_TRUE : JNI_FALSE, stringValue,
                    r.hasStringValue ? JNI_TRUE : JNI_FALSE) : nullptr;
    if (stringValue) env->DeleteLocalRef(stringValue);
    env->DeleteLocalRef(cls);
    return pending(env) ? nullptr : result;
}

template<typename T, typename Builder>
jobjectArray buildArray(JNIEnv *env, const std::vector<T> &items, const char *className, Builder builder) {
    if (items.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        throw NativeFailure(kResourceLimit, "matroskaInspection", "Matroska inspection count exceeds the JNI array limit.");
    }
    jclass cls = findClassCached(env, className);
    if (!cls || pending(env)) return nullptr;
    jobjectArray result = env->NewObjectArray(static_cast<jsize>(items.size()), cls, nullptr);
    if (!result || pending(env)) { env->DeleteLocalRef(cls); return nullptr; }
    for (jsize i = 0; i < static_cast<jsize>(items.size()); ++i) {
        ScopedJniLocalFrame itemFrame(env, 16);
        if (!itemFrame.isActive()) return nullptr;
        jobject item = builder(env, items[static_cast<size_t>(i)]);
        if (!item || pending(env)) { if (item) env->DeleteLocalRef(item); env->DeleteLocalRef(result); env->DeleteLocalRef(cls); return nullptr; }
        env->SetObjectArrayElement(result, i, item); env->DeleteLocalRef(item);
        if (pending(env)) { env->DeleteLocalRef(result); env->DeleteLocalRef(cls); return nullptr; }
    }
    env->DeleteLocalRef(cls);
    return result;
}

} // namespace

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMatroskaTracks(
        JNIEnv *env, jclass, jlong handle) {
    try {
        if (pending(env)) return nullptr;
        auto session = acquireSession(handle);
        std::vector<NativeMatroskaTrackRecord> items;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            items = session->matroskaTracks();
        }
        return buildArray(env, items, "io/github/jub0h/taglib/android/internal/NativeMatroskaTrack", newTrack);
    } catch (...) { throwCurrentException(env, "matroskaTracks"); return nullptr; }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMatroskaCuePoints(
        JNIEnv *env, jclass, jlong handle) {
    try {
        if (pending(env)) return nullptr;
        auto session = acquireSession(handle);
        std::vector<NativeMatroskaCuePointRecord> items;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            items = session->matroskaCuePoints();
        }
        return buildArray(env, items, "io/github/jub0h/taglib/android/internal/NativeMatroskaCuePoint", newCuePoint);
    } catch (...) { throwCurrentException(env, "matroskaCuePoints"); return nullptr; }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMatroskaSeekHeadEntries(
        JNIEnv *env, jclass, jlong handle) {
    try {
        if (pending(env)) return nullptr;
        auto session = acquireSession(handle);
        std::vector<NativeMatroskaSeekHeadEntryRecord> items;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            items = session->matroskaSeekHeadEntries();
        }
        return buildArray(env, items, "io/github/jub0h/taglib/android/internal/NativeMatroskaSeekHeadEntry", newSeekEntry);
    } catch (...) { throwCurrentException(env, "matroskaSeekHeadEntries"); return nullptr; }
}

extern "C" JNIEXPORT jobject JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeGetMatroskaEbmlSnapshot(
        JNIEnv *env, jclass, jlong handle) {
    try {
        if (pending(env)) return nullptr;
        auto session = acquireSession(handle);
        std::vector<NativeMatroskaEbmlElementRecord> items;
        bool complete = false;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            if (!session->matroskaEbmlSnapshot(&items, &complete)) return nullptr;
        }
        jobjectArray elements = buildArray(env, items, "io/github/jub0h/taglib/android/internal/NativeMatroskaEbmlElement", newEbmlElement);
        if (!elements || pending(env)) return nullptr;
        jclass cls = findClassCached(env, "io/github/jub0h/taglib/android/internal/NativeMatroskaEbmlSnapshot");
        if (!cls || pending(env)) { env->DeleteLocalRef(elements); return nullptr; }
        jmethodID ctor = getMethodIdCached(env, cls, "<init>", "(Z[Lio/github/jub0h/taglib/android/internal/NativeMatroskaEbmlElement;)V");
        jobject result = ctor ? env->NewObject(cls, ctor, complete ? JNI_TRUE : JNI_FALSE, elements) : nullptr;
        env->DeleteLocalRef(elements); env->DeleteLocalRef(cls);
        return pending(env) ? nullptr : result;
    } catch (...) { throwCurrentException(env, "matroskaEbmlSnapshot"); return nullptr; }
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_io_github_jub0h_taglib_android_internal_NativeBridge_nativeReadMatroskaEbmlBinaryElement(
        JNIEnv *env, jclass, jlong handle, jint index, jlong maxElementBytes, jlong maxTotalBytes) {
    try {
        if (pending(env)) return nullptr;
        if (index < 0 || maxElementBytes <= 0 || maxTotalBytes <= 0) {
            throw NativeFailure(kInvalidArgument, "readMatroskaEbmlBinaryElement", "The EBML binary read arguments are invalid.");
        }
        auto session = acquireSession(handle);
        TagLib::ByteVector bytes;
        {
            std::lock_guard<std::mutex> guard(session->mutex());
            bytes = session->readMatroskaEbmlBinaryElement(
                    static_cast<unsigned int>(index), static_cast<uint64_t>(maxElementBytes),
                    static_cast<uint64_t>(maxTotalBytes));
        }
        if (bytes.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
            throw NativeFailure(kResourceLimit, "readMatroskaEbmlBinaryElement", "The EBML binary payload exceeds the JNI array limit.");
        }
        jbyteArray result = env->NewByteArray(static_cast<jsize>(bytes.size()));
        if (result == nullptr || pending(env)) return nullptr;
        if (!bytes.isEmpty()) {
            env->SetByteArrayRegion(result, 0, static_cast<jsize>(bytes.size()),
                    reinterpret_cast<const jbyte *>(bytes.data()));
        }
        if (pending(env)) { env->DeleteLocalRef(result); return nullptr; }
        return result;
    } catch (...) { throwCurrentException(env, "readMatroskaEbmlBinaryElement"); return nullptr; }
}
