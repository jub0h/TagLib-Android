#!/usr/bin/env python3
"""Generate a small, deterministic malformed-input corpus for TagLib 2.3.2."""

from pathlib import Path
import shutil
import struct
import zlib
import sys


def be32(value: int) -> bytes:
    return struct.pack(">I", value & 0xFFFFFFFF)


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
    payload = struct.pack(">I", expanded_size) + zlib.compress(expanded)
    frame = b"TIT2" + be32(len(payload)) + b"\x00\x80" + payload
    tag_payload = frame
    return b"ID3\x03\x00\x00" + synchsafe(len(tag_payload)) + tag_payload


def ape_footer(tag_size: int, item_count: int) -> bytes:
    return (b"APETAGEX" + struct.pack("<IIII", 2000, tag_size, item_count, 0)
            + bytes(8))


def write(root: Path, fmt: str, name: str, data: bytes) -> None:
    directory = root / fmt
    directory.mkdir(parents=True, exist_ok=True)
    (directory / name).write_bytes(data)


def main(destination: str) -> None:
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
    write(root, "id3", "id3-invalid-synchsafe-resource-limit.bin", b"ID3\x04\x00\x00\x7f\x7f\x7f\x7f")
    write(root, "id3", "id3-tag-overrun.bin", b"ID3\x04\x00\x00\x00\x00\x10\x00TIT2")
    write(root, "id3", "id3-frame-overrun.bin",
          b"ID3\x04\x00\x00\x00\x00\x00\x0aTIT2\x00\x00\x00\x20\x00\x00\x03A")
    write(root, "id3", "mpeg-sync-only.bin", b"\xff\xfb\x90\x64" + bytes(128))
    write(root, "id3", "id3-padding-mismatch.bin", b"ID3\x04\x00\x00\x00\x00\x00\x04\x00\x00")
    write(root, "id3", "compressed-frame.bin", compressed_id3_frame(128))
    write(root, "id3", "compressed-frame-resource-limit.bin", compressed_id3_frame(4096))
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
    write(root, "flac", "max-length-block.bin", b"fLaC" + bytes([0x01, 0xff, 0xff, 0xff]))
    write(root, "flac", "picture-short-header.bin", b"fLaC" + bytes([0x86, 0, 0, 10]) + b"PICT")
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
    write(root, "mp4", "nested-empty-containers.bin",
          atom(b"moov", atom(b"trak", atom(b"mdia", atom(b"minf", b"")))))
    many_atoms = atom(b"ftyp", b"M4A \x00\x00\x02\x00M4A isom")
    many_atoms += atom(b"moov", b"".join(atom(b"free", b"") for _ in range(8)))
    write(root, "mp4", "many-atoms-container-limit.bin", many_atoms)

    # APE: footer sizes, item counts, and key/value truncation cases.
    write(root, "ape", "empty.bin", b"")
    write(root, "ape", "minimal-footer.bin", ape_footer(32, 0))
    write(root, "ape", "footer-size-overrun.bin", ape_footer(0xffffffff, 0))
    write(root, "ape", "item-count-extreme.bin", ape_footer(32, 0xffffffff))
    write(root, "ape", "unterminated-key.bin", ape_footer(40, 1) + b"\x01\x00\x00\x00K")
    write(root, "ape", "value-overrun.bin", ape_footer(44, 1)
          + struct.pack("<II", 100, 0) + b"Title\x00x")
    write(root, "ape", "short-footer.bin", b"APETAGEX\x00\x00")
    ape_items = bytearray()
    for index in range(20000):
        key = f"Key{index:05d}".encode("ascii")
        ape_items += struct.pack("<II", 0, 0) + key + b"\x00"
    write(root, "ape", "many-items-resource-limit.bin",
          bytes(ape_items) + ape_footer(len(ape_items) + 32, 20000))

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
                    "many-items-resource-limit.bin"}:
                continue
            shutil.copyfile(fixture, seed_directory / fixture.name)

    seed_count = sum(1 for path in fuzz_root.rglob("*") if path.is_file())
    print(f"Generated {count} deterministic fixtures and {seed_count} fuzz seeds")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Usage: generate_corpus.py <output-directory>")
    main(sys.argv[1])
