package io.github.jub0h.taglib.android.core

import java.util.Collections
import java.util.LinkedHashMap

/**
 * Detached metadata snapshot for one concrete tag family.
 *
 * The snapshot never merges values from another family. [presentInSource]
 * records whether the family was present when the native session was opened.
 */
class AudioTagSnapshot internal constructor(
    val type: AudioTagType,
    properties: Map<String, List<String>>,
    unsupportedData: List<String>,
    complexPropertyKeys: List<String>,
    val presentInSource: Boolean
) {
    val properties: Map<String, List<String>> = Collections.unmodifiableMap(
        LinkedHashMap<String, List<String>>(properties.size).apply {
            properties.forEach { (key, values) ->
                put(key, Collections.unmodifiableList(ArrayList(values)))
            }
        }
    )

    val unsupportedData: List<String> =
        Collections.unmodifiableList(ArrayList(unsupportedData))

    val complexPropertyKeys: List<String> =
        Collections.unmodifiableList(ArrayList(complexPropertyKeys))
}
