# Phase 4.9.1 — ID3v1

## Scope

This phase completes the ID3v1-specific Kotlin/JNI surface while reusing the
existing tag-family operations from phase 4.7.3. It does not add a second
property API or change TagLib's process-global string handler.

The ID3v1 accessor is available in the admitted MPEG, FLAC, APE, MPC,
TrueAudio and WavPack parser implementations. The existing
`createTag(AudioTagType.ID3V1)`, family-scoped property operations and
`stripTag(AudioTagType.ID3V1)` remain the creation, mutation and selective
removal entry points.

## Public API

- `Id3v1Version` represents `ID3V1_0` and `ID3V1_1`.
- `Id3v1TextEncoding` identifies TagLib's default `ISO_8859_1` handling.
- `Id3v1TagInfo` reports the detected version, raw unsigned genre number,
  parsed track number, canonical genre name when known, and source/write
  comment field widths.
- `TagSession.id3v1TagInfo()` returns null when the current parser format has
  no ID3v1 accessor or no current ID3v1 tag.
- `TagSession.id3v1GenreNumber()` returns the raw 0..255 genre byte, or null
  when no ID3v1 tag exists.
- `TagSession.setId3v1GenreNumber()` writes the raw 0..255 byte directly and
  requires an existing ID3v1 tag. It does not normalize unknown values. The same
  operation is available inside `TagSession.writeTransaction`.
- `Id3v1Genres` retrieves the canonical ordered list from TagLib's
  `ID3v1::genreList()`. `nameOf()` and `indexOf()` are case-sensitive, matching
  TagLib's own lookup semantics. Values outside the canonical table have no
  name and remain available numerically.

## Version detection and serialization

TagLib 2.3.2 does not expose a public ID3v1 version accessor. Its parser
recognizes ID3v1.1 when the byte at the penultimate position of the comment
field is zero and the final track byte is non-zero. The wrapper reports
ID3V1_1 when TagLib exposes a non-zero parsed track; otherwise it reports
ID3V1_0. This deliberately follows TagLib's own detection rule rather than
re-parsing the source independently.

TagLib's `ID3v1::Tag::render()` always writes a 28-byte comment, a zero
separator byte, a track byte and a genre byte. Consequently, saving an
ID3v1.0 source normalizes the serialized layout to ID3v1.1. The model reports
both the detected source comment width (30 bytes for v1.0, 28 for v1.1) and
the fixed 28-byte writable comment limit.

## Write validation

Family-scoped `setProperties`, `updateProperties` and `mergeProperties` are
validated in Kotlin before JNI and again in native code before calling
TagLib's `Tag::setProperties()`:

| Property | Write constraint |
|---|---|
| `TITLE` | At most 30 ISO-8859-1 bytes |
| `ARTIST` | At most 30 ISO-8859-1 bytes |
| `ALBUM` | At most 30 ISO-8859-1 bytes |
| `COMMENT` | At most 28 ISO-8859-1 bytes |
| `DATE` | Decimal digits representing 0..9999, at most four digits |
| `TRACKNUMBER` | Decimal digits representing 1..255 |
| `GENRE` | Exact, case-sensitive canonical TagLib genre name |

Only the first value for a single-valued TagLib `Tag` field is validated as
its effective value; additional values retain TagLib's existing unhandled
property behavior. Empty values continue to follow TagLib's
`PropertyMap::removeEmpty()` and field-clearing semantics. Unknown property
keys are not interpreted as ID3v1 fields and remain unhandled by TagLib.

The numeric genre API is the lossless route for values that do not have a
canonical name, including the conventional 255 unknown/no-genre value and
other raw values 192..254. The string `GENRE` property is restricted to
canonical names because TagLib's `setGenre()` maps an unknown name to 255.
Unrelated family-scoped updates, merges and property removals preserve the raw
genre byte; an explicit `GENRE` update/removal or full property replacement
retains the normal PropertyMap replacement semantics.

The wrapper does not override `ID3v1::Tag::setStringHandler()`: TagLib stores
the handler in process-global state, so changing it for one session could
silently alter behavior in other sessions.

## Selective operations and compatibility

ID3v1 presence, creation, family-scoped properties and selective strip reuse
the existing `AudioTagType.ID3V1` path. The new detail and raw genre APIs
operate on the concrete ID3v1 tag returned by the active format's TagLib
accessor. They do not read from or write to the TagUnion's preferred tag.

The implementation is available for MPEG, FLAC, APE, MPC, TrueAudio and
WavPack. Formats without a concrete ID3v1 accessor return null from
`id3v1TagInfo()` and reject the raw genre setter through the existing
unsupported-family error path.

## Verification boundary

The phase was checked statically against the supplied TagLib 2.3.2 headers and
sources. The implementation does not claim Android compilation or runtime
conformance; GitHub Actions remains the project build verification path.
