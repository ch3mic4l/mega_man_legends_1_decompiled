"""tools/pc/backdrop_census.py on a made-up stage: what it reads, and that nothing can be left out quietly."""
from pathlib import Path
import struct
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import backdrop_census as bc  # noqa: E402

BASE = 0x80101000


def asm(data, labels):
    out = []
    for i in range(0, len(data), 4):
        if BASE + i in labels:
            out.append(f"dlabel D_{BASE + i:08X}")
        out.append(f"    /* {i:X} {BASE + i:08X} {data[i:i + 4].hex().upper()} */ .word 0x0")
    return "\n".join(out) + "\n"


def layer(flags, cols, rows, step=0, slot=1, through=0):
    return struct.pack("<16H", flags, cols, rows, 0, 0, step & 0xFFFF, 0, 0, 0, slot << 8, through, 0, 0, 0, 0, 0) + bytes(4 * cols * rows)


def tree(tmp_path, first=None, call="Sta_entry_backdrop_lists[0]", more=""):
    """Two entries: one list with a camera layer and a drifting see-through one; the second entry has none."""
    a, b = first or layer(3, 4, 3), layer(0x103, 5, 2, -7, 2, 1)
    head = struct.pack("<2I", BASE + 8, 0) + struct.pack("<11I", BASE + 52, BASE + 52 + len(a), *[0] * 9)
    folder = tmp_path / "asm/us/ovl/sta/data"
    folder.mkdir(parents=True)
    (folder / "data.data.s").write_text(asm(head + a + b, {BASE, BASE + 8, BASE + 52}))
    (tmp_path / "config").mkdir()
    (tmp_path / "config/symbols.us.ovl.sta.txt").write_text(f"Sta_entry_backdrop_lists = 0x{BASE:X};\n")
    for name in bc.WRITERS:
        p = tmp_path / name
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text("D_800BBA90[0] = 0;\n")
    (tmp_path / "src/ovl/sta").mkdir(parents=True)
    (tmp_path / "src/ovl/sta/entry.c").write_text(f"void f(void) {{\n    Backdrop_load_layers({call});\n}}\n{more}")
    header = tmp_path / "src/pc/features/interp/backdrop.h"
    header.parent.mkdir(parents=True)
    header.write_text("#define PC_BACKDROP_TILES 5120u\n")
    return tmp_path


def test_a_stage(tmp_path):
    found, wrong = bc.census(tree(tmp_path))
    assert not wrong
    (e0, n0, first), (e1, n1, second) = found["sta"]
    assert (e0, n0, e1, n1) == (0, 0, 0, 1)
    assert (first["way"], first["cols"], first["rows"], first["through"]) == ("camera", 4, 3, 0)
    assert (second["way"], second["step"], second["slot"], second["through"]) == ("drifts", -7, 2, 1)
    assert "most layers in one 2" in "\n".join(bc.lines(found))


@pytest.mark.parametrize("change, says", [
    (dict(call="other_table"), "names no known table"),
    (dict(call="other_table"), "no call loads it"),
    (dict(more="s16 *p = &D_800BBCE0;\n"), "not in WRITERS"),
    (dict(first=layer(3, 80, 65)), "backdrop.c keeps 5120"),
    (dict(first=layer(3, 0, 3)), "0 x 3 tiles"),
])
def test_what_is_left_out_fails(tmp_path, change, says):
    assert any(says in w for w in bc.census(tree(tmp_path, **change))[1])


def test_the_largest_that_fits_passes(tmp_path):
    assert not bc.census(tree(tmp_path, first=layer(3, 80, 64)))[1]


def test_a_renamed_loader_or_table_fails(tmp_path):
    """The names the census looks for: the loader's, and the end of a table's. Either one renamed is an error, not a shorter list."""
    root = tree(tmp_path)
    entry, symbols = root / "src/ovl/sta/entry.c", root / "config/symbols.us.ovl.sta.txt"
    code, table = entry.read_text(), symbols.read_text()
    entry.write_text(code.replace(bc.LOADER, "Sky_load_layers"))
    assert bc.census(root)[1] == ["Sta_entry_backdrop_lists: no call loads it"]
    entry.write_text(code.replace("Sta_entry_backdrop_lists", "Sta_entry_skies"))
    symbols.write_text(table.replace("Sta_entry_backdrop_lists", "Sta_entry_skies"))
    found, wrong = bc.census(root)
    assert found == {} and len(wrong) == 1 and "entry.c" in wrong[0] and "names no known table" in wrong[0]
    entry.write_text(code)
    symbols.write_text(table)
    assert not bc.census(root)[1]


def test_a_named_record_and_a_lost_writer(tmp_path):
    root = tree(tmp_path, more="Sky_speed = 0;\n")
    (root / "config/symbols.us.main.txt").write_text("Sky_speed = 0x800BBAB0;\n")
    (root / "src/ovl/st1e/ending_scene.c").write_text("\n")
    wrong = bc.census(root)[1]
    assert any("entry.c: names a backdrop record" in w for w in wrong) and any("st1e/ending_scene.c: in WRITERS" in w for w in wrong)


def test_data_cut_short_fails(tmp_path):
    root = tree(tmp_path)
    path = root / "asm/us/ovl/sta/data/data.data.s"
    path.write_text("\n".join(path.read_text().splitlines()[:-1]) + "\n")
    assert any("no data there" in w for w in bc.census(root)[1])


def test_the_tree_of_this_revision():
    root = Path(__file__).resolve().parents[1]
    if not (root / "asm/us/ovl/st01/data").is_dir():
        pytest.skip("no split asm here")
    found, wrong = bc.census(root)
    assert not wrong
    assert len(found) == 25
