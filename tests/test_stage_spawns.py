"""tools/pc/stage_spawns.py on synthetic overlays (no game bytes): the two per-area tables bounded by the next symbol, the spawn lists' player-0
entries, the door entries of every overlay that lead into the stage (local doors with an all-zero destination left out), the order and the
duplicates, the fallback, the `auto` pick, the C table names, and the verdict on --jev-log lines (m7-stagecard1)."""
import re
import struct
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import stage_spawns as ss  # noqa: E402

BASE = ss.BASE


def ent(flags, b6, b7, pos, dst):
    return struct.pack("<HhhBB4h4h", flags, 0, 0, b6, b7, *pos, *dst)


END_ENT = struct.pack("<h", -1) + bytes(ss.ENT_SIZE - 2)


def spawn(kind, player, x, y, z, b7=0, flag=0):
    return struct.pack("<bBBBHBBIhhhh", flag, kind, 0, player, 0, 0, b7, 0, x, y, z, 0)


END_SPAWN = struct.pack("<b", -1) + bytes(ss.SPAWN_SIZE - 1)


def overlay(n, ent_lists, spawn_lists, extra_tables=0):
    """an overlay image: the entry table, the spawn table (each followed by a symbol), then the lists"""
    blobs = [b"".join(lst) + END_ENT for lst in ent_lists] + [b"".join(lst) + END_SPAWN for lst in spawn_lists]
    ent_table = BASE + 0x100
    spawn_table = ent_table + 4 * (len(ent_lists) + extra_tables)
    after = spawn_table + 4 * len(spawn_lists)
    cursor, ptrs = after + 0x40, []
    for b in blobs:
        ptrs.append(cursor)
        cursor += len(b)
    data = bytearray(cursor - BASE)
    for k, p in enumerate(ptrs[:len(ent_lists)]):
        struct.pack_into("<I", data, ent_table - BASE + 4 * k, p)
    for k in range(extra_tables):                  # words past the table's own areas, before the next symbol: they are counted as areas
        struct.pack_into("<I", data, ent_table - BASE + 4 * (len(ent_lists) + k), ptrs[0])
    for k, p in enumerate(ptrs[len(ent_lists):]):
        struct.pack_into("<I", data, spawn_table - BASE + 4 * k, p)
    for p, b in zip(ptrs, blobs):
        data[p - BASE:p - BASE + len(b)] = b
    return ss.Overlay(n, bytes(data), [BASE, ent_table, spawn_table, after], ent_table, spawn_table)


def world(own, others=None):
    """an overlay dict for every stage: `own` for its stage, the given others, empty overlays for the rest"""
    ovl = {n: overlay(n, [[]], [[]]) for n in range(ss.NSTAGES)}
    ovl.update(own)
    ovl.update(others or {})
    return ovl


def test_spawn_entries_doors_order_and_duplicates():
    st5 = overlay(5, [[ent(0x8000, 5, 1, (1, 2, 3, 0), (100, -1, 200, 2048)),    # a door into area 1 of its own stage
                       ent(0, 5, 0, (9, 9, 9, 0), (0, 0, 0, 0))],                 # a local door: no arrival
                      [ent(0x8000, 5, 0, (4, 5, 6, 0), (-50, -1, -60, 1024))]],   # a door into area 0
                  [[spawn(0x20, 0, 7, 7, 7), spawn(0, 1, 8, 8, 8), spawn(0, 0, 10, -1, 20, b7=0x40)],   # pool, player 1, player 0
                   [spawn(0, 0, 30, -1, 40)]])
    other = overlay(9, [[ent(3, 5, 1, (0, 0, 0, 0), (100, -1, 200, 2048)),        # the same arrival again: dropped
                         ent(3, 5, 0, (0, 0, 0, 0), (500, -1, 600, -0x1000)),     # a negative angle halfword
                         ent(3, 6, 0, (0, 0, 0, 0), (1, 1, 1, 0))]],              # another stage's
                    [[]])
    got = ss.candidates(ROOT, 5, world({5: st5}, {9: other}))
    assert [(c["area"], c["x"], c["y"], c["z"], c["ang"]) for c in got] == [
        (0, 10, -1, 20, 0x400), (0, -50, -1, -60, 1024), (0, 500, -1, 600, -0x1000), (1, 30, -1, 40, 0), (1, 100, -1, 200, 2048)]
    assert got[0]["source"] == "spawn st05 area 0" and got[1]["source"].startswith("door st05 area 1 #0") and "st09" in got[2]["source"]


def test_area_past_the_stage_tables_and_the_fallback():
    st7 = overlay(7, [[]], [[]])                                                  # one area, no point
    door = overlay(3, [[ent(3, 7, 2, (0, 0, 0, 0), (5, -1, 5, 0))]], [[]])       # area 2: past stage 7's one area
    got = ss.candidates(ROOT, 7, world({7: st7}, {3: door}))
    assert len(got) == 1 and got[0]["source"].startswith("fallback") and (got[0]["area"], got[0]["y"]) == (0, -1)


def test_the_table_ends_at_the_next_symbol():
    st2 = overlay(2, [[ent(0x8000, 2, 3, (0, 0, 0, 0), (1, -1, 1, 0))]], [[spawn(0, 0, 2, -1, 2)]] * 4, extra_tables=3)
    assert len(st2.table(st2.ent_table)) == 4 and len(st2.table(st2.spawn_table)) == 4
    got = ss.candidates(ROOT, 2, world({2: st2}))
    assert [(c["area"], c["x"]) for c in got] == [(0, 2), (1, 2), (2, 2), (3, 2), (3, 1)]  # the words up to the next symbol are areas 0..3


def test_a_list_running_out_of_the_overlay_is_a_setup_error():
    bad = overlay(4, [[ent(0x8000, 4, 0, (0, 0, 0, 0), (1, -1, 1, 0))]], [[]])
    data = bytearray(bad.data)
    p = struct.unpack_from("<I", data, bad.ent_table - BASE)[0]
    data = data[:p - BASE + ss.ENT_SIZE + 4]                                      # cut inside the terminator's entry: no -1 before the end
    struct.pack_into("<h", data, p - BASE + ss.ENT_SIZE, 0)
    cut = ss.Overlay(4, bytes(data), bad.syms, bad.ent_table, bad.spawn_table)
    with pytest.raises(ss.SetupError, match="runs out"):
        cut.entries()


def test_table_symbol_from_the_c():
    assert ss.table_symbol("    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_8011AC40[D_800C1B61[0]];", ss.ENT_RE, "x") == 0x8011AC40
    assert ss.table_symbol("    extra = &D_801195EC[entry];\n", ss.ENT_RE, "x") == 0x801195EC
    assert ss.table_symbol("    Stage_spawn_entry_list(PS1_P(u8, D_80106940[D_800C1B61[0]]), D_800C356D);", ss.SPAWN_RE, "x") == 0x80106940
    sym_map = {"St00_entry_scratchpad50_words": 0x8011AC40, "Flutter_entry_spawn_lists": 0x80106940}
    assert ss.table_symbol("    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St00_entry_scratchpad50_words[D_800C1B61[0]];",
                           ss.ENT_RE, "x", sym_map) == 0x8011AC40
    assert ss.table_symbol("    Stage_spawn_entry_list(PS1_P(u8, Flutter_entry_spawn_lists[D_800C1B61[0]]), D_800C356D);",
                           ss.SPAWN_RE, "x", sym_map) == 0x80106940
    with pytest.raises(ss.SetupError, match="St00_missing_table"):
        ss.table_symbol("    extra = &St00_missing_table[entry];\n", ss.ENT_RE, "x", sym_map)
    with pytest.raises(ss.SetupError, match="needs an ELF symbol table"):
        ss.table_symbol("    extra = &St00_entry_scratchpad50_words[entry];\n", ss.ENT_RE, "x")
    with pytest.raises(ss.SetupError, match="2 candidates"):
        ss.table_symbol("extra = &D_80100000[a];\nextra = &D_80100004[b];\n", ss.ENT_RE, "x")
    with pytest.raises(ss.SetupError, match="0 candidates"):
        ss.table_symbol("nothing", ss.SPAWN_RE, "x")


def test_args_auto_pick_and_range(monkeypatch, capsys):
    cands = [{"area": a, "x": a, "y": -1, "z": 0, "ang": 0, "source": "s"} for a in range(3)]
    monkeypatch.setattr(ss, "candidates", lambda root, n: cands)
    assert ss.main(["args", "5"]) == 0 and capsys.readouterr().out.strip() == "--save-entry 0 --save-pos 0,-1,0,0"
    assert ss.main(["args", "24"]) == 0 and capsys.readouterr().out.strip() == "--save-entry 1 --save-pos 1,-1,0,0"   # AUTO_PICK
    assert ss.main(["args", "5", "2"]) == 0 and capsys.readouterr().out.strip() == "--save-entry 2 --save-pos 2,-1,0,0"
    assert ss.main(["args", "5", "3"]) == 2 and "no candidate 3" in capsys.readouterr().err
    assert ss.main(["args", "5", "-1"]) == 2
    assert ss.main(["list", "5"]) == 0 and capsys.readouterr().out.splitlines()[1] == "1 area 1 1 -1 0 0 s"


def line(pas, stage, y, gmode, x=0, z=0):
    return f"S pass={pas} cd=9 stage={stage} win={19 + stage} x={x} y={y} z={z} yaw=0 hp=80 gmode={gmode} mode=0 msg=0 rand_calls=0"


def test_verdict_stands_falls_and_not_in_play():
    head = [line(250, 0, 0, 3), line(500, 1, 0, 1)]                              # the boot's own stages are not the run's
    _, v = ss.verdict(head + [line(1000 + 250 * k, 6, -769, 3) for k in range(8)])
    assert v.startswith("STANDS (y -769..-769 over the last 4") and "stage 6 window 0x00000019" in v
    _, v = ss.verdict(head + [line(1000 + 250 * k, 6, -1 + 3000 * k, 3) for k in range(8)])
    assert v.startswith("FALLS")
    _, v = ss.verdict(head + [line(1000, 24, -1, 1), line(1250, 24, -1, 1)])
    assert v.startswith("NOT IN PLAY (0 play samples")
    _, v = ss.verdict([line(1000 + 250 * k, 29, -1, 3) for k in range(8)] + [line(3000, 29, -1, 9), line(3250, 29, -1, 9)] +
                      ["end pass=3301 errors=0 midpass=0 reason=run_ended stage=29 win=48 x=0 y=-1 z=0 yaw=0 hp=0 gmode=9 mode=0"])
    assert v.startswith("STANDS") and "then left play: state 9 from pass 3000" in v
    samples, v = ss.verdict(["jev 1 mode=replay backend=pc"])
    assert samples == [] and v == "no state line"


def test_elf_symbols_reads_the_symtab(tmp_path):
    """a minimal 32-bit little-endian ELF: a null section and a .symtab of four symbols (values below BASE are left out, duplicates merged)"""
    syms = b"".join(struct.pack("<IIIBBH", 0, v, 0, 0, 0, 1) for v in (0, BASE + 0x40, BASE + 0x10, BASE + 0x40, BASE - 4))
    shoff = 0x34 + len(syms)
    head = bytearray(0x34)
    head[:6] = b"\x7fELF\x01\x01"
    struct.pack_into("<I", head, 0x20, shoff)
    struct.pack_into("<HH", head, 0x2E, 40, 2)
    sections = bytes(40) + struct.pack("<10I", 0, 2, 0, 0, 0x34, len(syms), 0, 0, 4, 16)
    elf = tmp_path / "x.elf"
    elf.write_bytes(bytes(head) + syms + sections)
    assert ss.elf_symbols(elf) == [BASE + 0x10, BASE + 0x40]
    (tmp_path / "y.elf").write_bytes(b"\x7fELF\x02\x01" + bytes(0x40))
    with pytest.raises(ss.SetupError, match="32-bit"):
        ss.elf_symbols(tmp_path / "y.elf")
    # Partial trailing .symtab record and zero/non-16 entsize are rejected (Finding 3)
    for bad_size, bad_ent, match in ((len(syms) + 4, 16, "partial .symtab"), (len(syms), 0, "entsize 0"), (len(syms), 24, "entsize 24")):
        pad = syms + b"\x00" * (bad_size - len(syms))
        bad_shoff = 0x34 + len(pad)
        bad_head = bytearray(head)
        struct.pack_into("<I", bad_head, 0x20, bad_shoff)
        bad_secs = bytes(40) + struct.pack("<10I", 0, 2, 0, 0, 0x34, bad_size, 0, 0, 4, bad_ent)
        bad_elf = tmp_path / f"bad_{bad_size}_{bad_ent}.elf"
        bad_elf.write_bytes(bytes(bad_head) + pad + bad_secs)
        with pytest.raises(ss.SetupError, match=match):
            ss.elf_symbols(bad_elf)


@pytest.mark.parametrize("files, picked", [
    (("text.c", "text_80101000.c"), "text.c"),      # a split overlay: its text.c
    (("title_screen.c",), "title_screen.c"),        # a single-file overlay renamed to a descriptive name (m7-filenames1)
    (("a.c", "b.c"), None),                          # no text.c and more than one C file: not guessed, a setup error
    ((), None),                                      # no C file at all
])
def test_the_overlay_source_is_text_c_or_the_only_c_file(tmp_path, monkeypatch, files, picked):
    (tmp_path / "build/us/ovl").mkdir(parents=True)
    (tmp_path / "build/us/ovl/st01.bin").write_bytes(b"\0" * 8)
    (tmp_path / "build/us/ovl/st01.elf").write_bytes(b"")
    (tmp_path / "src/ovl/st01").mkdir(parents=True)
    for f in files:
        (tmp_path / "src/ovl/st01" / f).write_text(f"/* {f} */\n")
    monkeypatch.setattr(ss, "elf_symbol_table", lambda elf: ([], {}))
    seen = []
    monkeypatch.setattr(ss, "table_symbol", lambda text, rx, what, sym_map=None: seen.append(text) or 0)
    if picked is None:
        with pytest.raises(ss.SetupError, match="src/ovl/st01/text.c not found"):
            ss.Overlay.load(tmp_path, 1)
    else:
        ss.Overlay.load(tmp_path, 1)
        assert seen and seen[0] == f"/* {picked} */\n"


INVENTORY = "units:\n- {id: st01}\n- {id: st02}\n"


def segment_tree(tmp_path, files, table, inventory=INVENTORY):
    (tmp_path / "src/ovl/st01").mkdir(parents=True)
    (tmp_path / "config").mkdir()
    for f in files:
        (tmp_path / "src/ovl/st01" / f).write_text("")
    if table is not None:
        (tmp_path / "config/ovl_segment_names.yaml").write_text(table)
    if inventory is not None:
        (tmp_path / "config/overlays.us.yaml").write_text(inventory)
    return tmp_path


@pytest.mark.parametrize("files, table, picked", [
    (("entry_scene.c", "b.c"), "st01:\n  text: entry_scene\n  text_80101000: b\n", "entry_scene.c"),    # a split overlay renamed whole (m7-textnames1)
    (("text.c", "b.c"), "st01:\n  text_80101000: b\n", "text.c"),                                        # its first file not renamed: no `text` row
    (("text.c", "b.c"), "st02:\n  text: other\n", "text.c"),                                             # another overlay's row says nothing here
    (("text.c", "b.c"), "st01:\n  text: gone\n", "gone.c"),                                              # the row wins: load() then finds no file
    (("text.c", "b.c"), None, "text.c"),                                                                  # no table in the tree
])
def test_the_first_source_is_the_one_the_segment_table_names(tmp_path, files, table, picked):
    assert ss.first_source(segment_tree(tmp_path, files, table), "st01") == tmp_path / "src/ovl/st01" / picked


@pytest.mark.parametrize("table, inventory", [
    ("st01: [", INVENTORY),                              # no YAML
    ("st01:\n  text: Bad-Name\n", INVENTORY),            # refused by the table's own parser
    ("st09:\n  text: other\n", INVENTORY),               # a unit the inventory does not have
    ("st01:\n  text: entry_scene\n", None),              # the inventory is missing
    ("st01:\n  text: entry_scene\n", "units: 3\n"),      # the inventory has no unit list
    ("st01:\n  text: entry_scene\n", "other: []\n"),
])
def test_an_unusable_segment_table_is_a_setup_error(tmp_path, table, inventory):
    root = segment_tree(tmp_path, ("text.c",), table, inventory)       # text.c is there, and is not guessed
    with pytest.raises(ss.SetupError, match="segment names cannot be read"):
        ss.first_source(root, "st01")


ENTRY_ROW = "st01:\n  text: entry_scene\n"
FULL_UNIT = ("expected:\n  total: 1\nactual:\n  total: 1\nunits:\n- id: st01\n  kind: stage\n  name: STAGE_TITLE\n  vram: '0x80100000'\n  size: 8192\n"
             "  sha1: '00'\n  entry_table: pointer_table\n  archives:\n  - archive: ST01.BIN\n    chunk: 0\n")


@pytest.mark.parametrize("inventory, ids", [
    (FULL_UNIT, ["st01"]),                                                     # every key tools/inventory.py writes, block collections
    ("units:\n- id: st01\n- id: shl_0a\n- id: support\n", ["st01", "shl_0a", "support"]),     # the three id forms, in file order
    ("{units: [{id: st01}, {id: st1e}]}\n", ["st01", "st1e"]),                 # flow collections
    ("units: [{id: support}, {id: st02}, {id: st01}]\n", ["support", "st02", "st01"]),           # any order: no unit's place says anything
    ("units:\n- id: 'st01'\n", ["st01"]),                                      # a single-quoted scalar
    ('"units":\n- "id": "st01"\n', ["st01"]),                                  # double-quoted scalars, a key too
    ('expected: {"<<": 1}\nactual: {\'<<\': 1}\nunits: [{id: st01}]\n', ["st01"]),            # quoted, `<<` is a string, no merge key
    ("? units\n: - ? id\n    : st01\n", ["st01"]),                            # explicit scalar keys
    ("expected:\nactual: {}\nunits: [{id: st01, name: }]\n", ["st01"]),       # an empty value where this tool reads none
    ("\ufeffunits: [{id: st01}]\n", ["st01"]),                                 # a byte order mark
    ("# a comment\n---\nunits:\n- id: st01  # another\n...\n", ["st01"]),     # comments, explicit document markers
])
def test_the_accepted_inventory_forms(tmp_path, inventory, ids):
    root = segment_tree(tmp_path, ("entry_scene.c",), ENTRY_ROW, inventory)
    assert ss.inventory_ids(root / "config/overlays.us.yaml") == ids
    assert ss.first_source(root, "st01").name == "entry_scene.c"


@pytest.mark.parametrize("inventory, why", [
    ("units: [{id: st99, id: st01}]\n", "duplicate key `id`"),                 # the review's first example: the last id won
    ("units: [{id: st02}]\nunits: [{id: st01}]\n", "duplicate key `units`"),   # its second: the last list won
    ("units: [{id: st01, archives: [{chunk: 0, chunk: 1}]}]\n", "duplicate key `chunk`"),        # below the keys this tool reads
    ("expected: {stage: 1, stage: 2}\nunits: [{id: st01}]\n", "duplicate key `stage`"),
    ("units: [{id: st01}, {id: st02}, {id: st01}]\n", "the id `st01` is there twice"),
    ("units: [{id: st01}, {id: ST02}]\n", "`ST02` is not a unit id"),
    ("units: [{id: st01}, {id: st1}]\n", "`st1` is not a unit id"),
    ("units: [{id: st01}, {id: \"st02\\n\"}]\n", "is not a unit id"),          # a trailing newline
    ("units: [{id: st01}, {id: 7}]\n", "`7` is not a unit id"),
    ("units: [{id: st01}, {id: }]\n", "`` is not a unit id"),
    ("units: [{id: st01}, {id: [st02]}]\n", "is not a unit id"),
    ("units: [{id: st01}, {kind: stage}]\n", "`None` is not a unit id"),       # no id
    ("units: [{id: st01}, st02]\n", "unit #1 is not a mapping"),
    ("units: [{id: st01, extra: 1}]\n", "unit #0 is not a mapping of"),        # a key the inventory does not have
    ("units: [{id: st01, <<: {kind: stage}}]\n", "merge key `<<`"),            # the merge key: in a unit,
    ("<<: {expected: 1}\nunits: [{id: st01}]\n", "merge key `<<`"),            # in the document's mapping,
    ("expected: {<<: {total: 1}}\nunits: [{id: st01}]\n", "merge key `<<`"),   # and below the keys this tool reads (the review's two examples)
    ("actual: {<<: {total: 1}}\nunits: [{id: st01}]\n", "merge key `<<`"),
    ("units: [{id: st01, archives: [{<<: {chunk: 0}}]}]\n", "merge key `<<`"),
    ("expected:\n  stage:\n    <<: 1\nunits: [{id: st01}]\n", "merge key `<<`"),                # block style, one level deeper
    ("actual:\n  ? <<\n  : {total: 1}\nunits: [{id: st01}]\n", "merge key `<<`"),               # an explicit key
    ("units: [{id: st01, archives: [[{a: {<<: [{b: 1}]}}]]}]\n", "merge key `<<`"),             # through sequences
    ("units: []\n", "non-empty list `units`"),
    ("units: {id: st01}\n", "non-empty list `units`"),
    ("units:\n", "non-empty list `units`"),
    ("other: 1\nunits: [{id: st01}]\n", "expected a mapping of"),
    ("- {id: st01}\n", "expected a mapping of"),
    ("st01\n", "expected a mapping of"),
    ("units: [{id: st02}]\n", "no unit `st01`"),                              # a whole inventory without the overlay asked for
    ("", "0 YAML documents"),
    ("# nothing\n", "0 YAML documents"),
    ("units: [{id: st01}]\n---\nunits: [{id: st01}]\n", "2 YAML documents"),
    ("units: [{id: st01}\n", "not valid YAML"),                               # a half-written file
    ("%YAML 1.1\n---\nunits: [{id: st01}]\n", "a directive (%YAML)"),
    ("%TAG ! tag:x,2000:\n---\nunits: [{id: st01}]\n", "a directive (%TAG)"),
    ("%OTHER a\n---\nunits: [{id: st01}]\n", "a directive (%OTHER)"),        # one PyYAML skips without a word
    ("units: [&a {id: st01}]\n", "an anchor"),
    ("units: [{id: st01, name: *a}]\n", "an alias"),
    ("units: [{id: !!str st01}]\n", "an explicit tag"),
    ("units:\n- id: |-\n    st01\n", "literal block scalar"),
    ("units:\n- id: >-\n    st01\n", "folded block scalar"),
    ("units: [{id: st01, [a]: 1}]\n", "as a key is not allowed"),
    ("units: " + "[" * 5000 + "]" * 5000 + "\n", "RecursionError"),
])
def test_a_refused_inventory_is_a_setup_error(tmp_path, inventory, why):
    root = segment_tree(tmp_path, ("text.c", "entry_scene.c"), ENTRY_ROW, inventory)       # both files are there, neither is guessed
    with pytest.raises(ss.SetupError, match="segment names cannot be read") as e:
        ss.first_source(root, "st01")
    assert why in str(e.value)


@pytest.mark.parametrize("unreadable", ["not utf-8", "a folder"])
def test_an_unreadable_inventory_is_a_setup_error(tmp_path, unreadable):
    root = segment_tree(tmp_path, ("text.c", "entry_scene.c"), ENTRY_ROW, None)
    path = root / "config/overlays.us.yaml"
    path.write_bytes(b"units: [{id: st01}] # \xff\n") if unreadable == "not utf-8" else path.mkdir()
    with pytest.raises(ss.SetupError, match="segment names cannot be read"):
        ss.first_source(root, "st01")


def test_the_inventory_of_this_tree_is_accepted():
    ids = ss.inventory_ids(ROOT / "config/overlays.us.yaml")
    assert len(ids) == 44 and ids[:ss.NSTAGES] == [f"st{n:02x}" for n in range(ss.NSTAGES)] and ids[-1] == "support"


def test_a_named_first_source_that_is_missing_is_a_setup_error(tmp_path):
    root = segment_tree(tmp_path, ("text.c", "b.c"), "st01:\n  text: gone\n")
    (root / "build/us/ovl").mkdir(parents=True)
    (root / "build/us/ovl/st01.bin").write_bytes(b"\0" * 8)
    (root / "build/us/ovl/st01.elf").write_bytes(b"")
    with pytest.raises(ss.SetupError, match="src/ovl/st01/gone.c not found"):
        ss.Overlay.load(root, 1)


def test_every_stage_overlay_of_this_tree_has_its_entry_setup_in_the_first_source():
    """On the repository itself: the file first_source picks defines Stg_entry_setup, for each of the 31 stage overlays."""
    for n in range(ss.NSTAGES):
        src = ss.first_source(ROOT, f"st{n:02x}")
        assert src.is_file() and re.search(r"^\w[^;\n]*\bStg_entry_setup\([^;{]*\)\s*\{", src.read_text(), re.M), src
