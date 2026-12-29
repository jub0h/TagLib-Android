package io.github.jub0h.taglib.android.toolkit

/**
 * Immutable TagLib-style version number with three unsigned 8-bit components.
 *
 * The packed representation matches TagLib's `(major << 16) | (minor << 8) | patch`
 * encoding. Components outside the native 0..255 range are rejected instead of
 * being silently truncated.
 */
public data class VersionNumber(
    val major: Int,
    val minor: Int,
    val patch: Int = 0
) : Comparable<VersionNumber> {

    init {
        require(major in COMPONENT_RANGE) { "The major version must be between 0 and 255." }
        require(minor in COMPONENT_RANGE) { "The minor version must be between 0 and 255." }
        require(patch in COMPONENT_RANGE) { "The patch version must be between 0 and 255." }
    }

    /** Returns the packed, non-negative 24-bit TagLib representation. */
    public val combinedVersion: Int
        get() = (major shl 16) or (minor shl 8) or patch

    override fun compareTo(other: VersionNumber): Int =
        combinedVersion.compareTo(other.combinedVersion)

    override fun toString(): String = "$major.$minor.$patch"

    internal companion object {
        private val COMPONENT_RANGE = 0..0xFF

        internal fun fromCombinedVersion(value: Int): VersionNumber {
            require(value in 0..MAX_COMBINED_VERSION) {
                "The combined version must be a non-negative 24-bit value."
            }
            return VersionNumber(
                major = (value ushr 16) and 0xFF,
                minor = (value ushr 8) and 0xFF,
                patch = value and 0xFF
            )
        }

        private const val MAX_COMBINED_VERSION = 0x00FF_FFFF
    }
}
