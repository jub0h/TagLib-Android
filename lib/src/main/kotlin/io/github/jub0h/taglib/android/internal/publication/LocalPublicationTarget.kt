package io.github.jub0h.taglib.android.internal.publication

import android.os.ParcelFileDescriptor
import java.io.Closeable

/** Owns a stable parent-directory descriptor and the destination entry name. */
internal class LocalPublicationTarget internal constructor(
    internal val directoryDescriptor: ParcelFileDescriptor,
    internal val destinationName: String
) : Closeable {
    override fun close() {
        directoryDescriptor.close()
    }
}
