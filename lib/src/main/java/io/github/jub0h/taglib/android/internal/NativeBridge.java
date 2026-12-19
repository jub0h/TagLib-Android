package io.github.jub0h.taglib.android.internal;

/**
 * Package-private JNI entry point for the native TagLib backend.
 *
 * Native methods are declared here so the JNI boundary remains independent
 * from the public Kotlin API. Native handles are opaque identifiers and must
 * never expose native pointers to Kotlin.
 */
final class NativeBridge {

    private static volatile boolean libraryLoaded;

    private NativeBridge() {
        throw new AssertionError("No instances.");
    }

    /**
     * Loads the JNI library once before the first native operation.
     */
    static void ensureLoaded() {
        if (libraryLoaded) {
            return;
        }

        synchronized (NativeBridge.class) {
            if (!libraryLoaded) {
                System.loadLibrary("taglib_android");
                libraryLoaded = true;
            }
        }
    }

    /**
     * Returns the version of the TagLib backend linked into the native library.
     *
     * This internal diagnostic is used to verify native library loading.
     */
    static String backendVersion() {
        ensureLoaded();
        return nativeGetBackendVersion();
    }

    static native String nativeGetBackendVersion();

    /**
     * Opens a native session using a borrowed Android file descriptor.
     *
     * The native implementation must duplicate the descriptor before retaining
     * it. Ownership of the supplied descriptor remains with the caller.
     *
     * @param fileDescriptor Borrowed descriptor used to create the native stream.
     * @param readOnly Whether the native stream must reject write operations.
     * @return An opaque, non-zero native session handle.
     * @throws NativeTagLibException If the source cannot be parsed or opened.
     */
    static native long nativeOpen(
            int fileDescriptor,
            boolean readOnly
    ) throws NativeTagLibException;

    /**
     * Reads the common technical audio properties for an open native session.
     */
    static native NativeAudioProperties nativeGetAudioProperties(
            long handle
    ) throws NativeTagLibException;

    /**
     * Reads the detected format and capabilities for an open native session.
     */
    static native NativeFormatInfo nativeGetFormatInfo(
            long handle
    ) throws NativeTagLibException;

    /**
     * Reads an immutable snapshot of common properties and unsupported data.
     */
    static native NativeTagSnapshot nativeGetTagSnapshot(
            long handle
    ) throws NativeTagLibException;

    /**
     * Applies common textual properties to the current native tag.
     */
    static native NativeWriteResult nativeSetProperties(
            long handle,
            String[] propertyKeys,
            String[][] propertyValues
    ) throws NativeTagLibException;

    /**
     * Removes only the explicitly selected unsupported metadata entries.
     */
    static native void nativeRemoveUnsupportedProperties(
            long handle,
            String[] keys
    ) throws NativeTagLibException;

    /**
     * Saves TagLib's current changes to the session working copy.
     */
    static native void nativeSave(
            long handle
    ) throws NativeTagLibException;

    /**
     * Releases the native session and all resources owned by it.
     */
    static native void nativeClose(
            long handle
    ) throws NativeTagLibException;
}
