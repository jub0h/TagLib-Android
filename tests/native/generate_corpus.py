#!/usr/bin/env python3
"""Generate a small, deterministic malformed-input corpus for TagLib 2.3.2."""

from pathlib import Path
import shutil
import struct
import zlib
import sys
from typing import Optional


def be32(value: int) -> bytes:
    return struct.pack(">I", value & 0xFFFFFFFF)


def be64(value: int) -> bytes:
    return struct.pack(">Q", value & 0xFFFFFFFFFFFFFFFF)


def le32(value: int) -> bytes:
    return struct.pack("<I", value & 0xFFFFFFFF)


def le64(value: int) -> bytes:
    return struct.pack("<Q", value & 0xFFFFFFFFFFFFFFFF)


def atom(kind: bytes, payload: bytes) -> bytes:
    return be32(len(payload) + 8) + kind + payload


def ogg_page(packet: bytes = b"", segment_lengths=None) -> bytes:
    if segment_lengths is None:
        segment_lengths = [len(packet)] if packet else []
    header = bytearray(b"OggS" + bytes([0, 2]))
    header += bytes(8) + be32(1) + be32(0) + be32(0) + bytes([len(segment_lengths)])
    header += bytes(segment_lengths)
    return bytes(header) + packet


def synchsafe(value: int) -> bytes:
    return bytes(((value >> 21) & 0x7f, (value >> 14) & 0x7f,
                  (value >> 7) & 0x7f, value & 0x7f))


def compressed_id3_frame(expanded_size: int) -> bytes:
    expanded = b"A" * expanded_size
    # TagLib decodes this 4-byte "decompressed size" prefix with
    # SynchData::toUInt() (synchsafe, 7 bits/byte) for both the ID3v2.3
    # compression flag and the ID3v2.4 data-length indicator -- it is
    # NOT a plain 32-bit big-endian integer. Encoding it with
    # struct.pack(">I", ...) makes TagLib read back a different,
    # smaller value than intended (e.g. 67108865 decodes as 8388609),
    # which can trip maxCompressionRatio instead of the intended
    # maxExpandedBytesPerFrame check.
    payload = synchsafe(expanded_size) + zlib.compress(expanded)
    frame = b"TIT2" + be32(len(payload)) + b"\x00\x80" + payload
    tag_payload = frame
    return b"ID3\x03\x00\x00" + synchsafe(len(tag_payload)) + tag_payload


def riff_chunk(kind: bytes, payload: bytes, declared_size=None) -> bytes:
    size = len(payload) if declared_size is None else declared_size
    return kind + le32(size) + payload


def aiff_chunk(kind: bytes, payload: bytes, declared_size=None) -> bytes:
    size = len(payload) if declared_size is None else declared_size
    result = kind + be32(size) + payload
    if len(payload) & 1:
        result += b"\x00"
    return result


def truncation_prefixes(root: Path, fmt: str, stem: str, seed: bytes) -> None:
    if not seed:
        return
    lengths = {0, 1, 2, 3, 4, 5, 7, 8, len(seed) // 2, len(seed) - 1}
    for length in sorted(value for value in lengths if 0 <= value < len(seed)):
        write(root, fmt, f"truncated-prefix-{stem}-{length:03d}.bin", seed[:length])


def ape_footer(tag_size: int, item_count: int) -> bytes:
    return (b"APETAGEX" + struct.pack("<IIII", 2000, tag_size, item_count, 0)
            + bytes(8))


def write(root: Path, fmt: str, name: str, data: bytes) -> None:
    directory = root / fmt
    directory.mkdir(parents=True, exist_ok=True)
    (directory / name).write_bytes(data)


def copy_reference_fuzz_seeds(fuzz_root: Path, fixture_root: Path) -> None:
    """Add small upstream fixtures so mutation campaigns reach valid structures."""
    if not fixture_root.is_dir():
        raise SystemExit(f"TagLib test fixture directory does not exist: {fixture_root}")

    extension_families = {
        ".id3": "id3",
        ".mp3": "id3",
        ".flac": "flac",
        ".ogg": "ogg",
        ".oga": "ogg",
        ".opus": "ogg-opus",
        ".spx": "ogg-speex",
        ".mp4": "mp4",
        ".m4a": "mp4",
        ".m4r": "mp4",
        ".m4b": "mp4",
        ".m4p": "mp4",
        ".m4v": "mp4",
        ".3g2": "mp4",
        ".ape": "ape",
        ".asf": "asf",
        ".wma": "asf",
        ".wav": "wav",
        ".aif": "aiff",
        ".aiff": "aiff",
        ".aifc": "aiff",
        ".afc": "aiff",
        ".dff": "dsdiff",
        ".dsdiff": "dsdiff",
        ".mkv": "matroska",
        ".mka": "matroska",
        ".webm": "matroska",
    }
    max_seed_bytes = 128 * 1024
    copied = 0
    for fixture in sorted(fixture_root.iterdir()):
        if not fixture.is_file() or fixture.stat().st_size > max_seed_bytes:
            continue
        family = extension_families.get(fixture.suffix.lower())
        if family is None:
            continue
        destination = fuzz_root / family / f"taglib-{fixture.name}"
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(fixture, destination)
        copied += 1

    print(f"Added {copied} compact upstream TagLib fixtures to fuzz seeds")


def main(destination: str, fixture_directory: Optional[str] = None) -> None:
    root = Path(destination)
    if root.exists():
        for path in sorted(root.rglob("*"), reverse=True):
            if path.is_file():
                path.unlink()
            elif path.is_dir():
                path.rmdir()
    root.mkdir(parents=True, exist_ok=True)
    fuzz_root = root.parent / "fuzz-seeds"
    if fuzz_root.exists():
        shutil.rmtree(fuzz_root)
    fuzz_root.mkdir(parents=True, exist_ok=True)

    # MPEG/ID3: minimal headers, truncated synchsafe fields, and frame boundaries.
    write(root, "id3", "empty.bin", b"")
    write(root, "id3", "id3v23-empty.bin", b"ID3\x03\x00\x00\x00\x00\x00\x00")
    write(root, "id3", "id3v24-empty.bin", b"ID3\x04\x00\x00\x00\x00\x00\x00")
    write(root, "id3", "id3-truncated-header.bin", b"ID3\x04\x00")
    write(root, "id3", "id3-max-declared-size-resource-limit.bin", b"ID3\x04\x00\x00\x7f\x7f\x7f\x7f")
    write(root, "id3", "id3-tag-overrun.bin", b"ID3\x04\x00\x00\x00\x00\x10\x00TIT2")
    write(root, "id3", "id3-frame-overrun.bin",
          b"ID3\x04\x00\x00\x00\x00\x00\x0aTIT2\x00\x00\x00\x20\x00\x00\x03A")
    write(root, "id3", "mpeg-sync-only.bin", b"\xff\xfb\x90\x64" + bytes(128))
    write(root, "id3", "id3-padding-mismatch.bin", b"ID3\x04\x00\x00\x00\x00\x00\x04\x00\x00")
    write(root, "id3", "compressed-frame.bin", compressed_id3_frame(128))
    write(root, "id3", "compressed-frame-resource-limit.bin", compressed_id3_frame(4096))
    write(root, "id3", "compressed-frame-expanded-size-resource-limit.bin",
          compressed_id3_frame(64 * 1024 * 1024 + 1))
    invalid_text_frame = b"TIT2" + be32(3) + b"\x00\x00\xff"
    write(root, "id3", "invalid-text-encoding.bin",
          b"ID3\x03\x00\x00" + synchsafe(len(invalid_text_frame)) + invalid_text_frame)
    invalid_flags_frame = b"TIT2" + be32(3) + b"\xff\xffabc"
    write(root, "id3", "invalid-frame-flags.bin",
          b"ID3\x04\x00\x00" + synchsafe(len(invalid_flags_frame)) + invalid_flags_frame)
    repeated_frames = b"TIT2" + be32(2) + b"\x00\x00\x00A"
    id3_many_frames = repeated_frames * 20000
    write(root, "id3", "many-frames-resource-limit.bin",
          b"ID3\x03\x00\x00" + synchsafe(len(id3_many_frames)) + id3_many_frames)

    # FLAC: STREAMINFO placement/length and metadata-block truncation cases.
    streaminfo = b"fLaC" + bytes([0x80, 0, 0, 34]) + bytes(34)
    write(root, "flac", "minimal-streaminfo.bin", streaminfo)
    write(root, "flac", "missing-streaminfo.bin", b"fLaC" + bytes([0x81, 0, 0, 0]))
    write(root, "flac", "zero-length-block.bin", b"fLaC" + bytes([0x80, 0, 0, 0]))
    write(root, "flac", "block-overrun.bin", b"fLaC" + bytes([0x81, 0, 0, 20]) + bytes(3))
    # Keep STREAMINFO first so the parser reaches the oversized PADDING payload read.
    write(root, "flac", "max-length-block-resource-limit.bin",
          b"fLaC" + bytes([0x00, 0, 0, 34]) + bytes(34)
          + bytes([0x81, 0xff, 0xff, 0xff]))
    write(root, "flac", "picture-short-header.bin", b"fLaC" + bytes([0x86, 0, 0, 10]) + b"PICT")
    write(root, "flac", "picture-large-declared-resource-limit.bin",
          b"fLaC" + bytes([0x00, 0, 0, 34]) + bytes(34)
          + bytes([0x86, 0xff, 0xff, 0xff]) + b"PICT")
    write(root, "flac", "application-truncated.bin", b"fLaC" + bytes([0x82, 0, 0, 8]) + b"APP")
    flac_many_blocks = bytearray(b"fLaC" + bytes([0x00, 0, 0, 34]) + bytes(34))
    for index in range(20000):
        flac_many_blocks += bytes([0x82 if index == 19999 else 0x02, 0, 0, 4]) + b"TEST"
    flac_many_blocks += bytes(128)
    write(root, "flac", "many-metadata-blocks-resource-limit.bin", bytes(flac_many_blocks))

    # Ogg: capture pattern, lacing-table, and continuation boundary cases.
    write(root, "ogg", "empty.bin", b"")
    write(root, "ogg", "capture-only.bin", b"OggS")
    write(root, "ogg", "truncated-page-header.bin", b"OggS\x00\x02" + bytes(12))
    write(root, "ogg", "zero-segment-page.bin", ogg_page())
    write(root, "ogg", "lacing-overrun.bin", ogg_page(b"A", [255]))
    write(root, "ogg", "many-lacing-values.bin", ogg_page(bytes(255), [255]))
    write(root, "ogg", "invalid-version.bin", b"OggS\x7f\x02" + bytes(40))
    write(root, "ogg", "truncated-packet.bin", ogg_page(b"\x01vorbis", [20]))
    write(root, "ogg", "lacing-table-truncated.bin",
          b"OggS\x00\x02" + bytes(20) + b"\x04\xff\xff")
    vorbis_identification = (b"\x01vorbis" + struct.pack("<I", 0) + b"\x01"
                             + struct.pack("<I", 44100) + bytes(12) + b"\xb8\x01")
    first_vorbis_page = ogg_page(vorbis_identification, [len(vorbis_identification)])
    def continued_packet_page(sequence: int, flags: int, packet_prefix: bytes = b"") -> bytes:
        payload = packet_prefix + bytes(255 - len(packet_prefix))
        return (b"OggS\x00" + bytes([flags]) + bytes(8) + be32(1)
                + be32(sequence) + bytes(4) + b"\x01\xff" + payload)

    many_ogg_pages = first_vorbis_page
    many_ogg_pages += continued_packet_page(1, 0, b"\x03vorbis")
    many_ogg_pages += b"".join(
        continued_packet_page(index, 1)
        for index in range(2, 20000))
    write(root, "ogg", "many-pages-resource-limit.bin", many_ogg_pages)

    # MP4: normal and extended atom headers, zero/undersized/overrun sizes.
    write(root, "mp4", "ftyp-only.bin", atom(b"ftyp", b"M4A \x00\x00\x02\x00M4A isom"))
    write(root, "mp4", "empty.bin", b"")
    write(root, "mp4", "zero-size-atom.bin", be32(0) + b"mdat")
    write(root, "mp4", "size-one-truncated.bin", be32(1) + b"mdat" + bytes(4))
    write(root, "mp4", "size-one-extended.bin", be32(1) + b"free" + struct.pack(">Q", 16))
    write(root, "mp4", "undersized-atom.bin", be32(4) + b"moov")
    write(root, "mp4", "atom-overrun.bin", be32(0x7fffffff) + b"moov")
    write(root, "mp4", "extended-size-overflow.bin",
          be32(1) + b"moov" + be64(0xffffffffffffffff))
    write(root, "mp4", "nested-empty-containers.bin",
          atom(b"moov", atom(b"trak", atom(b"mdia", atom(b"minf", b"")))))
    deeply_nested = b""
    for _ in range(40):
        deeply_nested = atom(b"moov", deeply_nested)
    write(root, "mp4", "nested-depth-resource-limit.bin", deeply_nested)
    many_atoms_level = atom(b"ftyp", b"M4A \x00\x00\x02\x00M4A isom")
    many_atoms_level += atom(b"moov", b"".join(atom(b"free", b"") for _ in range(8)))
    write(root, "mp4", "many-atoms-per-level-resource-limit.bin", many_atoms_level)
    many_atoms = atom(b"ftyp", b"M4A \x00\x00\x02\x00M4A isom")
    many_atoms += atom(b"moov", b"".join(atom(b"free", b"") for _ in range(8)))
    write(root, "mp4", "many-atoms-container-limit.bin", many_atoms)

    # APE: footer sizes, item counts, and key/value truncation cases.
    write(root, "ape", "empty.bin", b"")
    write(root, "ape", "minimal-footer.bin", ape_footer(32, 0))
    write(root, "ape", "footer-size-overrun.bin", ape_footer(0xffffffff, 0))
    write(root, "ape", "item-count-extreme.bin", ape_footer(32, 0xffffffff))
    unterminated_item = struct.pack("<II", 1, 0) + b"KEY"
    write(root, "ape", "unterminated-key.bin",
          unterminated_item + ape_footer(len(unterminated_item) + 32, 1))
    overrun_item = struct.pack("<II", 100, 0) + b"Title\x00x"
    write(root, "ape", "value-overrun.bin",
          overrun_item + ape_footer(len(overrun_item) + 32, 1))
    write(root, "ape", "short-footer.bin", b"APETAGEX\x00\x00")
    invalid_text_item = struct.pack("<II", 2, 0) + b"Title\x00\xff\xfe"
    write(root, "ape", "invalid-text-value.bin",
          invalid_text_item + ape_footer(len(invalid_text_item) + 32, 1))
    ape_items = bytearray()
    for index in range(20000):
        key = f"Key{index:05d}".encode("ascii")
        ape_items += struct.pack("<II", 0, 0) + key + b"\x00"
    write(root, "ape", "many-items-resource-limit.bin",
          bytes(ape_items) + ape_footer(len(ape_items) + 32, 20000))

    # ASF: object count and declared object sizes are untrusted 32/64-bit fields.
    asf_guid = bytes.fromhex("3026b2758e66cf11a6d900aa0062ce6c")
    asf_header = asf_guid + le64(30) + le32(0) + b"\x01\x02"
    write(root, "asf", "minimal-header.bin", asf_header)
    write(root, "asf", "declared-object-count-resource-limit.bin",
          asf_guid + le64(30) + le32(5) + b"\x01\x02")
    write(root, "asf", "header-size-overrun.bin",
          asf_guid + le64(0xffffffffffffffff) + le32(0) + b"\x01\x02")

    # RIFF/WAVE and AIFF: chunk lengths, odd padding, and excessive chunk counts.
    wav_fmt = riff_chunk(b"fmt ", struct.pack("<HHIIHH", 1, 2, 44100, 176400, 4, 16))
    wav_data = riff_chunk(b"data", b"\x00\x00\x00\x00")
    wav_payload = b"WAVE" + wav_fmt + wav_data
    wav_minimal = b"RIFF" + le32(len(wav_payload)) + wav_payload
    write(root, "wav", "minimal-wave.bin", wav_minimal)
    wav_bad_chunk = b"WAVE" + wav_fmt + riff_chunk(b"data", b"x", 0xffffffff)
    write(root, "wav", "chunk-size-overrun.bin",
          b"RIFF" + le32(len(wav_bad_chunk)) + wav_bad_chunk)
    wav_many_chunks = b"WAVE" + wav_fmt + b"".join(riff_chunk(b"JUNK", b"") for _ in range(12))
    write(root, "wav", "many-chunks-resource-limit.bin",
          b"RIFF" + le32(len(wav_many_chunks)) + wav_many_chunks)

    aiff_comm = struct.pack(">HIH", 2, 0, 16) + bytes.fromhex("400eac44000000000000")
    aiff_payload = b"AIFF" + aiff_chunk(b"COMM", aiff_comm) + aiff_chunk(b"SSND", struct.pack(">II", 0, 0))
    aiff_minimal = b"FORM" + be32(len(aiff_payload)) + aiff_payload
    write(root, "aiff", "minimal-aiff.bin", aiff_minimal)
    aiff_bad = b"AIFF" + aiff_chunk(b"COMM", aiff_comm) + aiff_chunk(b"SSND", b"\x00" * 8, 0xffffffff)
    write(root, "aiff", "chunk-size-overrun.bin", b"FORM" + be32(len(aiff_bad)) + aiff_bad)

    # DSF and DSDIFF: oversized file/form declarations and truncated chunk headers.
    dsf_header = b"DSD " + le64(28) + le64(28) + le64(0)
    write(root, "dsf", "short-format-header.bin", dsf_header)
    write(root, "dsf", "file-size-overflow.bin",
          b"DSD " + le64(28) + le64(0xffffffffffffffff) + le64(0))
    write(root, "dsf", "metadata-offset-overrun.bin",
          b"DSD " + le64(28) + le64(28) + le64(0xffffffffffffffff))
    dsdiff_header = b"FRM8" + be64(16) + b"DSD " + bytes(12)
    write(root, "dsdiff", "short-form-header.bin", dsdiff_header)
    write(root, "dsdiff", "form-size-overflow.bin", b"FRM8" + be64(0xffffffffffffffff) + b"DSD ")
    write(root, "dsdiff", "truncated-subchunk.bin", dsdiff_header + b"PROP\x00\x00\x00")

    # Ogg codec headers: bounded packets with truncated and oversized lacing values.
    ogg_flac_id = b"\x7fFLAC\x01\x00\x00\x01fLaC"
    write(root, "ogg-flac", "identification-packet.bin", ogg_page(ogg_flac_id))
    write(root, "ogg-opus", "identification-packet.bin",
          ogg_page(b"OpusHead" + bytes([1, 2]) + bytes(11)))
    speex_header = b"Speex   " + bytes(72)
    write(root, "ogg-speex", "identification-packet.bin", ogg_page(speex_header, [80]))

    # Additional audio parsers receive malformed signatures and truncated headers.
    write(root, "mpc", "short-header.bin", b"MP+" + bytes(8))
    write(root, "shorten", "short-header.bin", b"ajkg" + bytes(8))
    write(root, "trueaudio", "short-header.bin", b"TTA1" + bytes(8))
    wavpack_header = (b"wvpk" + le32(0xffffffff) + struct.pack("<HBB", 0x410, 0, 0)
                      + le32(0xffffffff) + le32(0xffffffff) + le32(0xffffffff)
                      + le32(0xffffffff) + le32(0xffffffff))
    write(root, "wavpack", "block-size-overrun.bin", wavpack_header)

    # Matroska/EBML: invalid VINT widths, declared-size overruns and unknown-size elements.
    ebml_doctype = b"\x1a\x45\xdf\xa3\x8b\x42\x82\x88matroska"
    write(root, "matroska", "minimal-ebml-header.bin", ebml_doctype)
    write(root, "matroska", "invalid-vint.bin", b"\x1a\x45\xdf\xa3\x00")
    write(root, "matroska", "element-size-overrun.bin",
          b"\x1a\x45\xdf\xa3\x8b\x42\x82\x88matr")
    write(root, "matroska", "unknown-size-segment.bin",
          ebml_doctype + b"\x18\x53\x80\x67\xff")

    # Tracker formats are probed by fixed headers and offset/count tables.
    write(root, "mod", "short-header.bin", bytes(32))
    write(root, "it", "short-header.bin", b"IMPM" + bytes(32))
    write(root, "s3m", "short-header.bin", bytes(28) + b"\x1a\x10" + bytes(32))
    write(root, "xm", "short-header.bin", b"Extended Module: " + bytes(48))

    # Truncate each representative parser-family seed at structural boundaries.
    representative_seeds = {
        "id3": ("v23-empty", b"ID3\x03\x00\x00\x00\x00\x00\x00"),
        "flac": ("streaminfo", streaminfo),
        "ogg": ("vorbis-page", first_vorbis_page),
        "mp4": ("extended-atom", be32(1) + b"free" + be64(16)),
        "ape": ("footer", ape_footer(32, 0)),
        "asf": ("header", asf_header),
        "wav": ("wave", wav_minimal),
        "aiff": ("aiff", aiff_minimal),
        "dsf": ("dsf", dsf_header),
        "dsdiff": ("dsdiff", dsdiff_header),
        "ogg-flac": ("flac-page", ogg_page(ogg_flac_id)),
        "ogg-opus": ("opus-page", ogg_page(b"OpusHead" + bytes([1, 2]) + bytes(11))),
        "ogg-speex": ("speex-page", ogg_page(speex_header, [80])),
        "mpc": ("mpc", b"MP+" + bytes(8)),
        "shorten": ("shorten", b"ajkg" + bytes(8)),
        "trueaudio": ("trueaudio", b"TTA1" + bytes(8)),
        "wavpack": ("wavpack", wavpack_header),
        "matroska": ("ebml", ebml_doctype),
        "mod": ("mod", bytes(1084)),
        "it": ("it", b"IMPM" + bytes(188)),
        "s3m": ("s3m", bytes(96)),
        "xm": ("xm", b"Extended Module: " + bytes(47)),
    }
    for family, (stem, seed) in representative_seeds.items():
        truncation_prefixes(root, family, stem, seed)

    if fixture_directory is not None:
        copy_reference_fuzz_seeds(fuzz_root, Path(fixture_directory))

    count = sum(1 for path in root.rglob("*") if path.is_file())
    if count < 30:
        raise SystemExit(f"Generated corpus unexpectedly small: {count}")

    # Keep stress-sized deterministic regressions out of the mutation seeds.
    # They still run on every CI invocation through the regression executable.
    for format_directory in sorted(root.iterdir()):
        if not format_directory.is_dir():
            continue
        seed_directory = fuzz_root / format_directory.name
        seed_directory.mkdir(parents=True, exist_ok=True)
        for fixture in sorted(format_directory.iterdir()):
            if fixture.name in {
                    "many-frames-resource-limit.bin",
                    "many-metadata-blocks-resource-limit.bin",
                    "many-pages-resource-limit.bin",
                    "many-items-resource-limit.bin",
                    "compressed-frame-expanded-size-resource-limit.bin",
                    "picture-large-declared-resource-limit.bin"}:
                continue
            shutil.copyfile(fixture, seed_directory / fixture.name)

    seed_count = sum(1 for path in fuzz_root.rglob("*") if path.is_file())
    print(f"Generated {count} deterministic fixtures and {seed_count} fuzz seeds")


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        raise SystemExit(
            "Usage: generate_corpus.py <output-directory> [taglib-tests-data-directory]"
        )
    main(sys.argv[1], sys.argv[2] if len(sys.argv) == 3 else None)
