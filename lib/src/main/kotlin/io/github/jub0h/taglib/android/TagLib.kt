package io.github.jub0h.taglib.android

import android.content.ContentResolver
import android.content.Context
import android.content.IntentSender
import android.net.Uri
import android.os.Build
import android.os.ParcelFileDescriptor
import android.provider.MediaStore
import io.github.jub0h.taglib.android.internal.NativeSessionAdapter
import io.github.jub0h.taglib.android.internal.publication.ContentUriPublicationTarget
import io.github.jub0h.taglib.android.internal.publication.FileSourceResolver
import io.github.jub0h.taglib.android.internal.publication.LocalPublicationTarget
import io.github.jub0h.taglib.android.internal.publication.WorkingCopyManager
import io.github.jub0h.taglib.android.toolkit.VersionNumber
import java.io.File

/**
 * Public entry point for opening audio sources.
 *
 * Opening and metadata operations are synchronous and perform file I/O and
 * parsing. They must be called away from the Android main thread.
 */
public object TagLib {

    /**
     * Returns the version reported by TagLib's `runtimeVersion()` API.
     *
     * The returned value is detached and does not depend on an open audio
     * session. Its components match the version constants used to build the
     * linked TagLib library.
     */
    @JvmStatic
    public fun version(): VersionNumber = NativeSessionAdapter.tagLibVersion()

    /**
     * Returns the version configured for this TagLib-Android binding build.
     *
     * The version is supplied by the Gradle `taglibAndroidVersion` property.
     * Development builds default to `0.0.0-dev` until a release version is set.
     */
    @JvmStatic
    public fun bindingVersion(): String = BuildConfig.BINDING_VERSION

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
    public fun open(
        file: File,
        options: OpenOptions = OpenOptions.DEFAULT
    ): TagSession {
        return openResolved(FileSourceResolver.open(file), options)
    }

    /**
     * Opens an already-resolved Android file descriptor for read access.
     *
     * The supplied descriptor remains owned by the caller. The source resolver
     * duplicates it before creating the session, and the session owns and closes
     * only that duplicate. The descriptor must refer to a regular, seekable file;
     * pipes, sockets, and non-seekable streams are not supported by the native
     * random-access parser.
     *
     * This overload has no destination identity or Android Context, so the
     * resulting session is read-only and cannot publish changes. Use the
     * Context-backed File or Uri overloads when Working Copy mutation and
     * publication are required.
     *
     * Format detection is performed from the source content by the binding's
     * controlled parser dispatcher. The detected format is available through
     * [TagSession.formatInfo].
     *
     * @param descriptor An open descriptor for a regular, seekable source file.
     * @param options Immutable resource policy captured by the session.
     * @return A session that owns a duplicate of the supplied descriptor.
     * @throws TagLibException If the descriptor cannot be duplicated or parsed.
     */
    @JvmStatic
    @JvmOverloads
    @Throws(TagLibException::class)
    public fun open(
        descriptor: ParcelFileDescriptor,
        options: OpenOptions = OpenOptions.DEFAULT
    ): TagSession {
        return openResolved(FileSourceResolver.duplicate(descriptor), options)
    }

    /**
     * Opens a local file using a private writable working copy for native
     * parsing. The original source remains open read-only and is retained for
     * source-identity checks; the returned session exposes common metadata
     * mutation, Working Copy saving, and safe local publication. The local
     * destination must be a regular file with one hard link, not a symbolic link.
     *
     * @param context Context used to resolve application-private storage.
     * @param file The source file.
     * @param options Immutable resource policy captured by the session.
     * @return An open session that owns the source descriptor and its private
     * working copy.
     * @throws TagLibException If the source cannot be opened or parsed.
     */
    @JvmStatic
    @JvmOverloads
    @Throws(TagLibException::class)
    public fun open(
        context: Context,
        file: File,
        options: OpenOptions = OpenOptions.DEFAULT
    ): TagSession {
        val workingDirectory = FileSourceResolver.workingDirectory(context)
        val descriptor = FileSourceResolver.open(file)
        val publicationTarget = try {
            FileSourceResolver.openPublicationTarget(file, descriptor)
        } catch (failure: Throwable) {
            try { descriptor.close() } catch (cleanupFailure: Throwable) {
                failure.addSuppressed(cleanupFailure)
            }
            throw failure
        }
        return openResolved(descriptor, options, workingDirectory, publicationTarget)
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
    public fun open(
        path: String,
        options: OpenOptions = OpenOptions.DEFAULT
    ): TagSession {
        require(path.isNotEmpty()) {
            "The source path must not be empty."
        }

        return open(File(path), options)
    }

    /**
     * Opens a local filesystem path using a private writable working copy for
     * native parsing. The original source remains open read-only and is retained
     * for source-identity checks; the returned session exposes common metadata
     * mutation, Working Copy saving, and safe local publication. The destination
     * must be a regular file with one hard link, not a symbolic link.
     *
     * @param context Context used to resolve application-private storage.
     * @param path The filesystem path.
     * @param options Immutable resource policy captured by the session.
     * @return An open session.
     */
    @JvmStatic
    @JvmOverloads
    @Throws(TagLibException::class)
    public fun open(
        context: Context,
        path: String,
        options: OpenOptions = OpenOptions.DEFAULT
    ): TagSession {
        require(path.isNotEmpty()) {
            "The source path must not be empty."
        }

        return open(context, File(path), options)
    }

    /**
     * Opens an Android URI using a private writable working copy for native parsing.
     *
     * Supported schemes are `content://` and `file://`. The supplied context
     * is used to resolve the descriptor and private working directory. For a
     * content URI, only its application ContentResolver and the URI are retained
     * so the session can open a fresh writable descriptor during publication;
     * an Activity context is never retained.
     *
     * @param context Context used to resolve the URI and application-private storage.
     * @param uri The Android URI identifying the source.
     * @param options Immutable resource policy captured by the session.
     * @return An open session that owns the read-only source descriptor and private working copy.
     */
    @JvmStatic
    @JvmOverloads
    @Throws(TagLibException::class)
    public fun open(
        context: Context,
        uri: Uri,
        options: OpenOptions = OpenOptions.DEFAULT
    ): TagSession {
        val workingDirectory = FileSourceResolver.workingDirectory(context)
        val descriptor = FileSourceResolver.open(context, uri)
        var localTarget: LocalPublicationTarget? = null
        val contentTarget = try {
            when {
                uri.scheme.equals("content", ignoreCase = true) -> {
                    val applicationContext = context.applicationContext ?: context
                    ContentUriPublicationTarget(applicationContext.contentResolver, uri)
                }
                uri.scheme.equals("file", ignoreCase = true) -> {
                    val path = requireNotNull(uri.path) {
                        "The file URI must contain a valid filesystem path."
                    }
                    localTarget = FileSourceResolver.openPublicationTarget(File(path), descriptor)
                    null
                }
                else -> null
            }
        } catch (failure: Throwable) {
            try {
                descriptor.close()
            } catch (cleanupFailure: Throwable) {
                failure.addSuppressed(cleanupFailure)
            }
            throw failure
        }
        return openResolved(
            descriptor = descriptor,
            options = options,
            workingDirectory = workingDirectory,
            publicationTarget = localTarget,
            contentUriPublicationTarget = contentTarget
        )
    }

    /**
     * Creates a batch write-permission request for MediaStore content URIs.
     * The returned sender must be launched by the consuming application; this
     * library never displays permission UI itself. After approval, the caller
     * retries [TagSession.publish] on the affected session.
     *
     * @throws UnsupportedOperationException on Android versions below API 30.
     * @throws IllegalArgumentException if a URI is not a MediaStore content URI.
     */
    @JvmStatic
    @Throws(TagLibException::class)
    public fun requestWritePermission(context: Context, uris: List<Uri>): IntentSender {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R) {
            throw UnsupportedOperationException(
                "MediaStore write requests require Android 11 (API 30) or newer."
            )
        }
        require(uris.isNotEmpty()) { "At least one MediaStore URI is required." }
        require(uris.all { uri -> MediaStoreApi30.isMediaStoreUri(uri) }) {
            "Every URI must identify an item indexed by MediaStore."
        }
        val applicationContext = context.applicationContext ?: context
        return MediaStoreApi30.createWriteRequest(
            applicationContext.contentResolver,
            uris
        )
    }

    @android.annotation.TargetApi(Build.VERSION_CODES.R)
    private object MediaStoreApi30 {
        public fun isMediaStoreUri(uri: Uri): Boolean =
            uri.scheme.equals("content", ignoreCase = true) && uri.authority == MediaStore.AUTHORITY

        public fun createWriteRequest(
            contentResolver: ContentResolver,
            uris: List<Uri>
        ): IntentSender = MediaStore.createWriteRequest(contentResolver, uris).intentSender
    }

    private fun openResolved(
        descriptor: ParcelFileDescriptor,
        options: OpenOptions,
        workingDirectory: File? = null,
        publicationTarget: LocalPublicationTarget? = null,
        contentUriPublicationTarget: ContentUriPublicationTarget? = null
    ): TagSession {
        val workingCopy = try {
            workingDirectory?.let { directory ->
                WorkingCopyManager.create(
                    source = descriptor,
                    workingDirectory = directory,
                    maxFileSizeBytes = options.resourceLimits.maxFileSizeBytes
                )
            }
        } catch (failure: Throwable) {
            try {
                descriptor.close()
            } catch (cleanupFailure: Throwable) {
                failure.addSuppressed(cleanupFailure)
            }
            try {
                publicationTarget?.close()
            } catch (cleanupFailure: Throwable) {
                failure.addSuppressed(cleanupFailure)
            }
            try {
                contentUriPublicationTarget?.close()
            } catch (cleanupFailure: Throwable) {
                failure.addSuppressed(cleanupFailure)
            }
            throw failure
        }

        return TagSession(
            descriptor,
            options,
            workingCopy,
            publicationTarget,
            contentUriPublicationTarget
        )
    }
}
