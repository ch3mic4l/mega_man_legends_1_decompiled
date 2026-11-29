#!/usr/bin/env python3
"""Build the R-Q3 PS1 boot disc or decode its memory card save."""
import argparse
import struct
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

CARD_SIZE = 128 * 1024
BLOCK_SIZE = 8192
SECTOR_SIZE = 128
SAVE_NAME = b"MMLR4ENVX"
HEADER = struct.Struct("<4sHHI")  # magic, version, rows, sum of table bytes
ROW = struct.Struct("<HHH")
OFFSETS = (-1, *range(0, 129, 4), 512)
ROOT = Path(__file__).resolve().parents[2]


def build_disc(root=ROOT):
    from redux_vram import build_guest

    extract = root / "extract/us"
    try:
        license_node = ET.parse(extract / "disc.xml").find("track/license")
        license_file = extract / license_node.attrib["file"]
        if not license_file.is_file():
            raise FileNotFoundError(license_file)
    except (OSError, AttributeError, KeyError, ET.ParseError) as exc:
        raise ValueError("need license sectors in extract/us from your own NTSC-U disc (make extract)") from exc

    mkpsxiso = root / "bin/mkpsxiso"
    if not mkpsxiso.is_file():
        raise ValueError("need pinned bin/mkpsxiso (make tools)")

    # Keep generated files, including the disc incorporating license data, in build/.
    out = root / "build/r4-envx-card"
    out.mkdir(parents=True, exist_ok=True)
    trace = root / "tools/trace"
    source = out / "guest.S"
    source.write_text(
        (trace / "r4_envx_end.S").read_text() + "\n" + (trace / "r4_envx_card.S").read_text()
    )
    build_guest(out, source, root / "tools/pc/redux/gte_player.ld", "ENVX", (),
                defsyms=("ENVX_CARD",))
    (out / "SYSTEM.CNF").write_bytes(
        b"BOOT = cdrom:\\ENVX.EXE;1\r\nTCB = 4\r\nEVENT = 16\r\nSTACK = 801FFF00\r\n"
    )
    project = ET.Element("iso_project", image_name="r4-envx-card.bin",
                         cue_sheet="r4-envx-card.cue")
    track = ET.SubElement(project, "track", type="data")
    ET.SubElement(track, "identifiers", system="PLAYSTATION", volume="MML_R4_ENVX")
    ET.SubElement(track, "license", file=str(license_file))
    directory = ET.SubElement(track, "directory_tree")
    for name, source_name in (("SYSTEM.CNF", "SYSTEM.CNF"), ("ENVX.EXE", "ENVX.exe")):
        ET.SubElement(directory, "file", name=name, source=source_name, type="data")
    ET.SubElement(directory, "dummy", sectors="1024")  # pad the very short boot track
    ET.ElementTree(project).write(out / "disc.xml")
    subprocess.run([str(mkpsxiso), "-y", "disc.xml"], cwd=out, check=True)
    return out / "r4-envx-card.cue"


def save_from_export(data):
    """Locate the named save without exposing any other save's data."""
    wrappers = ((b"", 0), (b"123-456-STD", 3904), (b"VgsM", 64))
    for magic, header_size in wrappers:
        if (len(data) == CARD_SIZE + header_size and data.startswith(magic)
                and data[header_size:header_size + 2] == b"MC"):
            card = memoryview(data)[header_size:]
            found = []
            for block in range(1, 16):
                entry = bytes(card[block * SECTOR_SIZE:(block + 1) * SECTOR_SIZE])
                if entry[:4] == b"\x51\0\0\0" and entry[10:31].split(b"\0", 1)[0] == SAVE_NAME:
                    found.append((block, entry))
            if not found:
                raise ValueError("MMLR4ENVX save is missing")
            if len(found) != 1:
                raise ValueError("duplicate MMLR4ENVX directory entries")
            block, entry = found[0]
            if struct.unpack_from("<IH", entry, 4) != (BLOCK_SIZE, 0xffff):
                raise ValueError("MMLR4ENVX directory has an invalid block count or link")
            return card[block * BLOCK_SIZE:(block + 1) * BLOCK_SIZE]

    # MCS has no container magic. Recognize a single-block directory frame
    # followed by a PS1 title frame, then require the exact save name.
    if (len(data) == SECTOR_SIZE + BLOCK_SIZE and data[:4] == b"\x51\0\0\0"
            and struct.unpack_from("<I", data, 4)[0] == BLOCK_SIZE
            and data[SECTOR_SIZE:SECTOR_SIZE + 2] == b"SC"):
        name = data[10:31]
        offset = SECTOR_SIZE
    elif (len(data) == 0x84 + BLOCK_SIZE and data.startswith(b"\0VSP")
          and struct.unpack_from("<III", data, 0x3c) == (1, BLOCK_SIZE, 0x84)):
        name = data[0x64:0x78]
        offset = 0x84
    else:
        raise ValueError("unknown format, send the file to the orchestrator")
    if name.split(b"\0", 1)[0] != SAVE_NAME:
        raise ValueError("MMLR4ENVX save is missing")
    return memoryview(data)[offset:]


def decode_rows(block):
    if bytes(block[:4]) != b"SC\x11\x01":
        raise ValueError("invalid MMLR4ENVX title frame")
    magic, version, count, checksum = HEADER.unpack_from(block, 0x100)
    if (magic, version, count) != (b"RENV", 1, len(OFFSETS)):
        raise ValueError("invalid MMLR4ENVX magic, version, or row count")
    start = 0x100 + HEADER.size
    table = block[start:start + count * ROW.size]
    if sum(table) != checksum:
        raise ValueError("MMLR4ENVX table checksum mismatch")
    return list(ROW.iter_unpack(table))


def print_verdict(rows):
    def show(index):
        if index is None:
            return "unobserved"
        ticks, endx, envx = rows[index]
        return f"{OFFSETS[index]:+d} ({ticks} ticks, ENDX {endx}, ENVX 0x{envx:04x})"

    print("offset timer_ticks ENDX ENVX")
    for offset, (ticks, endx, envx) in zip(OFFSETS, rows):
        print(f"{offset:+6d} {ticks:11d} {endx:4d} 0x{envx:04x}")

    # The first post-KON samples can still see ENDX from before KON.
    first_clear = next((i for i in range(1, len(rows)) if rows[i][1] == 0), None)
    first_endx = None
    if first_clear is not None:
        first_endx = next((i for i in range(first_clear + 1, len(rows)) if rows[i][1] == 1), None)
    last_nonzero = next((i for i in range(len(rows) - 1, 0, -1) if rows[i][2]), None)
    first_zero = last_nonzero + 1 if last_nonzero is not None and last_nonzero < len(rows) - 1 else None
    print(f"First ENDX set: {show(first_endx)}")
    print(f"Last nonzero ENVX: {show(last_nonzero)}")
    print(f"First subsequent zero: {show(first_zero)}")
    print(f"+512 row: {show(len(rows) - 1)}")

    if (rows[0][0] != 0xffff or any(endx not in (0, 1) for _, endx, _ in rows)
            or any(abs(ticks - 96 * offset) > 2
                   for offset, (ticks, _, _) in zip(OFFSETS[1:], rows[1:]))):
        verdict = "inconclusive (invalid timer schedule or ENDX bit)"
    elif first_clear is None:
        verdict = "inconclusive (ENDX never cleared after KON)"
    elif first_endx is None or any(not row[1] for row in rows[first_endx:]):
        verdict = "inconclusive (missing or unstable ENDX transition)"
    elif not any(envx for _, _, envx in rows[first_clear:first_endx]):
        verdict = "inconclusive (missing active ENVX interval before ENDX)"
    elif rows[-1][2]:
        verdict = "matches Redux (nonzero)"
    else:
        verdict = "matches Mednafen/DuckStation/psx-spx (zero)"
    print(verdict)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    subcommands = parser.add_subparsers(dest="command", required=True)
    subcommands.add_parser("build", help="build the BIN/CUE from the local disc extract")
    decode = subcommands.add_parser("decode", help="print the R-Q3 table from a card export")
    decode.add_argument("export", type=Path)
    args = parser.parse_args(argv)
    try:
        if args.command == "build":
            from redux_vram import SetupError

            try:
                print(build_disc().relative_to(ROOT))
            except SetupError as exc:
                raise ValueError(str(exc)) from exc
        else:
            with args.export.open("rb") as stream:
                data = stream.read(CARD_SIZE + 3904 + 1)
            print_verdict(decode_rows(save_from_export(data)))
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        print(f"r4-envx-card: {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
