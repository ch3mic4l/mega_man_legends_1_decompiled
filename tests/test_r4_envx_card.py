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
        ("new_card", "BIOS NEW event seen after raw read"),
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
        ("open_event", "BIOS NEW event could not be opened"),
        ("spu_transfer", "SPU transfer timed out"),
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


def make_block(rows, upload=None):
    block = bytearray(8192)
    block[:4] = b"SC\x11\x01"
    version, row_format = (1, "<HHH") if upload is None else (2, "<IHH")
    payload = b"".join(struct.pack(row_format, *row) for row in rows)
    if upload is not None:
        payload += struct.pack("<HHH32s", *upload)
    struct.pack_into("<4sHHI", block, 0x100, b"RENV", version, len(rows), sum(payload))
    block[0x10c:0x10c + len(payload)] = payload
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


def test_legacy_console_numbers_decode(capsys, tmp_path):
    # Transcribed from the 2026-11-28 SCPH-7001 text report.
    ticks = (
        384, 768, 1153, 1536, 1920, 2304, 2688, 3072, 3456, 3840, 4224,
        4609, 4992, 5376, 5760, 6144, 6528, 6912, 7296, 7680, 8065, 8448,
        8832, 9216, 9600, 9984, 10368, 10752, 11136, 11521, 11904, 12288,
        49152,
    )
    rows = [(65535, 1, 0), (1, 1, 0), (ticks[0], 0, 0x7fff)]
    rows += [(tick, 0, 0x3fff) for tick in ticks[1:]]
    source = tmp_path / "console-numbers.mcs"
    source.write_bytes(make_export("mcs", make_block(rows)))

    assert card.main(["decode", str(source)]) == 0
    out = capsys.readouterr().out
    table = [line.split() for line in out.splitlines()[1:36]]
    assert [(int(tick), int(endx), int(envx, 16)) for _, tick, endx, envx in table] == rows
    assert out.splitlines()[-5:] == [
        "First ENDX set: unobserved",
        "Last nonzero ENVX: +512 (49152 ticks, ENDX 0, ENVX 0x3fff)",
        "First subsequent zero: unobserved",
        "+512 row: +512 (49152 ticks, ENDX 0, ENVX 0x3fff)",
        "inconclusive (missing or unstable ENDX transition)",
    ]


def test_layout_2_console_numbers_decode(capsys, tmp_path):
    # Transcribed timer and register values from the disc v3 SCPH-7001 decode.
    ticks = (
        384, 768, 1152, 1537, 1921, 2304, 2688, 3072, 3456, 3840, 4224,
        4608, 4992, 5377, 5761, 6144, 6528, 6912, 7296, 7680, 8064, 8448,
        8832, 9217, 9601, 9984, 10368, 10752, 11136, 11520, 11904, 12288,
        24576, 49152, 73728, 98304, 122880, 147456, 172032, 196608,
    )
    offsets = [-1, *range(0, 129, 4), *range(256, 2049, 256)]
    rows = [(0xffffffff, 1, 0), (1, 1, 0), (ticks[0], 0, 0x7fff)]
    rows.extend((tick, int(offset >= 60), 0x3fff if offset < 60 else 0)
                for offset, tick in zip(offsets[3:], ticks[1:], strict=True))
    upload = (0xc010, 0x0010, 1, card.EXPECTED_ADPCM)
    source = tmp_path / "console-layout-2.mcs"
    source.write_bytes(make_export("mcs", make_block(rows, upload)))

    assert card.main(["decode", str(source)]) == 0
    lines = capsys.readouterr().out.splitlines()
    assert lines[0] == "After upload: SPUCNT 0xc010, SPUSTAT 0x0010"
    assert lines[1] == f"SPU RAM readback: MATCH ({card.EXPECTED_ADPCM.hex(' ')})"
    table = [line.split() for line in lines[3:45]]
    assert [(int(offset), int(tick), int(endx), int(envx, 16))
            for offset, tick, endx, envx in table] == [
        (offset, *row) for offset, row in zip(offsets, rows, strict=True)
    ]
    assert lines[45:] == [
        "First ENDX set: +60 (5761 ticks, ENDX 1, ENVX 0x0000)",
        "Last nonzero ENVX: +56 (5377 ticks, ENDX 0, ENVX 0x3fff)",
        "First subsequent zero: +60 (5761 ticks, ENDX 1, ENVX 0x0000)",
        "+512 row: +512 (49152 ticks, ENDX 1, ENVX 0x0000)",
        "+2048 row: +2048 (196608 ticks, ENDX 1, ENVX 0x0000)",
        "matches Mednafen/DuckStation/psx-spx (zero)",
    ]


def v2_rows():
    return [(0xffffffff, 1, 0), *rows_for(0x3fff)[1:-1]] + [
        (offset * 96, 1, 0x3fff) for offset in range(256, 2049, 256)
    ]


@pytest.mark.parametrize("match", [True, False])
def test_v2_decode_reads_upload_and_full_timer(match, capsys, tmp_path):
    adpcm = card.EXPECTED_ADPCM if match else b"\x05" + card.EXPECTED_ADPCM[1:]
    block = make_block(v2_rows(), (0xc010, 0x0810, int(match), adpcm))
    source = tmp_path / "v2.mcs"
    source.write_bytes(make_export("mcs", block))

    assert card.main(["decode", str(source)]) == 0
    out = capsys.readouterr().out
    assert "After upload: SPUCNT 0xc010, SPUSTAT 0x0810" in out
    assert f"SPU RAM readback: {'MATCH' if match else 'MISMATCH'} ({adpcm.hex(' ')})" in out
    assert "+2048 row: +2048 (196608 ticks, ENDX 1, ENVX 0x3fff)" in out
    assert out.splitlines()[-1] == (
        "matches Redux (nonzero)" if match else "inconclusive (SPU RAM readback mismatch)"
    )


def test_v2_readback_is_checksummed_and_flag_matches_bytes():
    block = make_block(v2_rows(), (0xc010, 0x0010, 1, card.EXPECTED_ADPCM))
    last_byte = 0x10c + 42 * 8 + 6 + 31
    block[last_byte] ^= 1
    with pytest.raises(ValueError, match="checksum mismatch"):
        card.decode_save(block)

    block = make_block(v2_rows(), (0xc010, 0x0010, 0, card.EXPECTED_ADPCM))
    with pytest.raises(ValueError, match="flag disagrees"):
        card.decode_save(block)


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
