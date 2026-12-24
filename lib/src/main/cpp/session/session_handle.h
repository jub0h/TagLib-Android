#pragma once

#include <jni.h>

#include <memory>
#include <mutex>
#include <sys/stat.h>

namespace taglib_android::internal {

class NativeSession;

std::shared_ptr<std::mutex> acquireResourceMutex(const struct stat &status);
void registerResourceMutexAlias(
        const struct stat &status,
        const std::shared_ptr<std::mutex> &resourceMutex
);
jlong registerSession(std::shared_ptr<NativeSession> session);
std::shared_ptr<NativeSession> acquireSession(jlong handle);
std::shared_ptr<NativeSession> removeSession(jlong handle);
int duplicateDescriptor(int descriptor);
int getDescriptorFlags(int descriptor);

} // namespace taglib_android::internal
