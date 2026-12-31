#include "native_bridge_internal.h"

#include <atomic>
#include <map>
#include <unordered_map>

namespace taglib_android::internal {

std::mutex gRegistryMutex;
std::unordered_map<jlong, std::shared_ptr<NativeSession>> gSessions;
std::atomic<jlong> gNextHandle{1};

// Publication is serialized only for sessions whose source descriptors expose
// the same regular-file identity. Weak entries avoid retaining idle resources.
std::mutex gResourceMutexesMutex;
std::map<std::pair<uint64_t, uint64_t>, std::weak_ptr<std::mutex>> gResourceMutexes;

namespace {

void pruneExpiredResourceMutexesLocked() {
    for (auto iterator = gResourceMutexes.begin(); iterator != gResourceMutexes.end();) {
        if (iterator->second.expired()) {
            iterator = gResourceMutexes.erase(iterator);
        } else {
            ++iterator;
        }
    }
}

} // namespace

std::shared_ptr<std::mutex> acquireResourceMutex(const struct stat &status) {
    const auto key = std::make_pair(
            static_cast<uint64_t>(status.st_dev),
            static_cast<uint64_t>(status.st_ino)
    );
    std::lock_guard<std::mutex> guard(gResourceMutexesMutex);
    pruneExpiredResourceMutexesLocked();
    const auto existing = gResourceMutexes.find(key);
    if (existing != gResourceMutexes.end()) {
        std::shared_ptr<std::mutex> retained = existing->second.lock();
        if (retained != nullptr) {
            return retained;
        }
    }
    auto created = std::make_shared<std::mutex>();
    gResourceMutexes[key] = created;
    return created;
}

void registerResourceMutexAlias(
        const struct stat &status,
        const std::shared_ptr<std::mutex> &resourceMutex
) {
    const auto key = std::make_pair(
            static_cast<uint64_t>(status.st_dev),
            static_cast<uint64_t>(status.st_ino)
    );
    std::lock_guard<std::mutex> guard(gResourceMutexesMutex);
    gResourceMutexes[key] = resourceMutex;
}

jlong registerSession(std::shared_ptr<NativeSession> session) {
    std::lock_guard<std::mutex> guard(gRegistryMutex);

    const jlong handle = gNextHandle.fetch_add(1);
    if (handle <= 0) {
        throw NativeFailure(
                kNativeUnknown,
                "open",
                "The native session handle space was exhausted."
        );
    }

    gSessions.emplace(handle, std::move(session));
    return handle;
}

std::shared_ptr<NativeSession> acquireSession(jlong handle) {
    if (handle <= 0) {
        throw NativeFailure(
                kInvalidArgument,
                "session",
                "The native session handle is invalid."
        );
    }

    std::lock_guard<std::mutex> guard(gRegistryMutex);
    const auto iterator = gSessions.find(handle);
    if (iterator == gSessions.end()) {
        throw NativeFailure(
                kSessionClosed,
                "session",
                "The native audio session is closed."
        );
    }

    return iterator->second;
}

int duplicateDescriptor(int descriptor) {
    int duplicate;
    do {
        duplicate = ::fcntl(descriptor, F_DUPFD_CLOEXEC, 0);
    } while (duplicate < 0 && errno == EINTR);
    return duplicate;
}

int getDescriptorFlags(int descriptor) {
    int flags;
    do {
        flags = ::fcntl(descriptor, F_GETFL);
    } while (flags < 0 && errno == EINTR);
    return flags;
}

std::shared_ptr<NativeSession> removeSession(jlong handle) {
    std::shared_ptr<NativeSession> session;
    {
        std::lock_guard<std::mutex> guard(gRegistryMutex);
        const auto iterator = gSessions.find(handle);
        if (iterator == gSessions.end()) {
            return nullptr;
        }
        session = std::move(iterator->second);
        gSessions.erase(iterator);
    }
    {
        std::lock_guard<std::mutex> guard(gResourceMutexesMutex);
        pruneExpiredResourceMutexesLocked();
    }
    return session;
}

} // namespace taglib_android::internal
