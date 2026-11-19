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


def test_forged_title_preserves_payload_and_card_envelope():
    before = card()
    after = sc.forge(before, mark_forged=True)
    title = after[8196:8192 + 0x44].rstrip(b"\0").decode("shift_jis")
    assert title == "ＦＯＲＧＥＤ　ＳＵＲＶＥＹ"
    assert after[:8196] == before[:8196]
    allowed = set(range(4, 0x44))
    allowed.update(i * 4 + b for i in sc.sums.expected(sc.sums.words(before[8192:8192 + sc.sums.IMAGE])) for b in range(4))
    assert all(i - 8192 in allowed for i, (x, y) in enumerate(zip(before, after)) if x != y)
    assert sc.sums.check_card(after)[0][1] == []
    assert sc.forge(before) == before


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


def synthetic_table():
    # Synthetic rows (not the game's): row r's levels are (r & 7, r >> 3, 1, 2), so sums and the cap at 7 are visible.
    return bytes(b for r in range(32) for b in (0xAA, 0xBB, 0xCC, 0xDD, r & 7, r >> 3, 1, 2))


def image_of(c):
    return c[8192:8192 + sc.sums.IMAGE]


@pytest.mark.parametrize("selector", [0, 2, 0xFE, 0xFF])
def test_jump_springs_preserves_other_equipment(selector):
    before = sc.forge(card(), player=((0x16B, selector),))
    after = sc.forge(before, equipment="jump-springs")
    want = sc.forge(before, sets=(0x521,), player=((0x16B, selector | 1),))
    assert after == want
    assert sc.forge(after, equipment="jump-springs") == after
    assert not sc.flag_value(image_of(after), 0x522)
    assert sc.sums.check_card(after)[0][1] == []


def test_jump_springs_cli_needs_no_executable(tmp_path, monkeypatch):
    monkeypatch.setattr(sc, "ROOT", tmp_path)
    src = tmp_path / "input.mcd"
    src.write_bytes(card())
    out = tmp_path / "build/jump.mcd"
    assert sc.main([str(src), str(out), "--equipment", "jump-springs", "--exe", str(tmp_path / "absent.exe")]) == 0
    assert out.read_bytes() == sc.forge(src.read_bytes(), equipment="jump-springs")


def test_equipment_preset_models_the_game():
    base = bytearray(card())
    im = bytearray(image_of(base))
    im[0x1CC:0x1D0] = (80).to_bytes(2, "little") * 2   # New Game's life and maximum (Actor_stage_reset)
    base[8192:8192 + sc.sums.IMAGE] = sc.sums.seal(im)
    energy = lambda slot, level: 0x100 * slot + level                 # synthetic slot tables
    c = sc.forge(bytes(base), equipment="maingate", table=synthetic_table(), energy=energy)
    im = image_of(c)
    parts = sc.EQUIPMENT["maingate"]["parts"]
    assert list(im[0x208:0x20C]) == [f - 0x4FF for f in parts] + [0]
    assert list(im[0x20C:0x20F]) == [f - 0x4FF for f in parts]          # owned: the first free list slots
    for f in (*parts, *(f + 0x80 for f in parts), 0x526, 0x523, 0x53A, 0x53B, 0x53C):
        assert sc.flag_value(im, f), hex(f)
    rows = [f - 0x500 for f in parts]                                   # three slots: flag 0x526
    want = [min(7, sum(r & 7 for r in rows)), min(7, sum(r >> 3 for r in rows)), 3, 6]
    assert list(im[0x234:0x238]) == want
    assert int.from_bytes(im[0x1CC:0x1CE], "little") == int.from_bytes(im[0x1CE:0x1D0], "little") == 96
    assert im[0x1D6] == 3
    slot, levels = sc.EQUIPMENT["maingate"]["special"]
    row = 0x22C + 8 * slot
    assert list(im[row:row + 4]) == list(levels)
    assert int.from_bytes(im[row + 6:row + 8], "little") == energy(slot, levels[1])
    assert sc.flag_value(im, 0x4C0 + slot)
    assert (im[0x1DA], im[0x1D8], im[0x1DF], im[0x1DE]) == (slot, slot, 1, 1)
    assert sc.sums.check_card(c)[0][1] == []
    again = sc.forge(c, equipment="maingate", table=synthetic_table(), energy=energy)   # idempotent: no second life item, no duplicate parts
    assert int.from_bytes(image_of(again)[0x1CE:0x1D0], "little") == 96
    assert list(image_of(again)[0x20C:0x210]) == [f - 0x4FF for f in parts] + [0]


def test_equipment_uptown_has_no_special_weapon():
    base = bytearray(card())
    im = bytearray(image_of(base))
    im[0x1CC:0x1D0] = (80).to_bytes(2, "little") * 2
    base[8192:8192 + sc.sums.IMAGE] = sc.sums.seal(im)
    before = image_of(base)
    c = sc.forge(bytes(base), equipment="uptown", table=synthetic_table())   # no slot tables: no special weapon to fill
    im = image_of(c)
    parts = sc.EQUIPMENT["uptown"]["parts"]
    assert list(im[0x208:0x20C]) == [f - 0x4FF for f in parts] + [0]
    for f in (*parts, 0x526, 0x523, 0x53A, 0x53B, 0x53C):
        assert sc.flag_value(im, f), hex(f)
    assert int.from_bytes(im[0x1CC:0x1CE], "little") == 96 and im[0x1D6] == 3
    assert not any(sc.flag_value(im, 0x4C0 + s) for s in range(2, 14))
    assert im[0x22C + 16:0x22C + 8 * 14] == before[0x22C + 16:0x22C + 8 * 14]  # special slot rows 2..13 untouched
    assert (im[0x1D8], im[0x1DA], im[0x1DE], im[0x1DF]) == (before[0x1D8], before[0x1DA], before[0x1DE], before[0x1DF])
    assert sc.sums.check_card(c)[0][1] == []


def test_equipment_earned2300_two_parts_life_and_first_cut():
    base = bytearray(card())
    im = bytearray(image_of(base))
    im[0x1CC:0x1D0] = (80).to_bytes(2, "little") * 2
    base[8192:8192 + sc.sums.IMAGE] = sc.sums.seal(im)
    c = sc.forge(bytes(base), equipment="earned2300", table=synthetic_table())
    im = image_of(c)
    assert list(im[0x208:0x20B]) == [0x502 - 0x4FF, 0x505 - 0x4FF, 0]    # two slots, the third empty
    for f in (0x502, 0x505, 0x523, 0x53A):
        assert sc.flag_value(im, f), hex(f)
    for f in (0x514, 0x526, 0x53B, 0x53C):                                # not bought: no third part, slot or higher cut
        assert not sc.flag_value(im, f), hex(f)
    assert int.from_bytes(im[0x1CC:0x1CE], "little") == int.from_bytes(im[0x1CE:0x1D0], "little") == 96
    assert im[0x1D6] == 1                                                 # cut 1/4
    assert sc.sums.check_card(c)[0][1] == []


def test_equipment_two_slots_and_cap():
    im = bytearray(image_of(card()))
    sc.set_flag(im, 0x510)
    im[0x208:0x20B] = bytes((0x10, 0x18, 0x18))      # rows 15 and 23 (levels 7+7 -> 7, 1+2): two slots, the third ignored
    sc.rebuild_levels(im, synthetic_table())
    assert list(im[0x234:0x238]) == [7, 3, 2, 4]


def test_lake_equipment_enables_owned_jump_booster_without_story_progress():
    source = sc.forge(card(), player=((0x16B, 0xA0),))
    c = sc.forge(source, equipment="lake", table=synthetic_table(), energy=lambda slot, level: 1234)
    im = image_of(c)
    assert sc.flag_value(im, 0x521)
    assert im[sc.PLAYER_BYTES[0x16B]] == 0xA1
    assert not any(sc.flag_value(im, f) for f in (0x1B, 0x1C, 0x1D, 0x27, 0x41, 0x50, 0x531, 0x532, 0x533))
    assert list(im[sc.EQUIPPED:sc.EQUIPPED + 3]) == [3, 6, 21]
    assert sc.sums.check_card(c)[0][1] == []


def test_lake_boat_equipment_uses_owned_parts_without_encounter_flags():
    c = sc.forge(card(), equipment="lake_boat", table=synthetic_table(), energy=lambda slot, level: 1234)
    im = image_of(c)
    assert list(im[sc.EQUIPPED:sc.EQUIPPED + 3]) == [6, 19, 21]
    for f in (0x505, 0x512, 0x514, 0x585, 0x592, 0x594):
        assert sc.flag_value(im, f)
    assert not any(sc.flag_value(im, f) for f in (0x502, 0x510, 0x1B, 0x1C, 0x1D, 0x604))
    assert list(im[sc.BUSTER_LEVELS:sc.BUSTER_LEVELS + 4]) == [7, 4, 3, 6]
    assert sc.sums.check_card(c)[0][1] == []


def test_lake_boat_jump_adds_only_owned_enabled_springs_to_boat_recipe():
    source = sc.forge(card(), chapter=4, sets=(0x1E,), player=((0x16B, 0xA0),))
    kw = dict(table=synthetic_table(), energy=lambda slot, level: 1234)
    boat = sc.forge(source, equipment="lake_boat", **kw)
    expected = sc.forge(boat, equipment="jump-springs")
    actual = sc.forge(source, equipment="lake_boat_jump", **kw)
    assert actual == expected
    assert sc.forge(actual, equipment="lake_boat_jump", **kw) == actual


def test_lake_boat_jump_nolife_is_lake_boat_jump_without_the_life_item_and_rng_3():
    # m7-pcplay31: the cut forge for the connected Lake route (max life 80); m7-pcplay50: the Shining Laser at 3/3/2
    base = {k: v for k, v in sc.EQUIPMENT["lake_boat_jump"].items() if k != "life_item"}
    assert sc.EQUIPMENT["lake_boat_jump"]["special"] == (13, (3, 3, 3, 0))
    assert sc.EQUIPMENT["lake_boat_jump_nolife"] == {**base, "special": (13, (3, 3, 2, 0))}
    source = sc.forge(card(), chapter=4, sets=(0x1E,))
    im = image_of(sc.forge(source, equipment="lake_boat_jump_nolife", table=synthetic_table(), energy=lambda slot, level: 1234))
    assert not sc.flag_value(im, sc.LIFE_ITEM) and sc.flag_value(im, 0x521)
    assert list(im[0x22C + 8 * 13:0x22C + 8 * 13 + 4]) == [3, 3, 2, 0]


def test_uptown_nolife_keeps_an_earned_life_item_and_forges_the_rest():
    # m7-pcplay49: card-forest-entrance buys the Life Gauge by inputs, then forges uptown without it
    assert sc.EQUIPMENT["uptown_nolife"] == {k: v for k, v in sc.EQUIPMENT["uptown"].items() if k != "life_item"}
    im = image_of(sc.forge(card(), equipment="uptown_nolife", table=synthetic_table()))
    assert not sc.flag_value(im, sc.LIFE_ITEM) and sc.flag_value(im, 0x514) and sc.flag_value(im, 0x53A)


@pytest.mark.parametrize("kw", [{"equipment": "nope", "table": bytes(256)}, {"equipment": "maingate"},
                                {"equipment": "maingate", "table": bytes(8)},
                                {"equipment": "maingate", "table": synthetic_table()}])   # the special weapon needs slot tables
def test_reject_bad_equipment(kw):
    with pytest.raises(ValueError):
        sc.forge(card(), **kw)


def test_parts_table_reads_only_the_text_segment():
    hdr = bytearray(2048)
    hdr[0:8] = b"PS-X EXE"
    hdr[0x18:0x1C] = (0x8008FE00).to_bytes(4, "little")
    hdr[0x1C:0x20] = (0x200).to_bytes(4, "little")
    body = bytes(range(256)) * 2
    assert sc.parts_table(bytes(hdr) + body) == body[0x60:0x160]
    hdr[0x1C:0x20] = (0x100).to_bytes(4, "little")
    with pytest.raises(ValueError):
        sc.parts_table(bytes(hdr) + body)
