#pragma once

#include <jni.h>

namespace taglib_android::internal {

constexpr jint kInvalidArgument = 1;
constexpr jint kSourceOpenFailed = 2;
constexpr jint kSourcePermissionDenied = 3;
constexpr jint kUnsupportedFormat = 4;
constexpr jint kInvalidFile = 5;
constexpr jint kReadFailed = 6;
constexpr jint kReadOnly = 7;
constexpr jint kWriteFailed = 8;
constexpr jint kNoSpace = 9;
constexpr jint kSaveRejected = 10;
constexpr jint kSessionClosed = 11;
constexpr jint kNativeException = 12;
constexpr jint kNativeUnknown = 13;
constexpr jint kResourceLimit = 14;
constexpr jint kSourceChanged = 15;
constexpr jint kParserIncomplete = 16;
constexpr jint kCleanupFailed = 17;

jint writeFailureCode(int error);

} // namespace taglib_android::internal
