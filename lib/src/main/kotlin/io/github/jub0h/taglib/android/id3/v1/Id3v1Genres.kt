package io.github.jub0h.taglib.android.id3.v1

import io.github.jub0h.taglib.android.TagLibException
import io.github.jub0h.taglib.android.TagSession
import io.github.jub0h.taglib.android.internal.NativeSessionAdapter

/**
 * Read-only access to the canonical ID3v1 genre table shipped by TagLib 2.3.2.
 *
 * The list order is the numeric ID3v1 genre index. Lookup by name is
 * case-sensitive, matching TagLib's `ID3v1::genreIndex()` behavior. Raw genre
 * bytes outside the table remain available through [TagSession.id3v1GenreNumber].
 */
public object Id3v1Genres {

    /** Canonical genre names in their TagLib-defined numeric order. */
    @get:Throws(TagLibException::class)
    @get:JvmStatic
    public val all: List<String> by lazy(LazyThreadSafetyMode.SYNCHRONIZED) {
        NativeSessionAdapter.id3v1Genres()
    }

    /** Returns the canonical name for [index], or null when it is unknown. */
    @JvmStatic
    @Throws(TagLibException::class)
    public fun nameOf(index: Int): String? = all.getOrNull(index)

    /** Returns the canonical numeric index for [name], or null when unknown. */
    @JvmStatic
    @Throws(TagLibException::class)
    public fun indexOf(name: String): Int? = all.indexOf(name).takeIf { it >= 0 }
}
