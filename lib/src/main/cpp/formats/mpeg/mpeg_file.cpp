#include "native_bridge_internal.h"

namespace taglib_android::internal {

TagLib::MPEG::File *NativeSession::mpegFile(const char *operation) {
    ensureOpen(operation);
    auto *mpeg = dynamic_cast<TagLib::MPEG::File *>(file_.get());
    return mpeg;
}

} // namespace taglib_android::internal
