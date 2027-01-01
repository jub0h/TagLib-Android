package io.github.jub0h.taglib.android.internal;

import java.util.Objects;

/** Internal checked exception created by the JNI error translation layer. */
final class NativeTagLibException extends Exception {

    private static final long serialVersionUID = 1L;

    final int code;
    final String operation;
    final int nativeErrno;
    final String resourceName;
    // -1 means that the native layer did not measure this value.
    final long actualValue;
    final long maximumValue;
    final boolean destinationMayBeModified;
    // Numeric values mirror NativeFailureStage in native_failure.h.
    final int failureStage;
    // -1 means that the native layer did not measure publication progress.
    final long bytesWritten;

    NativeTagLibException(
            int code,
            String operation,
            String message,
            int nativeErrno,
            String resourceName,
            long actualValue,
            long maximumValue,
            boolean destinationMayBeModified,
            int failureStage,
            long bytesWritten
    ) {
        super(Objects.requireNonNull(message, "message"));
        this.code = code;
        this.operation = Objects.requireNonNull(operation, "operation");
        this.nativeErrno = nativeErrno;
        this.resourceName = resourceName;
        this.actualValue = actualValue;
        this.maximumValue = maximumValue;
        this.destinationMayBeModified = destinationMayBeModified;
        this.failureStage = failureStage;
        this.bytesWritten = bytesWritten;
    }
}
