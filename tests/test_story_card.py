"""Survey saves: synthetic card bytes, save-layout boundaries and flag side effects."""
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import story_card as sc


def card():
    c = bytearray(131072)
    c[128] = 0x51
    c[138:138 + 19] = b"BASLUS-00603-DASH01"
    # Checksum seeds and untouched payload are nonzero; no disc-derived data.
    image = bytearray((i * 13 + 7) & 255 for i in range(sc.sums.IMAGE))
    image[0x380:0x480] = bytes(256)
    image[0x208:0x22C] = bytes(36)
    c[8192:8192 + len(image)] = sc.sums.seal(image)
    return bytes(c)


def test_saved_fields_and_card_envelope():
    before = card()
    after = sc.forge(before, chapter=8, sets=(0, 7, 8, 2047), player=((0x172, 3),))
    assert after[:8192] == before[:8192]
    assert after[8192 + sc.sums.IMAGE:] == before[8192 + sc.sums.IMAGE:]
    assert after[8192 + 0x196:8192 + 0x198] == bytes((8, 8))
    # Continue replaces current chapter with pending chapter before dispatch.
    assert after[8192 + 0x197] == 8
    assert after[8192 + 0x1DA] == 3
    assert after[8192 + 0x380:8192 + 0x382] == b"\x81\x80"
    assert after[8192 + 0x47F] == 1
    assert sc.sums.check_card(after)[0][1] == []
    allowed = {0x196, 0x197, 0x1DA, 0x380, 0x381, 0x47F}
    allowed.update(i * 4 + b for i in sc.sums.expected(sc.sums.words(before[8192:8192 + sc.sums.IMAGE])) for b in range(4))
    assert all(i - 8192 in allowed for i, (x, y) in enumerate(zip(before, after)) if x != y)


def test_inventory_and_dependent_flags():
    c = sc.forge(card(), sets=(0x500, 0x528, 0x53A, 0x53B, 0x53C, 0x540, 0x558, 0x2A, 0x51), player=((0x16C, 1),))
    im = c[8192:8192 + sc.sums.IMAGE]
    assert im[0x20C] == 1
    assert im[0x1D6] == 3
    for f in (0x580, 0x581, 0x582, 0x587, 0x5C1, 0x5C2, 0x5C3, 0x5BA, 0x588, 0x589, 0x5C0, 0x5D8):
        assert sc.flag_value(im, f), hex(f)
    assert not sc.flag_value(im, 0x5BB) and not sc.flag_value(im, 0x5BC)
    c2 = sc.forge(c, clears=(0x500,))
    assert c2[8192 + 0x20C] == 0
    assert not sc.flag_value(c2[8192:8192 + sc.sums.IMAGE], 0x500)
    assert sc.flag_value(c2[8192:8192 + sc.sums.IMAGE], 0x580)  # game's clear is not recursive


@pytest.mark.parametrize("kw", [{"chapter": 128}, {"sets": (-1,)}, {"sets": (2048,)},
                                     {"sets": (1,), "clears": (1,)}, {"player": ((0x14, 3),)},
                                     {"player": ((0x172, 256),)}])
def test_reject_invalid_edits(kw):
    with pytest.raises(ValueError):
        sc.forge(card(), **kw)


def test_reject_corruption_and_ambiguous_entry():
    c = bytearray(card())
    c[8192 + 0x194] ^= 1
    with pytest.raises(ValueError, match="invalid checksums"):
        sc.forge(c, chapter=4)
    c = bytearray(card())
    c[256:384] = c[128:256]
    with pytest.raises(ValueError, match="exactly one"):
        sc.forge(c, chapter=4)


def test_cli_confinement_and_no_overwrite(tmp_path, monkeypatch):
    monkeypatch.setattr(sc, "ROOT", tmp_path)
    src = tmp_path / "input.mcd"
    src.write_bytes(card())
    out = tmp_path / "build" / "new.mcd"
    assert sc.main([str(src), str(out), "--chapter", "8"]) == 0
    before = out.read_bytes()
    assert sc.main([str(src), str(out), "--chapter", "9"]) == 2
    assert out.read_bytes() == before
    assert sc.main([str(src), str(tmp_path / "outside.mcd")]) == 2
    (tmp_path / "build" / "link").symlink_to(tmp_path, target_is_directory=True)
    assert sc.main([str(src), str(tmp_path / "build/link/no.mcd")]) == 2
