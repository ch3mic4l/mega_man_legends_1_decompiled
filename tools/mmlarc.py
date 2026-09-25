#!/usr/bin/env python3
"""Unpack, pack and verify the PS1 CD archives under extract/us/disc/CDDATA/DAT/*.BIN.

Each archive is a chain of 0x800-byte-sector-aligned chunks. Every chunk starts with a 0x800-byte
header (type, size, sectors, param, 12 still-unexplained u32 fields, a NUL-terminated original
path, then a byte tail filling out the rest of the sector), optionally followed by a payload. The
chain ends at a sentinel chunk whose type word is 0xFFFFFFFF.

The header tail (everything after the path's NUL) is split into trailing zero padding (counted,
regenerated on pack, never stored) and real content. For the three chunk types whose whole on-disk
footprint IS the header sector (4, 9 and 10 -- see below), that content is the chunk's actual data
and is written out as that chunk's inline-data file. Type-1 chunks carry a CLUT (color palette) for
their pixel payload at a fixed header offset (0x100), sized from two header fields -- colors per
palette and palette count -- and are written out as that chunk's clut file; this fully explains
every type-1 chunk's tail in all 205 archives (docs/formats/archive.md). For every other type, or a
type-1 chunk that doesn't fit the CLUT model, any non-zero tail content is preserved as a named,
counted "residue" field -- its meaning isn't decoded, but it is never hidden as part of an opaque
raw copy.

The declared `sectors` field is NOT always the real on-disk stride: for chunk types 4, 9 and 10 the
loader always advances exactly one sector regardless of what's declared, and for type 1 (with a
real `param`, not the -1 sentinel) it advances one sector fewer than declared. See
docs/formats/archive.md for the derivation (from ROCK_NEO.EXE's own chunk-type dispatch) and the
per-type table; nothing here or there is asm, a hex dump, or game bytes (docs/legal.md).

Usage:
  mmlarc.py unpack <archive> <outdir>      split an archive into manifest.yaml + data files
  mmlarc.py pack <outdir> <archive>        rebuild an archive from manifest.yaml + data files
  mmlarc.py verify <archive>               unpack -> pack -> byte-compare one archive (in memory)
  mmlarc.py verify --all                   same, for every extract/us/disc/CDDATA/DAT/*.BIN archive
"""
import argparse
import base64
import dataclasses
import struct
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]
ARCHIVE_DIR = ROOT / "extract" / "us" / "disc" / "CDDATA" / "DAT"

HEADER_SIZE = 0x800
SENTINEL_TYPE = 0xFFFFFFFF
PATH_OFFSET = 0x40
UNKNOWN_FIELDS_OFFSET = 0x10
UNKNOWN_FIELD_COUNT = 12  # u32s at 0x10..0x3C, between `param` and the path

# Types whose declared `sectors` field is not the on-disk stride: the loader always advances
# exactly one sector for these, regardless of what's declared (docs/formats/archive.md). For these
# types the header sector IS the whole chunk -- any non-zero header tail is that chunk's own data.
ALWAYS_ONE_SECTOR_TYPES = frozenset({4, 9, 10})
# Type 1 with a real param value (not this sentinel) advances one sector fewer than declared -- the
# loader does an extra decrement of the sector counter before entering the payload-copy state.
TYPE1_NO_EXTRA_DECREMENT_PARAM = 0xFFFFFFFF

# Type-1 chunks embed a CLUT (color palette) for the payload's pixel data at a fixed header offset,
# confirmed against the type-1 handler in ROCK_NEO.EXE (vaddr 0x8001bd98): it computes the CLUT
# source pointer as header_base + 0x100 (vaddr 0x8001bedc) and reads the color count and palette
# count from header offsets 0x14 and 0x18 (vaddr 0x8001be24/0x8001be28) before passing all three to
# func_8007D2F0 (vaddr 0x8001bed8). Confirmed byte-exact against all 1851 type-1 chunks in the 205
# archives: docs/formats/archive.md.
TYPE1_CLUT_OFFSET = 0x100
TYPE1_CLUT_COLORS_FIELD = 1    # unknown_fields index for header offset 0x14: CLUT colors per palette
TYPE1_CLUT_PALETTES_FIELD = 2  # unknown_fields index for header offset 0x18: number of palettes


@dataclasses.dataclass
class ChunkHeader:
    type: int
    size: int
    sectors: int
    param: int
    unknown_fields: list  # 12 x u32, offsets 0x10..0x3C
    path: str             # decoded latin-1 (byte-preserving), no trailing NUL
    tail_content: bytes   # header tail bytes with trailing zero padding stripped off
    tail_padding: int     # count of trailing zero bytes stripped from the tail


def parse_header(data: bytes, off: int) -> ChunkHeader:
    """Parse the 0x800-byte chunk header at file offset `off`."""
    ctype, size, sectors, param = struct.unpack_from("<IIII", data, off)
    unknown_fields = list(struct.unpack_from(f"<{UNKNOWN_FIELD_COUNT}I", data, off + UNKNOWN_FIELDS_OFFSET))
    path_region = data[off + PATH_OFFSET : off + HEADER_SIZE]
    nul = path_region.find(b"\0")
    if nul == -1:
        raise ValueError(f"chunk header at offset {off:#x} has no NUL-terminated path in its path region")
    path = path_region[:nul].decode("latin-1")
    tail = path_region[nul + 1 :]
    content = tail.rstrip(b"\0")
    return ChunkHeader(type=ctype, size=size, sectors=sectors, param=param, unknown_fields=unknown_fields,
                        path=path, tail_content=content, tail_padding=len(tail) - len(content))


def build_header(h: ChunkHeader) -> bytes:
    """Regenerate the 0x800-byte chunk header from its parsed fields (never a raw copy)."""
    if len(h.unknown_fields) != UNKNOWN_FIELD_COUNT:
        raise ValueError(f"expected {UNKNOWN_FIELD_COUNT} unknown fields, got {len(h.unknown_fields)}")
    path_bytes = h.path.encode("latin-1") + b"\0"
    tail = h.tail_content + b"\0" * h.tail_padding
    total = PATH_OFFSET + len(path_bytes) + len(tail)
    if total != HEADER_SIZE:
        raise ValueError(f"header field lengths don't sum to {HEADER_SIZE:#x}: got {total:#x}")
    buf = bytearray(HEADER_SIZE)
    struct.pack_into("<IIII", buf, 0, h.type, h.size, h.sectors, h.param)
    struct.pack_into(f"<{UNKNOWN_FIELD_COUNT}I", buf, UNKNOWN_FIELDS_OFFSET, *h.unknown_fields)
    buf[PATH_OFFSET : PATH_OFFSET + len(path_bytes)] = path_bytes
    buf[PATH_OFFSET + len(path_bytes) :] = tail
    return bytes(buf)


def stride_sectors(h) -> int:
    """Sectors this chunk occupies on disk, header included -- from the loader's own chunk-type
    dispatch, not always equal to the declared `sectors` field. See docs/formats/archive.md.
    Accepts anything with `.type`, `.sectors` and `.param` attributes (a ChunkHeader, or a manifest
    entry read back via SimpleNamespace-style access)."""
    if h.type in ALWAYS_ONE_SECTOR_TYPES:
        return 1
    if h.type == 1 and h.param != TYPE1_NO_EXTRA_DECREMENT_PARAM:
        return h.sectors - 1
    return h.sectors


@dataclasses.dataclass
class Chunk:
    offset: int
    header: ChunkHeader
    payload: bytes  # raw bytes between the header and the next chunk; b"" when the stride is 1 sector


def walk_archive(data: bytes) -> list:
    """Split `data` into chunks, ending at (and including) the 0xFFFFFFFF sentinel chunk."""
    chunks = []
    off = 0
    n = len(data)
    while True:
        if off + HEADER_SIZE > n:
            raise ValueError(f"truncated chunk header at offset {off:#x} ({n - off} bytes left)")
        header = parse_header(data, off)
        if header.type == SENTINEL_TYPE:
            end = off + HEADER_SIZE
            chunks.append(Chunk(offset=off, header=header, payload=b""))
            if end != n:
                raise ValueError(f"{n - end} unexplained bytes after the sentinel chunk at {off:#x}")
            return chunks
        stride = stride_sectors(header)
        if stride <= 0:
            raise ValueError(f"chunk at offset {off:#x} (type {header.type}) has non-positive stride "
                              f"{stride} (declared sectors {header.sectors})")
        end = off + stride * HEADER_SIZE
        if end > n:
            raise ValueError(f"chunk at offset {off:#x} overruns the archive (needs {end:#x}, have {n:#x})")
        chunks.append(Chunk(offset=off, header=header, payload=data[off + HEADER_SIZE : end]))
        off = end


def _chunk_filename(index: int, kind: str = "") -> str:
    suffix = f"_{kind}" if kind else ""
    return f"chunk_{index:04d}{suffix}.bin"


def _type1_clut(data: bytes, chunk: "Chunk") -> bytes:
    """The CLUT bytes for a type-1 chunk if the fixed-offset model applies cleanly (every byte
    between the path and the CLUT, and between the CLUT and the end of the header, is zero), else
    None -- callers must fall back to treating the tail as generic residue in that case."""
    h = chunk.header
    colors = h.unknown_fields[TYPE1_CLUT_COLORS_FIELD]
    palettes = h.unknown_fields[TYPE1_CLUT_PALETTES_FIELD]
    clut_len = colors * palettes * 2
    header_start = chunk.offset
    header_end = header_start + HEADER_SIZE
    clut_start = header_start + TYPE1_CLUT_OFFSET
    clut_end = clut_start + clut_len
    if clut_end > header_end:
        return None
    path_end = header_start + PATH_OFFSET + len(h.path.encode("latin-1")) + 1
    lead = data[path_end:clut_start]
    trail = data[clut_end:header_end]
    if any(lead) or any(trail):
        return None
    return data[clut_start:clut_end]


def build_manifest(data: bytes) -> tuple:
    """Parse an archive into (manifest_dict, data_files) entirely in memory. `data_files` maps
    each file name referenced by the manifest (a payload_file, inline_data_file or clut_file) to
    its raw bytes."""
    chunks = walk_archive(data)
    data_files = {}
    manifest_chunks = []
    for i, chunk in enumerate(chunks):
        h = chunk.header
        entry = {
            "index": i, "offset": chunk.offset, "type": h.type, "size": h.size, "sectors": h.sectors,
            "param": h.param, "unknown_fields": h.unknown_fields, "path": h.path,
            "tail_padding": h.tail_padding,
            "residue_b64": "", "residue_size": 0,
            "payload_file": None, "payload_size": 0,
            "inline_data_file": None, "inline_data_size": 0,
            "clut_modeled": False, "clut_file": None, "clut_size": 0,
        }
        clut_modeled = False
        if h.type == 1:
            clut_bytes = _type1_clut(data, chunk)
            if clut_bytes is not None:
                clut_modeled = True
                entry["clut_modeled"] = True
                entry["tail_padding"] = HEADER_SIZE - TYPE1_CLUT_OFFSET - len(clut_bytes)
                if clut_bytes:
                    fname = _chunk_filename(i, "clut")
                    data_files[fname] = clut_bytes
                    entry["clut_file"] = fname
                    entry["clut_size"] = len(clut_bytes)
        if h.type in ALWAYS_ONE_SECTOR_TYPES:
            # The header sector is the whole chunk: any tail content is this chunk's real data
            # (e.g. an embedded palette), not unexplained residue.
            if h.tail_content:
                fname = _chunk_filename(i)
                data_files[fname] = h.tail_content
                entry["inline_data_file"] = fname
                entry["inline_data_size"] = len(h.tail_content)
        else:
            if not clut_modeled and h.tail_content:
                entry["residue_b64"] = base64.b64encode(h.tail_content).decode("ascii")
                entry["residue_size"] = len(h.tail_content)
            if chunk.payload:
                fname = _chunk_filename(i)
                data_files[fname] = chunk.payload
                entry["payload_file"] = fname
                entry["payload_size"] = len(chunk.payload)
        manifest_chunks.append(entry)
    manifest = {"chunk_count": len(chunks), "archive_size": len(data), "chunks": manifest_chunks}
    return manifest, data_files


@dataclasses.dataclass
class _HeaderStub:
    """Just enough of a ChunkHeader for stride_sectors(), built straight from a manifest entry."""
    type: int
    sectors: int
    param: int


def validate_manifest(manifest: dict, data_files: dict) -> None:
    """Check a manifest is internally consistent and describes exactly the chain `walk_archive`
    would itself accept, before any bytes are written: sequential offsets/indices, payload sizes
    matching the type's real stride, referenced data files present with matching sizes, and exactly
    one sentinel chunk as the last entry."""
    chunks = manifest["chunks"]
    if manifest["chunk_count"] != len(chunks):
        raise ValueError(f"chunk_count {manifest['chunk_count']} declares {manifest['chunk_count']} "
                          f"chunks but {len(chunks)} are listed")
    if not chunks:
        raise ValueError("manifest has no chunks (must end in a sentinel chunk)")

    offset = 0
    for i, entry in enumerate(chunks):
        if entry["index"] != i:
            raise ValueError(f"chunk entries out of order: entry {i} has index {entry['index']}")
        if entry["offset"] != offset:
            raise ValueError(f"chunk {i}: offset {entry['offset']:#x} != expected {offset:#x}")
        is_last = i == len(chunks) - 1

        if entry["type"] == SENTINEL_TYPE:
            if not is_last:
                raise ValueError(f"chunk {i}: sentinel chunk (type {SENTINEL_TYPE:#x}) is not the last entry")
            if entry["payload_file"] is not None or entry["inline_data_file"] is not None:
                raise ValueError(f"chunk {i}: sentinel chunk must not have a payload")
            if entry["clut_modeled"] or entry["clut_file"] is not None:
                raise ValueError(f"chunk {i}: sentinel chunk must not have a CLUT")
            offset += HEADER_SIZE
            continue

        if is_last:
            raise ValueError(f"chunk {i}: last chunk must be the {SENTINEL_TYPE:#x} sentinel, "
                              f"got type {entry['type']}")

        stride = stride_sectors(_HeaderStub(type=entry["type"], sectors=entry["sectors"], param=entry["param"]))
        if stride <= 0:
            raise ValueError(f"chunk {i}: non-positive stride {stride} (declared sectors {entry['sectors']})")
        expected_payload_size = stride * HEADER_SIZE - HEADER_SIZE

        if entry["type"] in ALWAYS_ONE_SECTOR_TYPES:
            if entry["payload_file"] is not None:
                raise ValueError(f"chunk {i}: type {entry['type']} always occupies one sector and must not "
                                  f"have a payload_file")
        else:
            if entry["payload_size"] != expected_payload_size:
                raise ValueError(f"chunk {i}: payload_size {entry['payload_size']} != stride-implied "
                                  f"{expected_payload_size} (type {entry['type']}, stride {stride} sectors)")
            if entry["payload_size"] > 0 and entry["payload_file"] is None:
                raise ValueError(f"chunk {i}: payload_size {entry['payload_size']} but no payload_file")
            if entry["payload_file"] is not None:
                _check_data_file(data_files, entry["payload_file"], entry["payload_size"], i, "payload")

        if entry["inline_data_file"] is not None:
            if entry["type"] not in ALWAYS_ONE_SECTOR_TYPES:
                raise ValueError(f"chunk {i}: inline_data_file is only valid for types "
                                  f"{sorted(ALWAYS_ONE_SECTOR_TYPES)}, got type {entry['type']}")
            _check_data_file(data_files, entry["inline_data_file"], entry["inline_data_size"], i, "inline data")

        if entry["clut_modeled"] or entry["clut_file"] is not None or entry["clut_size"]:
            if entry["type"] != 1:
                raise ValueError(f"chunk {i}: clut_modeled/clut_file/clut_size is only valid for "
                                  f"type 1, got type {entry['type']}")
            if not entry["clut_modeled"]:
                raise ValueError(f"chunk {i}: clut_file/clut_size set without clut_modeled")
            colors = entry["unknown_fields"][TYPE1_CLUT_COLORS_FIELD]
            palettes = entry["unknown_fields"][TYPE1_CLUT_PALETTES_FIELD]
            expected_clut_size = colors * palettes * 2
            if entry["clut_size"] != expected_clut_size:
                raise ValueError(f"chunk {i}: clut_size {entry['clut_size']} != colors*palettes*2 "
                                  f"{expected_clut_size} (colors={colors}, palettes={palettes})")
            expected_tail_padding = HEADER_SIZE - TYPE1_CLUT_OFFSET - expected_clut_size
            if entry["tail_padding"] != expected_tail_padding:
                raise ValueError(f"chunk {i}: tail_padding {entry['tail_padding']} != CLUT-implied "
                                  f"{expected_tail_padding}")
            if entry["clut_file"] is not None:
                _check_data_file(data_files, entry["clut_file"], entry["clut_size"], i, "clut")
            elif entry["clut_size"]:
                raise ValueError(f"chunk {i}: clut_size {entry['clut_size']} but no clut_file")
            if entry["residue_b64"]:
                raise ValueError(f"chunk {i}: clut_modeled chunk must not also carry residue_b64")

        offset += stride * HEADER_SIZE

    if manifest["archive_size"] != offset:
        raise ValueError(f"archive_size {manifest['archive_size']:#x} != computed {offset:#x}")


def _check_data_file(data_files: dict, name: str, expected_size: int, index: int, kind: str) -> None:
    if name not in data_files:
        raise ValueError(f"chunk {index}: {kind} file {name!r} is missing")
    actual_size = len(data_files[name])
    if actual_size != expected_size:
        raise ValueError(f"chunk {index}: {kind} file {name!r} is {actual_size} bytes, manifest says "
                          f"{expected_size}")


def pack_manifest(manifest: dict, data_files: dict) -> bytes:
    """Rebuild archive bytes from a manifest dict and its data files, entirely in memory. Validates
    the manifest first so a malformed one is rejected instead of silently producing an archive
    `walk_archive` itself would refuse to read back."""
    validate_manifest(manifest, data_files)
    parts = []
    for entry in manifest["chunks"]:
        if entry["type"] in ALWAYS_ONE_SECTOR_TYPES and entry["inline_data_file"] is not None:
            tail_content = data_files[entry["inline_data_file"]]
        elif entry["clut_modeled"]:
            clut_bytes = data_files[entry["clut_file"]] if entry["clut_file"] is not None else b""
            path_bytes_len = len(entry["path"].encode("latin-1")) + 1
            lead_len = TYPE1_CLUT_OFFSET - PATH_OFFSET - path_bytes_len
            tail_content = b"\0" * lead_len + clut_bytes
        elif entry["residue_b64"]:
            tail_content = base64.b64decode(entry["residue_b64"])
        else:
            tail_content = b""
        header = ChunkHeader(type=entry["type"], size=entry["size"], sectors=entry["sectors"],
                              param=entry["param"], unknown_fields=list(entry["unknown_fields"]),
                              path=entry["path"], tail_content=tail_content, tail_padding=entry["tail_padding"])
        parts.append(build_header(header))
        if entry["payload_file"] is not None:
            parts.append(data_files[entry["payload_file"]])
    return b"".join(parts)


def unpack_archive(data: bytes, outdir: Path) -> dict:
    """Unpack `data` into `outdir`: a manifest.yaml plus one data file per chunk that has payload
    or inline data. Returns the manifest dict written."""
    manifest, data_files = build_manifest(data)
    outdir.mkdir(parents=True, exist_ok=True)
    for name, content in data_files.items():
        (outdir / name).write_bytes(content)
    (outdir / "manifest.yaml").write_text(yaml.safe_dump(manifest, sort_keys=False))
    return manifest


def pack_archive(outdir: Path) -> bytes:
    """Rebuild archive bytes from `outdir`'s manifest.yaml and data files."""
    manifest = yaml.safe_load((outdir / "manifest.yaml").read_text())
    data_files = {}
    for entry in manifest["chunks"]:
        for key in ("payload_file", "inline_data_file", "clut_file"):
            name = entry.get(key)
            if name is not None and name not in data_files:
                data_files[name] = (outdir / name).read_bytes()
    return pack_manifest(manifest, data_files)


def _chunk_at(chunks: list, offset: int):
    for i, chunk in enumerate(chunks):
        chunk_end = chunk.offset + HEADER_SIZE + len(chunk.payload)
        if chunk.offset <= offset < chunk_end:
            return i, chunk
    return None, None


def verify_one(archive: Path) -> tuple:
    """unpack -> pack -> byte-compare one archive, entirely in memory (no temp files). Returns
    (ok, message); never raises -- I/O errors and format errors both come back as a failure."""
    try:
        original = archive.read_bytes()
    except OSError as exc:
        return False, f"error reading archive: {exc}"
    try:
        manifest, data_files = build_manifest(original)
        rebuilt = pack_manifest(manifest, data_files)
    except ValueError as exc:
        return False, f"error: {exc}"

    if rebuilt == original:
        return True, "ok"
    if len(rebuilt) != len(original):
        return False, f"size mismatch: rebuilt {len(rebuilt)} bytes, original {len(original)} bytes"
    first_diff = next(i for i in range(len(original)) if original[i] != rebuilt[i])
    chunks = walk_archive(original)
    index, chunk = _chunk_at(chunks, first_diff)
    where = f"chunk {index} (type {chunk.header.type}, offset {chunk.offset:#x})" if chunk else "unknown chunk"
    return False, f"byte mismatch at offset {first_diff:#x} in {where}"


def cmd_unpack(args):
    archive = Path(args.archive)
    outdir = Path(args.outdir)
    manifest = unpack_archive(archive.read_bytes(), outdir)
    print(f"unpacked {archive} -> {outdir} ({manifest['chunk_count']} chunks)")


def cmd_pack(args):
    outdir = Path(args.outdir)
    archive = Path(args.archive)
    data = pack_archive(outdir)
    archive.write_bytes(data)
    print(f"packed {outdir} -> {archive} ({len(data)} bytes)")


def cmd_verify(args):
    if args.all:
        archives = sorted(ARCHIVE_DIR.glob("*.BIN"))
        if not archives:
            print(f"verify: no archives found under {ARCHIVE_DIR} (run `make extract`)", file=sys.stderr)
            return 1
    else:
        if not args.archive:
            print("verify: give an archive path or --all", file=sys.stderr)
            return 1
        archives = [Path(args.archive)]

    failures = []
    for archive in archives:
        ok, message = verify_one(archive)
        print(f"[{'PASS' if ok else 'FAIL'}] {archive.name}: {message}")
        if not ok:
            failures.append(archive.name)

    print(f"verify: {len(archives) - len(failures)}/{len(archives)} archives round-trip byte-identically")
    if failures:
        print(f"verify: failures: {', '.join(failures)}", file=sys.stderr)
        return 1
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="command", required=True)

    p_unpack = sub.add_parser("unpack", help="split an archive into a manifest + data files")
    p_unpack.add_argument("archive")
    p_unpack.add_argument("outdir")
    p_unpack.set_defaults(func=cmd_unpack)

    p_pack = sub.add_parser("pack", help="rebuild an archive from a manifest + data files")
    p_pack.add_argument("outdir")
    p_pack.add_argument("archive")
    p_pack.set_defaults(func=cmd_pack)

    p_verify = sub.add_parser("verify", help="unpack -> pack -> byte-compare (in memory)")
    p_verify.add_argument("archive", nargs="?", help="a single archive path")
    p_verify.add_argument("--all", action="store_true", help="verify every extract/us/disc/CDDATA/DAT/*.BIN")
    p_verify.set_defaults(func=cmd_verify)

    args = ap.parse_args()
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
