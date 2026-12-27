# Phase 4.16.6 — Matroska EBML Safety

## Scope

This phase completes the read-only EBML inspection boundary introduced in phase 4.16.5. It adds typed detached payload views, strict structural validation, and an explicitly budgeted path for reading one selected binary payload. It does not expose native TagLib objects, arbitrary stream access, or generic EBML mutation.

## Public Kotlin surface

- `MatroskaEbmlElement` records element ID, absolute file offset, header/data/total sizes, depth, parent ID, payload kind, ID/size VINT widths, unknown-size state, scalar-decoding state, and binary-read eligibility.
- `MatroskaEbmlPayload` provides typed detached views for Master (including whether its children were decoded), unsigned integer, floating-point, text, binary/deferred-binary, Void, and opaque payloads. Unsigned integer wrappers retain the raw 64-bit pattern and expose a `ULong` view.
- `TagSession.readMatroskaEbmlBinaryElement(index)` reads one eligible BinaryElement or DeferredBinaryElement using the index from the current EBML snapshot. Attached-file payloads are excluded and continue to use the dedicated attachment API.
- Binary bytes are never included in `MatroskaEbmlSnapshot`; `payloadBytesExposed` remains false. The explicit payload read returns a fresh Kotlin byte array.

## Resource budgets

`ResourceLimits` adds two independent limits:

| Limit | SAFE_DEFAULTS | RELAXED | Absolute maximum |
|---|---:|---:|---:|
| `maxEbmlBinaryElementBytes` | 4 MiB | 32 MiB | 32 MiB |
| `maxTotalEbmlBinaryBytes` | 16 MiB | 64 MiB | 64 MiB |

The default per-element limit is reduced automatically when a caller configures a smaller `maxSingleReadBytes`; explicit per-element limits must not exceed that single-read limit or the cumulative budget. Native code repeats the validation and tracks successful binary transfers across the session.

## Parser hardening

A configure-time patch targets only the pinned TagLib 2.3.2 source fetched by CMake. It fails closed if an expected upstream source anchor changes. It does not modify the supplied reference archive. The patch hardens:

- Truncated or invalid EBML size VINT decoding and parsing, plus invalid VINT rendering lengths.
- Element factory offsets, enclosing boundaries, unknown-size handling, and checked total-size arithmetic. Unknown-sized values are accepted only for recognized MasterElement-derived elements.
- Integer and floating-point widths, eager binary payload allocation, text payload allocation, and deferred binary offsets.
- MasterElement ranges and malformed nested/scalar children; malformed children reject the containing MasterElement rather than being silently skipped.
- Segment scan limits and SeekHead target offsets.
- A bounded `File` helper that reads a selected binary range and restores the original parser stream position.

Eager generic EBML binary payloads are capped at 32 MiB and EBML strings at 16 MiB inside the pinned parser. The selected binary read helper independently caps each request at 32 MiB.

## Structural validation

Before JNI/Kotlin exposure, native code verifies payload kind, VINT lengths, exact header/data/total relationships, checked offset arithmetic, source-file bounds, unknown-size type restrictions, binary-read eligibility, and attachment-data exclusion. Depth, per-depth node count, total node count, text and metadata limits are enforced. The TagLib-side descriptor traversal remains capped at 50,000 nodes and depth 64; caller `ContainerLimits` can impose stricter budgets.

## Preservation and write boundary

Void and unrecognized element types remain opaque detached descriptors. The API does not reconstruct or rewrite arbitrary EBML elements. Existing metadata writes continue to use TagLib's controlled models and the pre-existing Working Copy eligibility gates. This phase makes no lossless-preservation claim for unknown EBML elements; it avoids introducing any new generic write path that could discard them.

## Capabilities

- `MATROSKA_EBML_ELEMENTS_READ` — detached structural and typed-payload metadata snapshots.
- `MATROSKA_EBML_BINARY_READ` — separately budgeted reads of selected non-attachment binary EBML payloads.

Both capabilities are read-only. No `Element`, `MasterElement`, `File`, or stream pointer escapes the native session.
