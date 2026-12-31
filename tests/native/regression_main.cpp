#include "parser_test_support.h"

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>

#include "content_publication_descriptor.h"
#include "binary_payload_budget.h"
#include "source_file_version.h"
#include "utf16_conversion.h"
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
    else if (directory == "ogg") *format = ParserFormat::OggVorbis;
    else if (directory == "ogg-flac") *format = ParserFormat::OggFlac;
    else if (directory == "ogg-opus") *format = ParserFormat::OggOpus;
    else if (directory == "ogg-speex") *format = ParserFormat::OggSpeex;
    else if (directory == "mp4") *format = ParserFormat::Mp4;
    else if (directory == "ape") *format = ParserFormat::Ape;
    else if (directory == "asf") *format = ParserFormat::Asf;
    else if (directory == "wav") *format = ParserFormat::Wav;
    else if (directory == "aiff") *format = ParserFormat::Aiff;
    else if (directory == "dsf") *format = ParserFormat::Dsf;
    else if (directory == "dsdiff") *format = ParserFormat::Dsdiff;
    else if (directory == "mpc") *format = ParserFormat::Mpc;
    else if (directory == "shorten") *format = ParserFormat::Shorten;
    else if (directory == "trueaudio") *format = ParserFormat::TrueAudio;
    else if (directory == "wavpack") *format = ParserFormat::WavPack;
    else if (directory == "matroska") *format = ParserFormat::Matroska;
    else if (directory == "mod") *format = ParserFormat::Mod;
    else if (directory == "it") *format = ParserFormat::It;
    else if (directory == "s3m") *format = ParserFormat::S3m;
    else if (directory == "xm") *format = ParserFormat::Xm;
    else return false;
    return true;
}

bool writeAll(int descriptor, const char *bytes, size_t length) {
    size_t offset = 0;
    while (offset < length) {
        const ssize_t count = ::write(descriptor, bytes + offset, length - offset);
        if (count > 0) {
            offset += static_cast<size_t>(count);
            continue;
        }
        if (count < 0 && errno == EINTR) {
            continue;
        }
        return false;
    }
    return true;
}

bool runSourceFileVersionRegression() {
    char path[] = "/tmp/taglib-android-source-version-XXXXXX";
    const int descriptor = ::mkstemp(path);
    if (descriptor < 0) {
        std::cerr << "Unable to create the source-version regression file\n";
        return false;
    }
    (void) ::unlink(path);

    bool success = false;
    const char original[] = "original";
    const char replacement[] = "revised!";
    struct stat initialStatus {};
    if (!writeAll(descriptor, original, sizeof(original) - 1U)
            || ::fstat(descriptor, &initialStatus) != 0) {
        std::cerr << "Unable to initialize the source-version regression file\n";
        (void) ::close(descriptor);
        return false;
    }

    const auto snapshot = taglib_android::internal::sourceFileVersionFromStat(initialStatus);
    if (!taglib_android::internal::matchesSourceFileVersion(initialStatus, snapshot)) {
        std::cerr << "A source-version snapshot did not match its original stat\n";
        (void) ::close(descriptor);
        return false;
    }

    auto modificationNanosecondMismatch = snapshot;
    modificationNanosecondMismatch.modificationNanoseconds =
            (modificationNanosecondMismatch.modificationNanoseconds + 1) % 1000000000LL;
    if (taglib_android::internal::matchesSourceFileVersion(
                initialStatus, modificationNanosecondMismatch)) {
        std::cerr << "Source-version comparison ignored modification nanoseconds\n";
        (void) ::close(descriptor);
        return false;
    }

    auto changeNanosecondMismatch = snapshot;
    changeNanosecondMismatch.changeNanoseconds =
            (changeNanosecondMismatch.changeNanoseconds + 1) % 1000000000LL;
    if (taglib_android::internal::matchesSourceFileVersion(
                initialStatus, changeNanosecondMismatch)) {
        std::cerr << "Source-version comparison ignored change-time nanoseconds\n";
        (void) ::close(descriptor);
        return false;
    }

    if (::pwrite(descriptor, replacement, sizeof(replacement) - 1U, 0) !=
            static_cast<ssize_t>(sizeof(replacement) - 1U)) {
        std::cerr << "Unable to mutate the source-version regression file in place\n";
        (void) ::close(descriptor);
        return false;
    }

    struct timespec times[2] {};
    times[0].tv_nsec = UTIME_OMIT;
    times[1].tv_sec = initialStatus.st_mtim.tv_sec + 60;
    times[1].tv_nsec = initialStatus.st_mtim.tv_nsec;
    if (::futimens(descriptor, times) != 0) {
        std::cerr << "Unable to set deterministic source-version regression timestamps\n";
        (void) ::close(descriptor);
        return false;
    }

    struct stat changedStatus {};
    success = ::fstat(descriptor, &changedStatus) == 0
            && changedStatus.st_size == initialStatus.st_size
            && !taglib_android::internal::matchesSourceFileVersion(changedStatus, snapshot);
    (void) ::close(descriptor);
    if (!success) {
        std::cerr << "A same-size in-place source mutation was not detected\n";
    }
    return success;
}

int gInjectedTruncateAttempts = 0;

int failContentTruncateForRegression(int, off_t) {
    ++gInjectedTruncateAttempts;
    errno = gInjectedTruncateAttempts == 1 ? EINTR : EIO;
    return -1;
}

bool runContentTruncateFailureRegression() {
    gInjectedTruncateAttempts = 0;
    bool destinationMayBeModified = false;
    errno = 0;
    const int result = taglib_android::internal::truncateContentDestination(
            -1,
            0,
            destinationMayBeModified,
            failContentTruncateForRegression);
    if (result == 0 || errno != EIO || gInjectedTruncateAttempts != 2
            || !destinationMayBeModified) {
        std::cerr << "A failed content-destination truncate was not classified conservatively\n";
        return false;
    }
    return true;
}

bool runContentDestinationIdentityRegression() {
    struct stat expectedStatus {};
    expectedStatus.st_dev = static_cast<dev_t>(7);
    expectedStatus.st_ino = static_cast<ino_t>(41);

    struct stat currentStatus = expectedStatus;
    if (taglib_android::internal::classifyContentDestinationIdentity(
                currentStatus, expectedStatus)
            != taglib_android::internal::ContentDestinationIdentity::Stable) {
        std::cerr << "A matching nonzero provider identity was not classified as stable\n";
        return false;
    }

    currentStatus.st_ino++;
    if (taglib_android::internal::classifyContentDestinationIdentity(
                currentStatus, expectedStatus)
            != taglib_android::internal::ContentDestinationIdentity::Unstable) {
        std::cerr << "A changed provider inode was not classified as unstable\n";
        return false;
    }

    currentStatus = expectedStatus;
    currentStatus.st_dev++;
    if (taglib_android::internal::classifyContentDestinationIdentity(
                currentStatus, expectedStatus)
            != taglib_android::internal::ContentDestinationIdentity::Unstable) {
        std::cerr << "A changed provider device was not classified as unstable\n";
        return false;
    }

    currentStatus = expectedStatus;
    currentStatus.st_ino = 0;
    struct stat zeroInodeExpected = currentStatus;
    if (taglib_android::internal::classifyContentDestinationIdentity(
                currentStatus, zeroInodeExpected)
            != taglib_android::internal::ContentDestinationIdentity::Unstable) {
        std::cerr << "A zero provider inode was incorrectly treated as stable identity\n";
        return false;
    }
    return true;
}

bool runContentDestinationPreflightRegression() {
    struct stat stableBefore {};
    stableBefore.st_dev = static_cast<dev_t>(11);
    stableBefore.st_ino = static_cast<ino_t>(23);
    stableBefore.st_size = 64;
    struct stat stableAfter = stableBefore;
    stableAfter.st_ctim.tv_nsec = 1;
    if (!taglib_android::internal::contentDescriptorUnchangedForPreflight(
                stableBefore, stableBefore)
            || taglib_android::internal::contentDescriptorUnchangedForPreflight(
                stableBefore, stableAfter)) {
        std::cerr << "Stable provider preflight did not compare version timestamps\n";
        return false;
    }

    struct stat unstableAfter = stableBefore;
    unstableAfter.st_ino++;
    unstableAfter.st_ctim.tv_nsec = 1;
    if (!taglib_android::internal::contentDescriptorUnchangedForPreflight(
                stableBefore, unstableAfter)) {
        std::cerr << "Unstable provider preflight did not retain the size-only fallback\n";
        return false;
    }
    unstableAfter.st_size++;
    if (taglib_android::internal::contentDescriptorUnchangedForPreflight(
                stableBefore, unstableAfter)) {
        std::cerr << "Provider preflight ignored a destination size change\n";
        return false;
    }

    char path[] = "/tmp/taglib-android-content-preflight-XXXXXX";
    const int descriptor = ::mkstemp(path);
    if (descriptor < 0) {
        std::cerr << "Unable to create the content-preflight regression file\n";
        return false;
    }

    const char original[] = "provider-content";
    struct stat beforePreflight {};
    if (!writeAll(descriptor, original, sizeof(original) - 1U)
            || ::fstat(descriptor, &beforePreflight) != 0
            || ::lseek(descriptor, 5, SEEK_SET) != 5) {
        std::cerr << "Unable to initialize the content-preflight regression file\n";
        (void) ::close(descriptor);
        (void) ::unlink(path);
        return false;
    }

    const auto valid = taglib_android::internal::preflightContentDestination(descriptor);
    off_t currentOffset = ::lseek(descriptor, 0, SEEK_CUR);
    struct stat afterPreflight {};
    const bool metadataUnchanged = ::fstat(descriptor, &afterPreflight) == 0
            && taglib_android::internal::contentDescriptorUnchangedForPreflight(
                    beforePreflight, afterPreflight);
    char actual[sizeof(original)]{};
    const bool unchanged = ::pread(descriptor, actual, sizeof(original) - 1U, 0)
                    == static_cast<ssize_t>(sizeof(original) - 1U)
            && std::memcmp(actual, original, sizeof(original) - 1U) == 0;
    if (valid.error != taglib_android::internal::ContentDestinationPreflightError::None
            || valid.status.st_size != static_cast<off_t>(sizeof(original) - 1U)
            || currentOffset != 0 || !unchanged || !metadataUnchanged) {
        std::cerr << "A valid content destination did not pass non-mutating preflight\n";
        (void) ::close(descriptor);
        (void) ::unlink(path);
        return false;
    }

    const int originalFlags = ::fcntl(descriptor, F_GETFL);
    if (originalFlags < 0 || ::fcntl(descriptor, F_SETFL, originalFlags | O_APPEND) != 0) {
        std::cerr << "Unable to enable O_APPEND for content-preflight regression\n";
        (void) ::close(descriptor);
        (void) ::unlink(path);
        return false;
    }
    const auto append = taglib_android::internal::preflightContentDestination(descriptor);
    (void) ::fcntl(descriptor, F_SETFL, originalFlags);
    const int readOnlyDescriptor = ::open(path, O_RDONLY | O_CLOEXEC);
    if (readOnlyDescriptor < 0) {
        std::cerr << "Unable to open read-only content-preflight descriptor\n";
        (void) ::close(descriptor);
        (void) ::unlink(path);
        return false;
    }
    const auto readOnly = taglib_android::internal::preflightContentDestination(readOnlyDescriptor);
    (void) ::close(readOnlyDescriptor);

    int pipeDescriptors[2] = {-1, -1};
    if (::pipe(pipeDescriptors) != 0) {
        std::cerr << "Unable to create non-seekable content-preflight descriptor\n";
        (void) ::close(descriptor);
        (void) ::unlink(path);
        return false;
    }
    const auto nonRegular = taglib_android::internal::preflightContentDestination(pipeDescriptors[0]);
    (void) ::close(pipeDescriptors[0]);
    (void) ::close(pipeDescriptors[1]);

    const bool finalUnchanged = ::pread(descriptor, actual, sizeof(original) - 1U, 0)
                    == static_cast<ssize_t>(sizeof(original) - 1U)
            && std::memcmp(actual, original, sizeof(original) - 1U) == 0;
    (void) ::close(descriptor);
    (void) ::unlink(path);

    if (append.error != taglib_android::internal::ContentDestinationPreflightError::AppendOnly
            || readOnly.error != taglib_android::internal::ContentDestinationPreflightError::ReadOnly
            || nonRegular.error != taglib_android::internal::ContentDestinationPreflightError::NotRegular
            || !finalUnchanged) {
        std::cerr << "Content descriptor preflight accepted an unsafe descriptor or modified bytes\n";
        return false;
    }
    return true;
}

bool runBinaryPayloadBudgetRegression() {
    using taglib_android::internal::BinaryPayloadBudget;
    using taglib_android::internal::BinaryPayloadBudgetError;

    BinaryPayloadBudget exactBudget(7U);
    uint64_t requestedTotal = 0U;
    if (exactBudget.reserve(3U, 3U, &requestedTotal) != BinaryPayloadBudgetError::None
            || requestedTotal != 3U
            || exactBudget.reserve(4U, 4U, &requestedTotal) != BinaryPayloadBudgetError::None
            || requestedTotal != 7U
            || exactBudget.usedBytes() != 7U) {
        std::cerr << "JNI payload budget rejected an exact aggregate boundary\n";
        return false;
    }
    if (exactBudget.reserve(1U, 7U, &requestedTotal)
                    != BinaryPayloadBudgetError::AggregateExceeded
            || requestedTotal != 8U || exactBudget.usedBytes() != 7U) {
        std::cerr << "JNI payload budget did not reject an aggregate overflow\n";
        return false;
    }

    BinaryPayloadBudget individualBudget(10U);
    if (individualBudget.reserve(5U, 4U, &requestedTotal)
                    != BinaryPayloadBudgetError::SinglePayloadExceeded
            || individualBudget.usedBytes() != 0U) {
        std::cerr << "JNI payload budget did not reject an oversized individual payload\n";
        return false;
    }
    if (individualBudget.reserve(0U, 4U, &requestedTotal)
                    != BinaryPayloadBudgetError::None
            || individualBudget.usedBytes() != 0U) {
        std::cerr << "JNI payload budget mishandled an empty payload\n";
        return false;
    }
    return true;
}

bool runContentAppendDescriptorRegression() {
    char path[] = "/tmp/taglib-android-content-append-XXXXXX";
    const int descriptor = ::mkstemp(path);
    if (descriptor < 0) {
        std::cerr << "Unable to create the content-descriptor regression file\n";
        return false;
    }
    (void) ::unlink(path);

    const char original[] = "provider-data";
    if (!writeAll(descriptor, original, sizeof(original) - 1U)) {
        std::cerr << "Unable to initialize the content-descriptor regression file\n";
        (void) ::close(descriptor);
        return false;
    }
    const int originalFlags = ::fcntl(descriptor, F_GETFL);
    if (originalFlags < 0 || ::fcntl(descriptor, F_SETFL, originalFlags | O_APPEND) != 0) {
        std::cerr << "Unable to enable O_APPEND for the regression descriptor\n";
        (void) ::close(descriptor);
        return false;
    }

    const auto access = taglib_android::internal::inspectContentDestinationDescriptor(descriptor);
    struct stat status {};
    char actual[sizeof(original)]{};
    const bool unchanged = ::fstat(descriptor, &status) == 0
            && status.st_size == static_cast<off_t>(sizeof(original) - 1U)
            && ::pread(descriptor, actual, sizeof(original) - 1U, 0)
                    == static_cast<ssize_t>(sizeof(original) - 1U)
            && std::memcmp(actual, original, sizeof(original) - 1U) == 0;
    (void) ::close(descriptor);

    if (access.error != taglib_android::internal::ContentDescriptorAccessError::AppendOnly
            || !unchanged) {
        std::cerr << "O_APPEND was not rejected by the non-mutating publication preflight\n";
        return false;
    }
    return true;
}

bool runUtf16Utf8BudgetRegression() {
    using taglib_android::internal::Utf16ToUtf8Status;
    using taglib_android::internal::utf16ToUtf8Bounded;

    std::string output;
    uint64_t observedBytes = 0U;

    const char16_t ascii[] = {u'A', u'B'};
    if (utf16ToUtf8Bounded(ascii, 2U, 2U, &output, &observedBytes)
                    != Utf16ToUtf8Status::Success
            || output != "AB" || observedBytes != 2U) {
        std::cerr << "UTF-16 to UTF-8 conversion rejected an exact ASCII byte budget\n";
        return false;
    }

    output = "stale";
    observedBytes = 0U;
    if (utf16ToUtf8Bounded(ascii, 2U, 1U, &output, &observedBytes)
                    != Utf16ToUtf8Status::ExceedsLimit
            || !output.empty() || observedBytes != 2U) {
        std::cerr << "UTF-16 to UTF-8 conversion did not enforce the ASCII byte budget\n";
        return false;
    }

    const char16_t twoByteCharacter[] = {u'\u00E9'};
    if (utf16ToUtf8Bounded(twoByteCharacter, 1U, 1U, &output, &observedBytes)
                    != Utf16ToUtf8Status::ExceedsLimit
            || !output.empty() || observedBytes != 2U
            || utf16ToUtf8Bounded(twoByteCharacter, 1U, 2U, &output, &observedBytes)
                    != Utf16ToUtf8Status::Success
            || output != std::string("\xC3\xA9", 2U) || observedBytes != 2U) {
        std::cerr << "UTF-16 to UTF-8 conversion miscounted a two-byte character\n";
        return false;
    }

    const char16_t threeByteCharacter[] = {u'\u20AC'};
    if (utf16ToUtf8Bounded(threeByteCharacter, 1U, 2U, &output, &observedBytes)
                    != Utf16ToUtf8Status::ExceedsLimit
            || !output.empty() || observedBytes != 3U
            || utf16ToUtf8Bounded(threeByteCharacter, 1U, 3U, &output, &observedBytes)
                    != Utf16ToUtf8Status::Success
            || output != std::string("\xE2\x82\xAC", 3U) || observedBytes != 3U) {
        std::cerr << "UTF-16 to UTF-8 conversion miscounted a three-byte character\n";
        return false;
    }

    const char16_t supplementaryCharacter[] = {
            static_cast<char16_t>(0xD83DU), static_cast<char16_t>(0xDE00U)};
    if (utf16ToUtf8Bounded(supplementaryCharacter, 2U, 3U, &output, &observedBytes)
                    != Utf16ToUtf8Status::ExceedsLimit
            || !output.empty() || observedBytes != 4U
            || utf16ToUtf8Bounded(supplementaryCharacter, 2U, 4U, &output, &observedBytes)
                    != Utf16ToUtf8Status::Success
            || output != std::string("\xF0\x9F\x98\x80", 4U) || observedBytes != 4U) {
        std::cerr << "UTF-16 to UTF-8 conversion miscounted a surrogate pair\n";
        return false;
    }

    const char16_t mixedCharacters[] = {u'A', u'\u20AC'};
    if (utf16ToUtf8Bounded(mixedCharacters, 2U, 3U, &output, &observedBytes)
                    != Utf16ToUtf8Status::ExceedsLimit
            || !output.empty() || observedBytes != 4U) {
        std::cerr << "UTF-16 to UTF-8 conversion did not accumulate encoded bytes\n";
        return false;
    }

    const char16_t embeddedNul[] = {u'A', u'\0'};
    const char16_t unpairedHighSurrogate[] = {static_cast<char16_t>(0xD800U)};
    const char16_t unpairedLowSurrogate[] = {static_cast<char16_t>(0xDC00U)};
    if (utf16ToUtf8Bounded(embeddedNul, 2U, 8U, &output, &observedBytes)
                    != Utf16ToUtf8Status::InvalidUnicode
            || !output.empty()
            || utf16ToUtf8Bounded(unpairedHighSurrogate, 1U, 8U, &output, &observedBytes)
                    != Utf16ToUtf8Status::InvalidUnicode
            || !output.empty()
            || utf16ToUtf8Bounded(unpairedLowSurrogate, 1U, 8U, &output, &observedBytes)
                    != Utf16ToUtf8Status::InvalidUnicode
            || !output.empty()) {
        std::cerr << "UTF-16 to UTF-8 conversion accepted NUL or malformed surrogate data\n";
        return false;
    }

    if (utf16ToUtf8Bounded(static_cast<const char16_t *>(nullptr), 0U, 0U,
                    &output, &observedBytes) != Utf16ToUtf8Status::Success
            || !output.empty() || observedBytes != 0U) {
        std::cerr << "UTF-16 to UTF-8 conversion mishandled an empty zero-budget string\n";
        return false;
    }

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

    if (!runSourceFileVersionRegression()) {
        std::cerr << "Working-copy source-version handshake regression failed\n";
        return 1;
    }

    if (!runContentDestinationIdentityRegression()) {
        std::cerr << "Content publication provider-identity regression failed\n";
        return 1;
    }

    if (!runContentDestinationPreflightRegression()) {
        std::cerr << "Content destination non-mutating preflight regression failed\n";
        return 1;
    }

    if (!runBinaryPayloadBudgetRegression()) {
        std::cerr << "JNI binary payload budget regression failed\n";
        return 1;
    }

    if (!runContentAppendDescriptorRegression()) {
        std::cerr << "Content publication O_APPEND regression failed\n";
        return 1;
    }

    if (!runContentTruncateFailureRegression()) {
        std::cerr << "Content publication truncate-failure regression failed\n";
        return 1;
    }

    if (!runUtf16Utf8BudgetRegression()) {
        std::cerr << "JNI UTF-8 text-field budget regression failed\n";
        return 1;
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
    size_t parserExceptions = 0;
    size_t truncatedInputs = 0;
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
        const bool perLevelLimitFixture = fixtureName == "many-pages-resource-limit.bin"
                || fixtureName == "many-atoms-per-level-resource-limit.bin";
        const bool depthLimitFixture = fixtureName == "nested-depth-resource-limit.bin";
        const unsigned int containerBudget = (fixtureName.find("container-limit") != std::string::npos
                || fixtureName == "many-frames-resource-limit.bin"
                || fixtureName == "many-metadata-blocks-resource-limit.bin"
                || fixtureName == "many-items-resource-limit.bin"
                || fixtureName == "many-chunks-resource-limit.bin"
                || fixtureName == "declared-object-count-resource-limit.bin") ? 4U : 16384U;
        const unsigned int maxContainerDepth = depthLimitFixture ? 8U : 32U;
        const unsigned int maxContainerItemsPerLevel = perLevelLimitFixture ? 4U : 4096U;
        std::string expectedResourceName;
        if (fixtureName == "id3-max-declared-size-resource-limit.bin") {
            expectedResourceName = "maxSingleReadBytes";
        } else if (fixtureName == "compressed-frame-resource-limit.bin") {
            expectedResourceName = "maxCompressionRatio";
        } else if (fixtureName == "many-pages-resource-limit.bin"
                || fixtureName == "many-atoms-per-level-resource-limit.bin") {
            expectedResourceName = "maxContainerItemsPerLevel";
        } else if (fixtureName == "nested-depth-resource-limit.bin") {
            expectedResourceName = "maxContainerDepth";
        } else if (fixtureName == "compressed-frame-expanded-size-resource-limit.bin") {
            expectedResourceName = "maxExpandedBytesPerFrame";
        } else if (fixtureName == "picture-large-declared-resource-limit.bin"
                || fixtureName == "max-length-block-resource-limit.bin") {
            expectedResourceName = "maxSingleReadBytes";
        } else if (fixtureName == "declared-object-count-resource-limit.bin") {
            expectedResourceName = "maxTotalContainerItems";
        } else if (expectsResourceLimit) {
            expectedResourceName = "maxTotalContainerItems";
        }
        const auto result = taglib_android::testing::parseBytes(
                format, bytes.data(), bytes.size(), 8U * 1024U * 1024U,
                containerBudget, 64U, maxContainerDepth, maxContainerItemsPerLevel);
        if (result.resourceLimitExceeded != expectsResourceLimit
                || (!expectedResourceName.empty()
                    && result.resourceLimitName != expectedResourceName)
                || (result.ioError && result.ioErrorNumber == 0)
                || result.bytesRead > 8U * 1024U * 1024U
                || result.readCalls > 100000U
                || result.seekCalls > 100000U
                || result.containerItems > containerBudget + 1U
                || result.maxContainerDepth > maxContainerDepth + 1U) {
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
        if (format == taglib_android::testing::ParserFormat::Flac
                && fixtureName == "minimal-streaminfo.bin"
                && (bytes.size() >= 128U || !result.parserValid || result.ioError)) {
            std::cerr << "Short FLAC stream was not parsed cleanly without an invalid ID3v1 seek"
                      << " (size=" << bytes.size()
                      << ", parserValid=" << result.parserValid
                      << ", ioError=" << result.ioError
                      << ", errno=" << result.ioErrorNumber << ")\n";
            return 1;
        }
        if (result.parserValid) {
            ++validParserCount;
        }
        if (result.parserException) {
            ++parserExceptions;
        }
        if (fixtureName.find("truncated-prefix-") == 0) {
            ++truncatedInputs;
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
        if (!expectsResourceLimit) {
            const auto shortReadResult = taglib_android::testing::parseWithInjectedFault(
                    format, bytes.data(), bytes.size(), 3U,
                    std::numeric_limits<size_t>::max());
            const auto injectedFailureResult = taglib_android::testing::parseWithInjectedFault(
                    format, bytes.data(), bytes.size(), 7U, 0U);
            if (bytes.size() > 0U && injectedFailureResult.inRangeReadCalls > 0U
                    && !injectedFailureResult.injectedErrorObserved) {
                std::cerr << "Injected stream failure was not observed for " << entry.path() << '\n';
                return 1;
            }
            (void) shortReadResult;
        }
        if (result.ioError) {
            ++parserIoRejections;
        }
        ++fixtureCount;
    }

    if (fixtureCount < 150U || truncatedInputs < 100U) {
        std::cerr << "Adversarial corpus unexpectedly small: " << fixtureCount
                  << " fixtures and " << truncatedInputs << " truncation probes\n";
        return 1;
    }

    std::cout << "Processed " << fixtureCount
              << " deterministic fixtures, including " << truncatedInputs
              << " boundary truncations; " << validParserCount
              << " were accepted by their format parser; "
              << parserIoRejections << " inputs produced classified stream rejections; "
              << parserExceptions << " parser exceptions were caught as controlled rejections.\n";
    return 0;
}
