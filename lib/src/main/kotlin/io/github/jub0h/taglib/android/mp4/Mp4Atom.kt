package io.github.jub0h.taglib.android.mp4

import java.util.Collections

/**
 * Describes one atom in a detached MP4 structure snapshot.
 *
 * Paths contain zero-based child indexes from the file root. The first path
 * element identifies a top-level atom; later elements identify children in
 * their respective parent containers. Offsets are valid only for the snapshot
 * from which this value was obtained and are invalidated by Working Copy
 * mutations.
 */
public class Mp4Atom internal constructor(
    path: List<Int>,
    public val type: String,
    public val offsetBytes: Long,
    public val sizeBytes: Long,
    public val headerSizeBytes: Int,
    public val payloadSizeBytes: Long,
    public val depth: Int,
    public val isContainer: Boolean,
    public val usesExtendedSize: Boolean,
    public val userTypeHex: String?,
    internal val snapshotGeneration: Long,
    internal val snapshotIndex: Int,
    internal val snapshotOwner: Any
) {
    /** Zero-based child indexes from the file root. */
    public val path: List<Int> = Collections.unmodifiableList(path.toList())

    /** Parent path, or null when this atom is at the file root. */
    public val parentPath: List<Int>? = this.path.dropLast(1)
        .takeIf { it.isNotEmpty() }

    init {
        require(this.path.isNotEmpty()) { "An MP4 atom path must not be empty." }
        require(this.path.all { it >= 0 }) { "MP4 atom path indexes must not be negative." }
        require(depth == this.path.size - 1) { "MP4 atom depth does not match its path." }
        require(offsetBytes >= 0L && sizeBytes >= headerSizeBytes.toLong()) {
            "MP4 atom offsets and sizes are invalid."
        }
        require(headerSizeBytes >= 8 && payloadSizeBytes == sizeBytes - headerSizeBytes) {
            "MP4 atom header and payload sizes are inconsistent."
        }
    }
}
