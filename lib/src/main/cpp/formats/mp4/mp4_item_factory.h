#pragma once

#include <string>
#include <utility>

#include "mp4/mp4itemfactory.h"

namespace taglib_android::internal {

class Mp4ItemFactory final : public TagLib::MP4::ItemFactory {
public:
    static Mp4ItemFactory &instance();

    std::pair<TagLib::String, TagLib::MP4::Item> parseItem(
            const TagLib::MP4::Atom *atom,
            const TagLib::ByteVector &data
    ) const override;

    TagLib::ByteVector renderItem(
            const TagLib::String &itemName,
            const TagLib::MP4::Item &item
    ) const override;

    std::pair<TagLib::String, TagLib::StringList> itemToProperty(
            const TagLib::ByteVector &itemName,
            const TagLib::MP4::Item &item
    ) const override;

    std::string handlerName(const TagLib::String &key) const;

    static bool isOpaque(const TagLib::MP4::Item &item);
    static TagLib::MP4::Item makeOpaque(const TagLib::ByteVector &data);

private:
    Mp4ItemFactory() = default;
    ~Mp4ItemFactory() override = default;

    static constexpr int kOpaqueStemMarker = 254;
};

} // namespace taglib_android::internal
