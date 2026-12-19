package io.github.jub0h.taglib.android.internal;

/**
 * Package-private JNI entry point for the native TagLib backend.
 *
 * Native methods are declared here so the JNI boundary remains independent
 * from the public Kotlin API. The native implementation must treat handles as
 * opaque identifiers and must never expose native pointers to Kotlin.
 *
 * The library is intentionally not loaded here. Native library loading and
 * JNI implementation are introduced with the native integration phase.
 */
final class NativeBridge {

    private NativeBridge() {
        throw new AssertionError("No instances.");
    }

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
     *
     * Non-positive numeric values in the returned snapshot mean unavailable.
     */
    static native NativeAudioProperties nativeGetAudioProperties(
            long handle
    ) throws NativeTagLibException;

    /**
     * Reads the detected format and capabilities for an open native session.
     *
     * Names in the returned snapshot must match the corresponding public
     * Kotlin enum entry names.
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
     *
     * The key and value arrays must have matching lengths. Each value row
     * represents all values associated with the corresponding key.
     * The returned result contains properties that TagLib could not apply.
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
     *
     * This operation does not publish or replace the original Android source.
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