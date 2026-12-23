"""Invented message tables and tiles only."""
import struct
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import glyph_census as census  # noqa: E402


@pytest.mark.parametrize("pointers", [False, True])
def test_overlay_table(pointers):
    base = 0x12340000
    first = bytes([0x8C, 0x54, 0, 9, 0, 4, 3, 0x56, 0xD5, 1, 0x57])
    table = (struct.pack("<II", base + 8, base + 8 + len(first)) if pointers
             else struct.pack("<HH", 4, 4 + len(first)))
    data = table + first + bytes([0x91])
    span = len(table), len(table) + len(first)
    assert span in census.overlay_spans(data, base)
    a, b = span
    assert census.walk(data[a:b], {0x8C: 7}) == ([7], [132])


def test_subcommand_and_choices():
    script = bytes([0x93, 2, 0x54, 0x96, 0x55, 0, 0x97, 0, 0x56, 0x57])
    assert census.walk(script, {0x9302: 3, 0x96: 3}) == ([9], [])


@pytest.mark.parametrize("bad", [[0xFE], [0x93], [0xD5, 2, 1], [0x54, 0x8C]])
def test_fail_closed(bad):
    with pytest.raises(ValueError):
        census.walk(bytes(bad), {0x8C: 7})


def test_tiles_and_search():
    payload = b"".join(bytes([value]) * 2048 for value in (0x21, 0x43, 0x65, 0x87))
    image = census.pixels(payload, 64, 64, 4)
    assert image[126:130] == bytes([1, 2, 3, 4])
    assert image[32 * 256 + 126:32 * 256 + 130] == bytes([5, 6, 7, 8])
    pattern = census.cell(image, 256, 121, 24)
    assert list(census.matches(image, 256, pattern)) == [(121, 24)]
    assert list(census.matches(image, 256, census.cell(image, 256, 250, 24))) == []


def test_texts_fails_closed_on_unparsed_span():
    assert census.texts([bytes([0x54, 0x55])], {})["texts"] == 1
    with pytest.raises(ValueError, match=r"1 unparsed text\(s\)"):
        census.texts([bytes([0x54]), bytes([0xFE])], {})
    assert census.texts([bytes([0x54]), bytes([0xFE])], {}, allowed_unparsed=(1,))["allowed_unparsed"] == 1
