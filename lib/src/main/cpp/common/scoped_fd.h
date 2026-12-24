#pragma once

#include <unistd.h>

namespace taglib_android::internal {

class ScopedFd final {
public:
    explicit ScopedFd(int descriptor) noexcept : descriptor_(descriptor) {}
    ~ScopedFd() {
        if (descriptor_ >= 0) {
            (void) ::close(descriptor_);
        }
    }

    ScopedFd(const ScopedFd &) = delete;
    ScopedFd &operator=(const ScopedFd &) = delete;

    ScopedFd(ScopedFd &&other) noexcept
            : descriptor_(other.release()) {}

    ScopedFd &operator=(ScopedFd &&other) noexcept {
        if (this != &other) {
            if (descriptor_ >= 0) (void) ::close(descriptor_);
            descriptor_ = other.release();
        }
        return *this;
    }

    int get() const noexcept { return descriptor_; }

    int release() noexcept {
        const int descriptor = descriptor_;
        descriptor_ = -1;
        return descriptor;
    }

private:
    int descriptor_;
};

} // namespace taglib_android::internal
