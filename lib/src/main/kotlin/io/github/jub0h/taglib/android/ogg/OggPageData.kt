package io.github.jub0h.taglib.android.ogg

/** Original bytes of one Ogg page, including its stored checksum. */
public class OggPageData internal constructor(
    public val info: OggPageInfo,
    data: ByteArray
) {
    private val content = data.copyOf()

    /** Returns a defensive copy of the original page bytes. */
    public val data: ByteArray
        get() = content.copyOf()
}
