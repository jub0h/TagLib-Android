package io.github.jub0h.taglib.android.ogg

/** Original bytes of one Ogg page, including its stored checksum. */
class OggPageData internal constructor(
    val info: OggPageInfo,
    data: ByteArray
) {
    private val content = data.copyOf()

    /** Returns a defensive copy of the original page bytes. */
    val data: ByteArray
        get() = content.copyOf()
}
