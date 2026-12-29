package io.github.jub0h.taglib.android.publication

import java.util.Collections
import java.util.LinkedHashMap

/**
 * Immutable result of applying common textual metadata properties.
 *
 * TagLib may be unable to apply some properties for a particular format.
 * Those values are returned in [unhandledProperties] so callers can decide
 * whether to accept a partial result or take another action.
 *
 * The supplied collections are defensively copied. The map and its nested
 * lists are exposed as unmodifiable collections.
 *
 * @property unhandledProperties Properties that the format could not apply.
 * @property removedUnsupportedProperties Unsupported metadata entries
 * explicitly removed as part of the operation, when applicable.
 */
public class TagWriteResult(
    unhandledProperties: Map<String, List<String>>,
    removedUnsupportedProperties: List<String>
) {

    /**
     * Properties that the format could not apply.
     */
    public val unhandledProperties: Map<String, List<String>> =
        immutableProperties(unhandledProperties)

    /**
     * Unsupported metadata entries explicitly removed as part of the operation.
     */
    public val removedUnsupportedProperties: List<String> =
        Collections.unmodifiableList(
            ArrayList(removedUnsupportedProperties)
        )

    /**
     * Indicates whether every supplied common property was handled.
     *
     * This does not indicate whether the modified audio file has been saved
     * or published to its destination.
     */
    public val isComplete: Boolean
        get() = unhandledProperties.isEmpty()

    private companion object {

        public fun immutableProperties(
            source: Map<String, List<String>>
        ): Map<String, List<String>> {
            val copy = LinkedHashMap<String, List<String>>(source.size)

            source.forEach { (key, values) ->
                copy[key] = Collections.unmodifiableList(
                    ArrayList(values)
                )
            }

            return Collections.unmodifiableMap(copy)
        }
    }
}