package io.github.jub0h.taglib.android.internal;

/**
 * Stable numeric error codes exchanged between JNI and the Java adapter.
 *
 * These values classify native failures; they are not public exception types.
 * Keep assigned values stable once the JNI implementation is released.
 */
final class NativeErrorCode {

    static final int INVALID_ARGUMENT = 1;
    static final int SOURCE_OPEN_FAILED = 2;
    static final int SOURCE_PERMISSION_DENIED = 3;
    static final int UNSUPPORTED_FORMAT = 4;
    static final int INVALID_FILE = 5;
    static final int READ_FAILED = 6;
    static final int READ_ONLY = 7;
    static final int WRITE_FAILED = 8;
    static final int NO_SPACE = 9;
    static final int SAVE_REJECTED = 10;
    static final int SESSION_CLOSED = 11;
    static final int NATIVE_EXCEPTION = 12;
    static final int NATIVE_UNKNOWN = 13;
    static final int RESOURCE_LIMIT = 14;
    static final int SOURCE_CHANGED = 15;
    static final int PARSER_INCOMPLETE = 16;
    static final int CLEANUP_FAILED = 17;

    private NativeErrorCode() {
        throw new AssertionError("No instances.");
    }
}