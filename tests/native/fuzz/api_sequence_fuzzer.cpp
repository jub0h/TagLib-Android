#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <unistd.h>

#include "fileref.h"
#include "tpropertymap.h"
#include "tstring.h"
#include "tstringlist.h"
#include "taglib_android_compression_budget.h"
#include "taglib_android_container_budget.h"

namespace {

constexpr size_t kMaxInputBytes = 1024U * 1024U;
constexpr unsigned int kMaxComplexPropertyKeys = 16U;

class TemporaryInputFile final {
public:
    TemporaryInputFile() = default;

    TemporaryInputFile(const TemporaryInputFile &) = delete;
    TemporaryInputFile &operator=(const TemporaryInputFile &) = delete;

    ~TemporaryInputFile() {
        if (!path_.empty()) {
            (void) ::unlink(path_.c_str());
        }
    }

    bool write(const uint8_t *data, size_t size) {
        char pathTemplate[] = "/tmp/taglib-android-api-fuzz-XXXXXX";
        const int descriptor = ::mkstemp(pathTemplate);
        if (descriptor < 0) {
            return false;
        }
        path_ = pathTemplate;

        size_t offset = 0U;
        while (offset < size) {
            const ssize_t count = ::write(descriptor, data + offset, size - offset);
            if (count > 0) {
                offset += static_cast<size_t>(count);
                continue;
            }
            if (count < 0 && errno == EINTR) {
                continue;
            }
            (void) ::close(descriptor);
            return false;
        }

        if (::close(descriptor) != 0) {
            return false;
        }
        return true;
    }

    const char *path() const { return path_.c_str(); }

private:
    std::string path_;
};

void readComplexProperties(TagLib::FileRef &file, bool writeBack) {
    const TagLib::StringList keys = file.complexPropertyKeys();
    unsigned int visited = 0U;
    for (auto it = keys.begin(); it != keys.end()
            && visited < kMaxComplexPropertyKeys; ++it, ++visited) {
        const auto values = file.complexProperties(*it);
        if (writeBack && !values.isEmpty()) {
            (void) file.setComplexProperties(*it, values);
        }
    }
}

TagLib::String makeFuzzTitle(const uint8_t *data, size_t size) {
    static constexpr char kHex[] = "0123456789abcdef";
    const size_t sampleSize = std::min(size, static_cast<size_t>(16U));
    std::string value("Fuzz-");
    value.reserve(5U + sampleSize * 2U);
    for (size_t index = 0U; index < sampleSize; ++index) {
        const uint8_t byte = data[index];
        value.push_back(kHex[(byte >> 4U) & 0x0fU]);
        value.push_back(kHex[byte & 0x0fU]);
    }
    return TagLib::String(value, TagLib::String::UTF8);
}

void inspectFile(TagLib::FileRef &file) {
    if (file.isNull() || file.file() == nullptr) {
        return;
    }
    (void) file.properties();
    (void) file.audioProperties();
    readComplexProperties(file, false);
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (data == nullptr || size == 0U || size > kMaxInputBytes) {
        return 0;
    }

    taglib_android::ContainerBudgetState containerState;
    containerState.limits.maxTotalContainerItems = 16384U;
    containerState.limits.maxContainerDepth = 32U;
    containerState.limits.maxContainerItemsPerLevel = 4096U;
    taglib_android::ScopedContainerBudget containerScope(containerState);
    taglib_android::CompressionBudgetState compressionState;
    compressionState.limits.maxCompressionRatio = 64U;
    taglib_android::ScopedCompressionBudget compressionScope(compressionState);

    TemporaryInputFile input;
    if (!input.write(data, size)) {
        return 0;
    }

    {
        TagLib::FileRef file(input.path(), true, TagLib::AudioProperties::Fast);
        if (file.isNull() || file.file() == nullptr) {
            return 0;
        }

        (void) file.properties();
        (void) file.audioProperties();
        readComplexProperties(file, true);

        TagLib::PropertyMap properties = file.properties();
        properties.replace(
                TagLib::String("TITLE"),
                TagLib::StringList(makeFuzzTitle(data, size)));
        (void) file.setProperties(properties);
        (void) file.save();
    }

    {
        TagLib::FileRef reopened(input.path(), true, TagLib::AudioProperties::Fast);
        inspectFile(reopened);
    }

    return 0;
}
