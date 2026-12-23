# Phase 4.8.1 — Common Artwork Model

## 1. Scope

This phase establishes the common Kotlin value model for artwork input. It is
additive: the existing `PictureType`, `ArtworkInfo`, `EmbeddedPicture`,
`TagSession.artwork()` and `TagSession.getArtwork(index)` read contracts remain
unchanged. No artwork mutation operation is introduced in this phase.

## 2. Public models

### 2.1 `ArtworkInput`

`ArtworkInput` represents the bytes and descriptive metadata needed by later
artwork-addition and replacement operations. It contains:

- Owned image bytes, exposed only through defensive copies.
- A required syntactically valid `image/*` MIME type.
- An optional description.
- A standardized `PictureType`, defaulting to `OTHER`.
- An optional `nativeType` string, accepted only with `PictureType.UNKNOWN`,
  so callers can retain an upstream category not represented by the enum.
- Optional width, height, color depth and number of colors.

The model rejects malformed/non-image MIME types, blank supplied native type
strings, inconsistent unknown-type metadata, non-positive optional numeric
metadata, and byte arrays larger than the absolute 32 MiB per-artwork ceiling
already used by the resource policy.

The model does not decode image bytes, inspect image dimensions, or assert that
the bytes match the declared MIME type. Empty data remains accepted here;
empty-data behavior belongs to the artwork mutation contract in a later phase.

### 2.2 Existing read models

`ArtworkInfo` and `EmbeddedPicture` retain their existing public shape and
behavior. `EmbeddedPicture` continues to own a copy of the returned byte array
and to return a fresh copy from its `data` property.

## 3. Picture type normalization

TagLib 2.3.2's `TagLib::Utils::pictureTypeToString()` uses the exact spelling
`Coloured Fish`. The Kotlin normalization now recognizes this spelling after
case/punctuation normalization, while retaining the pre-existing American
spelling aliases. The public enum name remains `BRIGHT_COLORED_FISH` to avoid a
breaking API rename.

Unknown strings continue to map to `PictureType.UNKNOWN`; the original string
remains available in `ArtworkInfo.nativeType` on read snapshots.

## 4. Resource and ownership contract

- The 32 MiB input ceiling matches the existing absolute `maxArtworkBytes`
  ceiling in `ResourceLimits`.
- This is a model-level validation ceiling, not a replacement for the
  per-session artwork budgets or native-side checks that later write operations
  must enforce.
- Constructor input is copied immediately and every `data` access returns a
  copy. Mutating either the caller's original array or an array returned by the
  getter cannot mutate the model.
- No JNI, Java DTO, C++ bridge, TagLib object or native ownership path changes
  are part of this phase.

## 5. Explicitly deferred

This phase does not add artwork insertion, replacement, removal, ordering,
format-specific conversion, image decoding, content sniffing, or transaction
integration. Those behaviors require the later artwork mutation and
format-preservation phases and must not be inferred from the existence of
`ArtworkInput`.

## 6. Files

- `Artwork.kt`: preserves the read models and adds the missing upstream
  `Coloured Fish` spelling to the existing picture-type normalization.
- `ArtworkInput.kt`: adds the immutable, validated common artwork input model.
- `FILES.md`: registers the new public model and phase document.
- `TAGLIB-2.3.2-PUBLIC-API-INVENTORY.md`: records the additive model in the
  current Kotlin surface and artwork coverage status.
