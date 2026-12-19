package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/**
 * Internal checked exception created by the JNI error translation layer.
 *
 * The numeric code is the stable machine-readable classification. The
 * operation and message provide diagnostic context, while nativeErrno is zero
 * when no POSIX errno value is available.
 */
final class NativeTagLibException extends Exception {

    private static final long serialVersionUID = 1L;

    final int code;
    final String operation;
    final int nativeErrno;

    NativeTagLibException(
            int code,
            String operation,
            String message,
            int nativeErrno
    ) {
        super(Objects.requireNonNull(message, "message"));
        this.code = code;
        this.operation = Objects.requireNonNull(operation, "operation");
        this.nativeErrno = nativeErrno;
    }
}