"""R-Q3 failure code and decoder tests using invented cards and saves."""
import re
import struct
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import r4_envx_card as card  # noqa: E402


def test_displayed_failure_steps_match_console_table():
    assembly = (card.ROOT / "tools/trace/r4_envx_card.S").read_text()
    procedure = (card.ROOT / "docs/sound-d9-reverb.md").read_text().split(
        "### R-Q3 on a console with a USB memory card adapter", 1
    )[1]
    expected = [
        ("read_request", "Raw read request rejected"),
        ("wait", "Raw read did not finish ready"),
        ("new_card", "Raw read failed with BIOS NEW"),
        ("sector_xor", "Sector checksum failed"),
        ("header", "Invalid card header"),
        ("entry_status", "Invalid directory entry status"),
        ("entry_link", "Invalid directory link"),
        ("exists", "Test save already present"),
        ("remap", "Broken-sector remapping present"),
        ("overlap", "Allocated entry links to a free block"),
        ("full", "Card full"),
        ("create", "Create-only open failed"),
        ("close_write", "Close after write failed"),
        ("write", "Wrong write length"),
        ("reopen", "Read-only open failed"),
        ("close_read", "Close after read failed"),
        ("read", "Wrong read length"),
        ("compare", "Read-back differs from save buffer"),
    ]
    assembly_codes = re.findall(r"^\s+failure fail_(\w+),\s+0x([\da-f]{2}),", assembly, re.M)
    doc_codes = re.findall(r"^\s*\| `0x([\da-f]{2})` \| ([^|]+?) \|", procedure, re.M)
    assert sorted(assembly_codes, key=lambda pair: pair[1]) == [
        (site, f"{code:02x}") for code, (site, _) in enumerate(expected, 1)
    ]
    assert doc_codes == [
        (f"{code:02x}", meaning) for code, (_, meaning) in enumerate(expected, 1)
    ]


def rows_for(late_envx):
    # The retail BIOS can leave ENDX set before this guest issues KON.
    return [(0xffff, 1, 0)] + [
        (offset * 96, int(offset >= 36), 0x3fff if 8 <= offset < 60 else late_envx if offset >= 60 else 0)
        for offset in range(0, 129, 4)
    ] + [(512 * 96, 1, late_envx)]


def make_block(rows):
    block = bytearray(8192)
    block[:4] = b"SC\x11\x01"
    table = b"".join(struct.pack("<HHH", *row) for row in rows)
    struct.pack_into("<4sHHI", block, 0x100, b"RENV", 1, 35, sum(table))
    block[0x10c:0x10c + len(table)] = table
    return block


def make_entry(name):
    entry = bytearray(128)
    struct.pack_into("<IIH", entry, 0, 0x51, 8192, 0xffff)
    entry[10:10 + len(name)] = name
    return entry


def make_export(kind, block, name=b"MMLR4ENVX"):
    if kind == "mcs":
        return make_entry(name) + block
    if kind == "psv":
        header = bytearray(0x84)
        header[:4] = b"\0VSP"
        header[0x3c] = 1
        struct.pack_into("<II", header, 0x40, 8192, 0x84)
        header[0x64:0x64 + len(name)] = name
        return header + block

    data = bytearray(131072)
    data[:2] = b"MC"
    data[128:256] = make_entry(b"TESTDUMMY")
    data[8192:8209] = b"OTHER SAVE SECRET"
    data[256:384] = make_entry(name)
    data[16384:24576] = block
    if kind == "gme":
        return b"123-456-STD".ljust(3904, b"\0") + data
    if kind == "vgs":
        return b"VgsM".ljust(64, b"\0") + data
    return data


@pytest.mark.parametrize("kind", ["raw", "gme", "vgs", "mcs", "psv"])
def test_supported_container_and_nonzero_verdict(kind, tmp_path, capsys):
    source = tmp_path / "export.bin"  # signature and size, independent of extension
    data = make_export(kind, make_block(rows_for(0x3fff)))
    source.write_bytes(data)

    assert card.main(["decode", str(source)]) == 0

    out, err = capsys.readouterr()
    assert "First ENDX set: +36" in out
    assert "Last nonzero ENVX: +512" in out
    assert "First subsequent zero: unobserved" in out
    assert "+512 row: +512 (49152 ticks, ENDX 1, ENVX 0x3fff)" in out
    assert "matches Redux (nonzero)" in out
    assert "OTHER SAVE SECRET" not in out + err
    assert source.read_bytes() == data


def test_zero_verdict(capsys):
    card.print_verdict(rows_for(0))
    out = capsys.readouterr().out
    assert "Last nonzero ENVX: +56" in out
    assert "First subsequent zero: +60" in out
    assert "matches Mednafen/DuckStation/psx-spx (zero)" in out


@pytest.mark.parametrize("late_envx", [0, 0x3fff])
def test_stale_endx_at_kon_keeps_the_verdict(late_envx, capsys):
    rows = rows_for(late_envx)
    rows[1] = (1, 0, 0)
    card.print_verdict(rows)
    control = capsys.readouterr().out.splitlines()

    rows[1] = (1, 1, 0)
    card.print_verdict(rows)
    stale = capsys.readouterr().out.splitlines()

    assert stale[-5:] == control[-5:]
    assert stale[-5].startswith("First ENDX set: +36")
    assert stale[-1].startswith("matches ")


@pytest.mark.parametrize(
    ("rows", "reason"),
    [
        ([(ticks, 1, envx) for ticks, _, envx in rows_for(0)], "ENDX never cleared after KON"),
        ([(ticks, 0, envx) for ticks, _, envx in rows_for(0)], "ENDX transition"),
        ([(ticks, endx, 0) for ticks, endx, _ in rows_for(0)], "active ENVX interval"),
        ([(ticks + 3, endx, envx) for ticks, endx, envx in rows_for(0)], "timer schedule"),
    ],
)
def test_inconclusive_verdict(rows, reason, capsys):
    card.print_verdict(rows)
    out = capsys.readouterr().out
    assert "inconclusive" in out and reason in out


@pytest.mark.parametrize("problem", ["checksum", "magic", "missing", "unknown"])
def test_decoder_errors(problem, tmp_path, capsys):
    block = make_block(rows_for(0))
    name = b"MMLR4ENVX"
    if problem == "checksum":
        block[0x10c] ^= 1
        expected = "table checksum mismatch"
    elif problem == "magic":
        block[0x100] ^= 1
        expected = "invalid MMLR4ENVX magic"
    elif problem == "missing":
        name = b"MMLR4ENVX_OLD"
        expected = "MMLR4ENVX save is missing"
    else:
        expected = "unknown format, send the file to the orchestrator"
    source = tmp_path / "export.mcr"
    source.write_bytes(bytes(131072) if problem == "unknown" else make_export("raw", block, name))
    assert card.main(["decode", str(source)]) == 2
    out, err = capsys.readouterr()
    assert not out and expected in err


def test_missing_disc_extract(tmp_path):
    with pytest.raises(ValueError, match=r"need license sectors in extract/us.*make extract"):
        card.build_disc(tmp_path)
    assert not (tmp_path / "build").exists()
