package io.github.jub0h.taglib.android

import android.content.Context
import android.net.Uri
import io.github.jub0h.taglib.android.internal.FileSourceResolver
import java.io.File

/**
 * Public entry point for opening audio sources.
 *
 * Opening and metadata operations are synchronous and perform file I/O and
 * parsing. They must be called away from the Android main thread.
 */
object TagLib {

    /**
     * Opens a local file for read access.
     *
     * @param file The source file.
     * @param options Immutable resource policy captured by the session.
     * @return An open session that owns the source descriptor and native parser.
     * @throws TagLibException If the source cannot be opened or parsed.
     */
    @JvmStatic
    @JvmOverloads
    @Throws(TagLibException::class)
    fun open(
        file: File,
        options: OpenOptions = OpenOptions.DEFAULT
    ): TagSession {
        return openResolved(FileSourceResolver.open(file), options)
    }

    /**
     * Opens a local filesystem path for read access.
     *
     * @param path The filesystem path.
     * @param options Immutable resource policy captured by the session.
     * @return An open session.
     */
    @JvmStatic
    @JvmOverloads
    @Throws(TagLibException::class)
    fun open(
        path: String,
        options: OpenOptions = OpenOptions.DEFAULT
    ): TagSession {
        require(path.isNotEmpty()) {
            "The source path must not be empty."
        }

        return open(File(path), options)
    }

    /**
     * Opens an Android URI for read access.
     *
     * Supported schemes are `content://` and `file://`. The supplied context
     * is used only while resolving the descriptor and is not retained.
     *
     * @param context Context used to resolve the URI.
     * @param uri The Android URI identifying the source.
     * @param options Immutable resource policy captured by the session.
     * @return An open session.
     */
    @JvmStatic
    @JvmOverloads
    @Throws(TagLibException::class)
    fun open(
        context: Context,
        uri: Uri,
        options: OpenOptions = OpenOptions.DEFAULT
    ): TagSession {
        return openResolved(FileSourceResolver.open(context, uri), options)
    }

    private fun openResolved(
        descriptor: android.os.ParcelFileDescriptor,
        options: OpenOptions
    ): TagSession {
        return TagSession(descriptor, options)
    }
}
