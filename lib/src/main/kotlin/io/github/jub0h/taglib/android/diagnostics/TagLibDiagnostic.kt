package io.github.jub0h.taglib.android.diagnostics

/**
 * Stable category for a failure reported by the native parser/session boundary.
 *
 * [nativeCode] remains available on [TagLibDiagnostic] so unknown future values
 * are not discarded when a newer native backend is paired with an older API.
 */
public enum class TagLibDiagnosticCode {
    INVALID_ARGUMENT,
    SOURCE_OPEN_FAILED,
    SOURCE_PERMISSION_DENIED,
    UNSUPPORTED_FORMAT,
    INVALID_FILE,
    READ_FAILED,
    READ_ONLY,
    WRITE_FAILED,
    NO_SPACE,
    SAVE_REJECTED,
    SESSION_CLOSED,
    NATIVE_EXCEPTION,
    NATIVE_UNKNOWN,
    RESOURCE_LIMIT,
    SOURCE_CHANGED,
    PARSER_INCOMPLETE,
    CLEANUP_FAILED,
    UNKNOWN
}

/**
 * Detached structured context for a failure crossing the JNI boundary.
 *
 * The diagnostic supplements, and does not replace, the typed exception and
 * its human-readable message. [operation] is a native operation label intended
 * for troubleshooting, not a stable method identifier. [nativeErrno] is an
 * optional platform-specific POSIX error number. Resource measurements are
 * present only when the native layer measured them.
 */
@ConsistentCopyVisibility
public data class TagLibDiagnostic internal constructor(
    val code: TagLibDiagnosticCode,
    val nativeCode: Int,
    val operation: String,
    val nativeErrno: Int? = null,
    val resourceName: String? = null,
    val actualValue: Long? = null,
    val maximumValue: Long? = null
) {
    init {
        require(nativeCode >= 0) { "The native diagnostic code must not be negative." }
        require(operation.isNotBlank()) { "The diagnostic operation must not be blank." }
        require(nativeErrno == null || nativeErrno > 0) {
            "The native errno must be positive when present."
        }
        require(actualValue == null || actualValue >= 0L) {
            "The measured actual value must not be negative."
        }
        require(maximumValue == null || maximumValue >= 0L) {
            "The measured maximum value must not be negative."
        }
        require(resourceName == null || resourceName.isNotBlank()) {
            "The resource name must not be blank when present."
        }
    }
}
