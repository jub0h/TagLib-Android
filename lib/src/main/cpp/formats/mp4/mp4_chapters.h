#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "mp4/mp4file.h"
#include "transport/native_dtos.h"

namespace taglib_android::internal {

void deriveMp4ChapterDurations(
        TagLib::MP4::File &file,
        NativeMp4ChapterListRecord *result,
        uint64_t maxMetadataBytes
);

NativeMp4ChapterListRecord readMp4Chapters(
        TagLib::MP4::File &file,
        jint system,
        uint64_t maxMetadataBytes,
        uint64_t maxTextFieldBytes,
        uint64_t maxTextFields
);

void stageMp4Chapters(
        TagLib::MP4::File &file,
        jint system,
        const std::vector<std::string> &titles,
        const std::vector<int64_t> &startTimesMillis,
        uint64_t maxMetadataBytes,
        uint64_t maxTextFieldBytes,
        uint64_t maxTextFields,
        bool *mutationStarted = nullptr
);

bool removeMp4Chapters(
        TagLib::MP4::File &file,
        jint system,
        uint64_t maxMetadataBytes,
        uint64_t maxTextFieldBytes,
        uint64_t maxTextFields,
        bool *mutationStarted = nullptr
);

} // namespace taglib_android::internal
