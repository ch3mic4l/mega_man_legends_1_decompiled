"""Synthetic loaded geometry: aliases, branch selection, wrapping and bounds."""
import struct
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import stage_collision as sc


def fixture():
    ram, scratch = bytearray(0x200000), bytearray(0x50)
    struct.pack_into("<4BI", ram, 0x100, 63, 64, 2, 1, 0xA0000200)
    struct.pack_into("<2h", ram, 0x200, 1, -256)
    struct.pack_into("<I", scratch, 0x4C, 0x80000300)
    struct.pack_into("<4HI", ram, 0x30C, 65500, 65530, 100, 1, 0xA0000400)
    struct.pack_into("<3I", ram, 0x400, 0, 0x80000500, 0x80000600)
    struct.pack_into("<4HIi", ram, 0x500, 0, 100, 10, 30, 0xA0000700, 2)
    struct.pack_into("<8H", ram, 0x700, 65500, 30, 0x201, 0x8000, 0, 40, 0xE, 0)
    return ram, scratch


def test_geometry_and_alternate_chain():
    ram, scratch = fixture()
    out = sc.decode(ram, scratch, 0x80000100)
    assert out["bounds"] == (-512, 0, 2, 1)
    assert len(out["boxes"]) == 1
    box = out["boxes"][0]
    assert box["box"] == (-36, 64, 110, 130)
    assert box["parts"] == [(-42, 24, 0x201, 0x8000), (-6, 34, 0xE, 0)]
    assert sc.decode(ram, scratch, 0x100, (100, 200, 0, 200))["boxes"] == []
    struct.pack_into("<H", ram, 0x312, 0)
    assert sc.decode(ram, scratch, 0x100)["boxes"] == []


def test_reject_bad_size_pointer_and_count():
    ram, scratch = fixture()
    with pytest.raises(ValueError, match="2 MiB"):
        sc.decode(ram[:-1], scratch, 0x100)
    with pytest.raises(ValueError, match="outside RAM"):
        sc.decode(ram, scratch, 0x90000000)
    struct.pack_into("<i", ram, 0x50C, 0)
    with pytest.raises(ValueError, match="part count"):
        sc.decode(ram, scratch, 0x100)
