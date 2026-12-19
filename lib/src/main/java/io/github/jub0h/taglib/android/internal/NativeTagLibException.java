package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/**
 * Internal checked exception created by the JNI error translation layer.
 */
final class NativeTagLibException extends Exception {

    private static final long serialVersionUID = 1L;

    final int code;
    final String operation;
    final int nativeErrno;
    final String resourceName;

    NativeTagLibException(
            int code,
            String operation,
            String message,
            int nativeErrno,
            String resourceName
    ) {
        super(Objects.requireNonNull(message, "message"));
        this.code = code;
        this.operation = Objects.requireNonNull(operation, "operation");
        this.nativeErrno = nativeErrno;
        this.resourceName = resourceName;
    }
}
