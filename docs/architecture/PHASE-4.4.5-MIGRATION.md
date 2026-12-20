# Phase 4.4.5 Migration Note

Phase 4.4.5 adds three immutable policy groups to `ResourceLimits`:

- `containerLimits: ContainerLimits`
- `compressionLimits: CompressionLimits`
- `scanLimits: ScanLimits`

The existing eight `ResourceLimits` parameters keep their original order and types. The three new parameters are appended with defaults, so existing Kotlin call sites using the prior constructor remain source-compatible. `@JvmOverloads` remains enabled. Because `ResourceLimits` is a data class, its generated `copy()` and `componentN()` signatures change; the project accepts this before the 1.0 compatibility contract is frozen.

The new groups use `SAFE_DEFAULTS` matching the previous native constants. `RELAXED` raises the limits while preserving finite ceilings. Invalid values fail Kotlin validation with `IllegalArgumentException`; native JNI independently revalidates the DTO and rejects invalid values with `INVALID_ARGUMENT`.

`TagLibResourceLimitException` now exposes nullable `actualValue` and `maximumValue`. Existing construction remains compatible because both fields default to `null`. The internal JNI exception DTO adds two `long` fields; `-1` means the native layer did not measure a value.

Internal I/O metrics gain container, decompression, and artwork-transfer counters. These metrics do not expose a new public diagnostics API and do not represent total TagLib heap usage.
