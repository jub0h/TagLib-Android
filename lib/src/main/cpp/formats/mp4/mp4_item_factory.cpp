#include "formats/mp4/mp4_item_factory.h"

#include <string>

#include "mp4/mp4atom.h"

namespace taglib_android::internal {

Mp4ItemFactory &Mp4ItemFactory::instance() {
    static Mp4ItemFactory factory;
    return factory;
}

bool Mp4ItemFactory::isOpaque(const TagLib::MP4::Item &item) {
    // STEM uses its dedicated payload representation and does not serialize
    // AtomDataType. Reserve one valid value only on this internal STEM variant.
    return item.isValid()
            && item.type() == TagLib::MP4::Item::Type::Stem
            && static_cast<int>(item.atomDataType()) == kOpaqueStemMarker;
}

TagLib::MP4::Item Mp4ItemFactory::makeOpaque(const TagLib::ByteVector &data) {
    TagLib::MP4::Item item{TagLib::MP4::Stem(data)};
    item.setAtomDataType(static_cast<TagLib::MP4::AtomDataType>(kOpaqueStemMarker));
    return item;
}

std::pair<TagLib::String, TagLib::MP4::Item> Mp4ItemFactory::parseItem(
        const TagLib::MP4::Atom *atom,
        const TagLib::ByteVector &data
) const {
    const TagLib::ByteVector atomName = atom->name();
    const bool explicitlyRecognized = nameHandlerMap().contains(atomName)
            || namePropertyMap().contains(atomName);
    if (atomName.size() == 4U && !explicitlyRecognized) {
        return {TagLib::String(atomName, TagLib::String::Latin1), makeOpaque(data)};
    }

    auto parsed = TagLib::MP4::ItemFactory::parseItem(atom, data);
    if (parsed.second.isValid()) {
        if (atomName != "----") {
            return parsed;
        }
        const TagLib::StringList parts = TagLib::StringList::split(parsed.first, ":");
        if (parts.size() == 3U && !parts[1].isEmpty() && !parts[2].isEmpty()) {
            return parsed;
        }
    }

    TagLib::String key(atom->name(), TagLib::String::Latin1);
    if (atom->name() == "----") {
        // TagLib's free-form renderer requires exactly three colon-separated
        // key components. Preserve the original payload opaquely when a
        // parsed mean or name cannot be represented by that key convention.
        key = "----:taglib-android:opaque-";
        key += std::to_string(static_cast<unsigned long long>(atom->offset()));
    }

    return {key, makeOpaque(data)};
}

TagLib::ByteVector Mp4ItemFactory::renderItem(
        const TagLib::String &itemName,
        const TagLib::MP4::Item &item
) const {
    if (isOpaque(item)) {
        const TagLib::ByteVector name = itemName.startsWith("----:")
                ? TagLib::ByteVector("----")
                : itemName.data(TagLib::String::Latin1);
        return renderAtom(name, item.toStem().data());
    }
    return TagLib::MP4::ItemFactory::renderItem(itemName, item);
}

std::pair<TagLib::String, TagLib::StringList> Mp4ItemFactory::itemToProperty(
        const TagLib::ByteVector &itemName,
        const TagLib::MP4::Item &item
) const {
    // An opaque fallback may occupy a key that normally maps to a typed
    // PropertyMap value. Keep it as unsupported data instead of asking the
    // upstream handler to read the wrong MP4::Item variant.
    if (isOpaque(item)) {
        return {};
    }
    return TagLib::MP4::ItemFactory::itemToProperty(itemName, item);
}

std::string Mp4ItemFactory::handlerName(const TagLib::String &key) const {
    using Handler = ItemHandlerType;
    if (key.startsWith("----:taglib-android:opaque-")) {
        return "UNKNOWN";
    }
    if (key.startsWith("----:")) {
        return "FREE_FORM";
    }

    const TagLib::ByteVector name = key.data(TagLib::String::Latin1);
    if (!nameHandlerMap().contains(name) && !namePropertyMap().contains(name)) {
        return "UNKNOWN";
    }
    switch (handlerTypeForName(name)) {
        case Handler::Unknown: return "UNKNOWN";
        case Handler::FreeForm: return "FREE_FORM";
        case Handler::IntPair: return "INT_PAIR";
        case Handler::IntPairNoTrailing: return "INT_PAIR_NO_TRAILING";
        case Handler::Bool: return "BOOL";
        case Handler::Int: return "INT";
        case Handler::TextOrInt: return "TEXT_OR_INT";
        case Handler::UInt: return "UINT";
        case Handler::LongLong: return "LONG_LONG";
        case Handler::Byte: return "BYTE";
        case Handler::Gnre: return "GNRE";
        case Handler::Covr: return "COVER_ART";
        case Handler::Stem: return "STEM";
        case Handler::TextImplicit: return "TEXT_IMPLICIT";
        case Handler::Text: return "TEXT";
    }
    return "UNKNOWN";
}

} // namespace taglib_android::internal
