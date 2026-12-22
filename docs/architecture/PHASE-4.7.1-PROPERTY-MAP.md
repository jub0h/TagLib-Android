# Phase 4.7.1 — Complete PropertyMap Operations

## Scope

This phase completes the common textual `PropertyMap` editing surface on the
concrete `TagSession` API. It does not add methods to `AudioTag`, change the
existing full-replacement contract of `setProperties()`, expose TagLib stream
internals, or implement `ComplexProperty`, tag-family management, or grouped
write transactions.

## Public operations

- `properties()` returns the existing detached, immutable snapshot.
- `setProperties(map)` retains its existing full-replacement behavior.
- `updateProperties(map)` replaces only supplied keys; omitted keys remain
  untouched. An empty value list removes the corresponding key.
- `mergeProperties(map)` appends supplied values to matching existing keys.
  Values retain their input order after existing values. Empty value lists
  are no-ops.
- `removeProperties(keys)` removes only the selected common textual keys.
  Key matching is case-insensitive; absent keys are ignored.
- `unsupportedData` remains a separate snapshot of identifiers for metadata
  that TagLib cannot map to common textual properties. These identifiers are
  not binary payloads, and partial common-property operations do not request
  their removal.

All mutations affect only the private Working Copy and remain pending until
`save()`. `publish()` remains a separate operation.

## Key and value semantics

TagLib 2.3.2 normalizes `PropertyMap` keys to uppercase. The bridge rejects
empty keys, malformed Unicode, NUL characters, duplicate keys ignoring case,
and inputs exceeding the configured text/metadata budgets. The resulting
merged map is also checked against the same budgets before TagLib mutation.
The value list order is preserved. PropertyMap iteration follows TagLib's
ordered map; this is not a promise to preserve physical frame order in the
source file.

`setProperties()` is intentionally unchanged. For the new partial APIs:

- update with an empty list means remove that key;
- merge with an empty list means do nothing;
- remove of a missing key means do nothing;
- an empty input map or key set is a no-op.

The native operation reads the current map, applies the requested delta, and
calls TagLib while holding the native session mutex. This avoids a split
read/modify/write sequence across JNI calls. When TagLib exposes a `TagUnion`
with more than one non-empty underlying tag, partial operations fail closed:
TagLib's generic `PropertyMap` view represents only one family, while its file
writer may update several families. Applying that incomplete view could erase
metadata in another family. Full `setProperties()` retains its existing
behavior; family-aware partial updates belong to phase 4.7.3. Unsupported
metadata is not converted to text or silently removed by these APIs.

## Failure and result behavior

`updateProperties()`, `mergeProperties()`, and `removeProperties()` return the
same immutable `TagWriteResult` contract as `setProperties()`. Properties
that the active format cannot apply are reported in `unhandledProperties`.
The result describes TagLib's in-memory application only; it does not mean the
Working Copy has been saved or published.

The bridge preserves the existing fail-closed write policy: if TagLib throws
or stream verification fails after mutation begins, the native session is
marked untrusted and later operations require closing the session. Input
validation failures before mutation do not poison the session.

## Compatibility

The new methods are additive members of `TagSession`; `AudioTag` receives no
new abstract members. Existing `setProperties()`, `properties()`, convenience
properties, save, and publication signatures remain unchanged. Convenience
property setters now use the partial update/removal path so they do not need to
replace the complete common-property map.

## Validation coverage

The host native regression runner checks the TagLib 2.3.2 `PropertyMap`
semantics used by the bridge: case normalization, append versus replace,
merge value ordering, unsupported-data retention, case-insensitive erase, and
empty-list cleanup. This regression does not compile the Android JNI bridge
and is not an end-to-end Android integration test.
