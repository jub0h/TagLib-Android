package io.github.jub0h.taglib.android

import android.content.Context
import android.net.Uri
import io.github.jub0h.taglib.android.internal.FileSourceResolver
import java.io.File

/**
 * Public entry point for opening audio sources.
 *
 * The initial implementation establishes source and descriptor ownership.
 * Native audio parsing will be integrated in a subsequent implementation phase.
 */
object TagLib {

    /**
     * Opens a local file for read access.
     *
     * @param file The source file.
     * @return An open session that owns the source descriptor.
     * @throws TagLibException If the source cannot be opened.
     */
    @JvmStatic
    @Throws(TagLibException::class)
    fun open(file: File): TagSession {
        return TagSession(FileSourceResolver.open(file))
    }

    /**
     * Opens a local filesystem path for read access.
     *
     * @param path The filesystem path.
     * @return An open session that owns the source descriptor.
     * @throws IllegalArgumentException If the path is empty.
     * @throws TagLibException If the source cannot be opened.
     */
    @JvmStatic
    @Throws(TagLibException::class)
    fun open(path: String): TagSession {
        require(path.isNotEmpty()) {
            "The source path must not be empty."
        }

        return TagSession(FileSourceResolver.open(File(path)))
    }

    /**
     * Opens an Android URI for read access.
     *
     * Supported schemes are `content://` and `file://`.
     * The supplied context is used only while resolving the descriptor
     * and is not retained by the returned session.
     *
     * @param context Context used to resolve the URI.
     * @param uri The Android URI identifying the source.
     * @return An open session that owns the source descriptor.
     * @throws IllegalArgumentException If the URI scheme is unsupported.
     * @throws TagLibException If the source cannot be opened.
     */
    @JvmStatic
    @Throws(TagLibException::class)
    fun open(context: Context, uri: Uri): TagSession {
        return TagSession(FileSourceResolver.open(context, uri))
    }
}