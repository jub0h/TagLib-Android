package io.github.jub0h.taglib.android.asf

/** One detached ASF attribute value, including its language and stream selectors. */
public data class AsfAttribute(
    val name: String,
    val value: AsfAttributeValue,
    val language: Int = 0,
    val stream: Int = 0
) {
    init {
        require(name.isNotEmpty()) { "ASF attribute names must not be empty." }
        require(language in 0..0xFFFF) {
            "ASF language selectors must be between 0 and 65535."
        }
        require(stream in 0..0xFFFF) {
            "ASF stream selectors must be between 0 and 65535."
        }
    }
}
