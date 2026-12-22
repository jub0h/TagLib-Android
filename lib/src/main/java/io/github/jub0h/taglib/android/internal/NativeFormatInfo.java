package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/**
 * Immutable Java transport snapshot for detected format information.
 *
 * Format and session capability names must match the corresponding public
 * Kotlin enum entry names. MIME type may be null when it is unknown.
 */
final class NativeFormatInfo {

    final String formatName;
    final String mimeType;
    final String[] formatCapabilityNames;
    final String[] sessionCapabilityNames;
    final String[] presentTagTypeNames;
    final String[] availableTagTypeNames;
    final String[] strippableTagTypeNames;

    NativeFormatInfo(
            String formatName,
            String mimeType,
            String[] formatCapabilityNames,
            String[] sessionCapabilityNames,
            String[] presentTagTypeNames,
            String[] availableTagTypeNames,
            String[] strippableTagTypeNames
    ) {
        this.formatName = Objects.requireNonNull(formatName, "formatName");
        this.mimeType = mimeType;
        this.formatCapabilityNames = copyStrings(
                formatCapabilityNames,
                "formatCapabilityNames"
        );
        this.sessionCapabilityNames = copyStrings(
                sessionCapabilityNames,
                "sessionCapabilityNames"
        );
        this.presentTagTypeNames = copyStrings(
                presentTagTypeNames,
                "presentTagTypeNames"
        );
        this.availableTagTypeNames = copyStrings(
                availableTagTypeNames,
                "availableTagTypeNames"
        );
        this.strippableTagTypeNames = copyStrings(
                strippableTagTypeNames,
                "strippableTagTypeNames"
        );
    }

    private static String[] copyStrings(String[] source, String name) {
        Objects.requireNonNull(source, name);

        String[] copy = source.clone();
        for (String value : copy) {
            Objects.requireNonNull(value, name + " element");
        }
        return copy;
    }
}
