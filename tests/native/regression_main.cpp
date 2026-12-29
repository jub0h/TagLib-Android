#include "parser_test_support.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

#include "tpropertymap.h"
#include "tstring.h"

namespace {

bool readFile(const std::filesystem::path &path, std::vector<uint8_t> *bytes) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return false;
    }
    bytes->assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    return input.good() || input.eof();
}

bool formatForDirectory(const std::string &directory,
                        taglib_android::testing::ParserFormat *format) {
    using taglib_android::testing::ParserFormat;
    if (directory == "id3") *format = ParserFormat::Id3;
    else if (directory == "flac") *format = ParserFormat::Flac;
    else if (directory == "ogg") *format = ParserFormat::Ogg;
    else if (directory == "mp4") *format = ParserFormat::Mp4;
    else if (directory == "ape") *format = ParserFormat::Ape;
    else return false;
    return true;
}

bool runPropertyMapRegression() {
    TagLib::PropertyMap properties;
    TagLib::StringList initialValues;
    initialValues.append(TagLib::String("first"));
    properties.insert(TagLib::String("title"), initialValues);

    TagLib::StringList appendedValues;
    appendedValues.append(TagLib::String("second"));
    properties.insert(TagLib::String("TITLE"), appendedValues);
    if (properties.size() != 1 || properties.begin()->first != TagLib::String("TITLE")
            || properties.value(TagLib::String("title")).size() != 2U
            || properties.value(TagLib::String("title")).front() != TagLib::String("first")
            || properties.value(TagLib::String("title")).back() != TagLib::String("second")) {
        std::cerr << "PropertyMap insert did not normalize keys and append values\n";
        return false;
    }

    TagLib::StringList replacementValues;
    replacementValues.append(TagLib::String("replacement"));
    properties.replace(TagLib::String("Title"), replacementValues);
    if (properties.value(TagLib::String("TITLE")) != replacementValues) {
        std::cerr << "PropertyMap replace did not replace existing values\n";
        return false;
    }

    TagLib::PropertyMap incoming;
    TagLib::StringList mergedValues;
    mergedValues.append(TagLib::String("merged"));
    incoming.insert(TagLib::String("title"), mergedValues);
    incoming.addUnsupportedData(TagLib::String("OPAQUE_FRAME"));
    properties.addUnsupportedData(TagLib::String("EXISTING_UNSUPPORTED"));
    properties.merge(incoming);
    if (properties.value(TagLib::String("TITLE")).size() != 2U
            || properties.unsupportedData().size() != 2U) {
        std::cerr << "PropertyMap merge did not combine values and unsupported data\n";
        return false;
    }

    properties.erase(TagLib::String("tItLe"));
    if (properties.contains(TagLib::String("TITLE"))) {
        std::cerr << "PropertyMap erase did not normalize keys\n";
        return false;
    }

    TagLib::StringList emptyValues;
    properties.replace(TagLib::String("EMPTY"), emptyValues);
    if (!properties.contains(TagLib::String("EMPTY"))) {
        std::cerr << "PropertyMap replace did not retain an empty value-list entry\n";
        return false;
    }
    properties.removeEmpty();
    if (properties.contains(TagLib::String("EMPTY"))) {
        std::cerr << "PropertyMap removeEmpty did not remove an empty value-list entry\n";
        return false;
    }
    if (properties.unsupportedData().size() != 2U) {
        std::cerr << "PropertyMap removeEmpty discarded unsupported metadata entries\n";
        return false;
    }
    return true;
}

} // namespace

int main(int argc, char **argv) {
    if (argc != 2) {
        std::cerr << "Usage: taglib_android_regression <corpus-directory>\n";
        return 2;
    }

    if (!runPropertyMapRegression()) {
        std::cerr << "TagLib PropertyMap semantics regression failed\n";
        return 1;
    }

    if (!taglib_android::testing::runStreamBudgetRegression()) {
        std::cerr << "CheckedFdIOStream budget boundary regression failed\n";
        return 1;
    }

    size_t fixtureCount = 0;
    size_t validParserCount = 0;
    size_t parserIoRejections = 0;
    for (const auto &entry : std::filesystem::recursive_directory_iterator(argv[1])) {
        if (!entry.is_regular_file()) {
            continue;
        }
        taglib_android::testing::ParserFormat format;
        if (!formatForDirectory(entry.path().parent_path().filename().string(), &format)) {
            continue;
        }

        std::vector<uint8_t> bytes;
        if (!readFile(entry.path(), &bytes)) {
            std::cerr << "Unable to read fixture: " << entry.path() << '\n';
            return 1;
        }

        const std::string fixtureName = entry.path().filename().string();
        const bool expectsResourceLimit = fixtureName.find("resource-limit") != std::string::npos
                || fixtureName.find("container-limit") != std::string::npos;
        const unsigned int containerBudget = fixtureName.find("container-limit") != std::string::npos
                ? 4U : 16384U;
        std::string expectedResourceName;
        if (fixtureName == "id3-invalid-synchsafe-resource-limit.bin") {
            expectedResourceName = "maxSingleReadBytes";
        } else if (fixtureName == "compressed-frame-resource-limit.bin") {
            expectedResourceName = "maxCompressionRatio";
        } else if (fixtureName == "many-pages-resource-limit.bin") {
            expectedResourceName = "maxContainerItemsPerLevel";
        } else if (expectsResourceLimit) {
            expectedResourceName = "maxTotalContainerItems";
        }
        const auto result = taglib_android::testing::parseBytes(
                format, bytes.data(), bytes.size(), 8U * 1024U * 1024U,
                containerBudget, 64U);
        if (result.resourceLimitExceeded != expectsResourceLimit
                || (!expectedResourceName.empty()
                    && result.resourceLimitName != expectedResourceName)
                || (result.ioError && result.ioErrorNumber == 0)) {
            std::cerr << "Unexpected stream state for " << entry.path()
                      << " (ioError=" << result.ioError
                      << ", errno=" << result.ioErrorNumber
                      << ", resourceLimit=" << result.resourceLimitExceeded
                      << ", expectedResourceLimit=" << expectsResourceLimit
                      << ", resourceName=" << result.resourceLimitName
                      << ", containerItems=" << result.containerItems
                      << ", bytesRead=" << result.bytesRead
                      << ", readCalls=" << result.readCalls
                      << ", seekCalls=" << result.seekCalls << ")\n";
            return 1;
        }
        if (result.parserValid) {
            ++validParserCount;
        }
        if (fixtureName == "compressed-frame.bin" && result.decompressionOperations == 0U) {
            std::cerr << "Compressed ID3 seed did not reach the decompressor\n";
            return 1;
        }
        if (fixtureName == "compressed-frame-resource-limit.bin"
                && result.resourceLimitName != "maxCompressionRatio") {
            std::cerr << "Compressed ID3 limit was not classified as maxCompressionRatio\n";
            return 1;
        }
        const auto shortReadResult = taglib_android::testing::parseWithInjectedFault(
                format, bytes.data(), bytes.size(), 3U,
                std::numeric_limits<size_t>::max());
        const auto injectedFailureResult = taglib_android::testing::parseWithInjectedFault(
                format, bytes.data(), bytes.size(), 7U, 0U);
        if (bytes.size() > 0U && injectedFailureResult.readCalls > 0U
                && !injectedFailureResult.injectedErrorObserved) {
            std::cerr << "Injected stream failure was not observed for " << entry.path() << '\n';
            return 1;
        }
        (void) shortReadResult;
        if (result.ioError) {
            ++parserIoRejections;
        }
        ++fixtureCount;
    }

    if (fixtureCount < 20U) {
        std::cerr << "Adversarial corpus unexpectedly small: " << fixtureCount << '\n';
        return 1;
    }

    std::cout << "Processed " << fixtureCount
              << " deterministic fixtures; " << validParserCount
              << " were accepted by their format parser; "
              << parserIoRejections << " inputs produced classified stream rejections.\n";
    return 0;
}
