"""tools/split_ovl_text.py: cutting an overlay's text.c along its splat yaml, on invented C (no game code)."""
import re
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import split_ovl_text as sp  # noqa: E402

VRAM = 0x80100000
SRC = '''#include "common.h"
#define P8 0x08
typedef struct { int a; } Rec;
void func_80100020(Rec *);

void func_80100000(Rec *r) {
    r->a = P8;
}

INCLUDE_ASM("asm/us/ovl/st99/nonmatchings/text", func_80100020);

/* a comment on the next function */
extern int D_80100100;
#ifdef NON_MATCHING
void func_80100040(Rec *r) {
    r->a = D_80100100;
}
#else
INCLUDE_ASM("asm/us/ovl/st99/nonmatchings/text", func_80100040);
#endif

void func_80100060(Rec *r) {
    if (r->a) {
        r->a = 0;
    }
}
'''


def test_chunks_tell_declarations_from_functions_and_keep_a_functional_block_whole():
    lines = SRC.splitlines(keepends=True)
    got = [(k, "".join(lines[a:b]).strip().splitlines()[0]) for k, a, b in sp.chunks(lines) if "".join(lines[a:b]).strip()]
    items = [t for k, t in got if k == "item"]
    assert len(items) == 4 and [t for k, t in got if k == "decl"][:3] == ['#include "common.h"', "#define P8 0x08", "typedef struct { int a; } Rec;"]
    assert items[0].startswith("void func_80100000") and items[1].startswith("INCLUDE_ASM")
    assert items[2].startswith("#ifdef NON_MATCHING") and items[3].startswith("void func_80100060")


def test_split_cuts_before_the_named_function_and_carries_the_declarations():
    out = sp.split(SRC, [("text", 0), ("text_80100040", 0x40)], VRAM)
    a, b = out["text"], out["text_80100040"]
    assert "func_80100020" in a and "#ifdef NON_MATCHING" not in a and "func_80100060" not in a
    assert b.startswith('#include "common.h"\n#define P8 0x08\n')            # the preamble comes with the second file
    assert "extern int D_80100100;" in b and b.index("#ifdef NON_MATCHING") < b.index("func_80100060")
    assert "typedef struct" in b and "void func_80100000(Rec *r) {" not in b
    assert '"asm/us/ovl/st99/nonmatchings/text_80100040", func_80100040' in b
    assert 'nonmatchings/text"' in a and 'nonmatchings/text"' not in b


def test_split_moves_a_comment_that_sits_right_above_the_cut():
    src = SRC.replace("extern int D_80100100;\n#ifdef", "#ifdef")
    out = sp.split(src, [("text", 0), ("text_80100040", 0x40)], VRAM)
    assert "a comment on the next function" in out["text_80100040"]
    assert "a comment on the next function" not in out["text"]


def test_split_refuses_a_cut_function_it_cannot_find_once():
    with pytest.raises(ValueError, match="expected one function at 0x80100999"):
        sp.split(SRC, [("text", 0), ("text_80100999", 0x999)], VRAM)


def test_place_rodata_inserts_each_line_before_the_function_that_follows_it_in_the_stub():
    stub = ('INCLUDE_ASM("asm/x/nonmatchings/text", func_80100000);\n\n'
            'INCLUDE_RODATA("/tmp/s/asm/us/ovl/st99/nonmatchings/text", D_80100200);\n\n'
            'INCLUDE_ASM("asm/x/nonmatchings/text", func_80100020);\n\n'
            'INCLUDE_RODATA("/tmp/s/asm/us/ovl/st99/nonmatchings/text", D_80100210);\n')
    out = sp.place_rodata(SRC, stub, "st99", "text")
    line = 'INCLUDE_RODATA("asm/us/ovl/st99/nonmatchings/text", D_80100200);'
    assert out.index(line) < out.index('INCLUDE_ASM("asm/us/ovl/st99/nonmatchings/text", func_80100020)')
    assert out.index("func_80100000(Rec *r) {") < out.index(line)
    assert out.rstrip().endswith('D_80100210);')                                   # nothing follows it: the end of the file
    assert sp.place_rodata(out, stub, "st99", "text") == out                       # idempotent


def test_a_file_cut_again_later_holds_the_same_functions_as_one_cut_in_three():
    # the yaml gained a third file after the unit was split in two: the new file comes out of the file before it
    src = SRC.replace("void func_80100060(Rec *r) {\n    if (r->a) {\n        r->a = 0;\n    }\n}\n",
                      'INCLUDE_ASM("asm/us/ovl/st99/nonmatchings/text", func_80100060);\n')
    files3 = [("text", 0), ("text_80100040", 0x40), ("text_80100060", 0x60)]
    once = sp.split(src, files3, VRAM)
    two = sp.split(src, files3[:2], VRAM)
    again = sp.split(two["text_80100040"], files3[1:], VRAM)
    assert again["text_80100040"] == once["text_80100040"] and again["text_80100060"] == once["text_80100060"]
    assert '"asm/us/ovl/st99/nonmatchings/text_80100060", func_80100060' in again["text_80100060"]
    assert "func_80100060" not in again["text_80100040"] and "#ifdef NON_MATCHING" in again["text_80100040"]


# ---- main(): a unit that was already split gains a file, with rodata blobs before and after the cut ----------------------------
def _asm(name, sym):
    return f'INCLUDE_ASM("asm/us/ovl/st99/nonmatchings/{name}", {sym});\n\n'


def _ro(name, sym):
    return f'INCLUDE_RODATA("asm/us/ovl/st99/nonmatchings/{name}", {sym});\n\n'


HEAD = '#include "common.h"\n\n'


@pytest.fixture
def unit_tree(tmp_path, monkeypatch):
    """A fake repo for `main`: unit st99 split into text and text_80100040, whose yaml now also names text_80100060, with the splat stubs
    of the new layout. D_A sits before func_80100040, D_B between func_80100040 and func_80100060, D_0 before func_80100000."""
    import yaml
    folder = tmp_path / "src" / "ovl" / "st99"
    folder.mkdir(parents=True)
    (folder / "text.c").write_text(HEAD + _ro("text", "D_0") + _asm("text", "func_80100000"))
    (folder / "text_80100040.c").write_text(HEAD + _ro("text_80100040", "D_A") + _asm("text_80100040", "func_80100040")
                                            + _ro("text_80100040", "D_B") + _asm("text_80100040", "func_80100060")
                                            + _asm("text_80100040", "func_80100080"))
    sub = lambda kind: [[0, kind, "text"], [0x40, kind, "text_80100040"], [0x60, kind, "text_80100060"]]
    cfg = {"options": {"migrate_rodata_to_functions": True},
           "segments": [{"name": "st99_text", "subsegments": sub(".rodata") + sub("c")}]}
    (tmp_path / "st99.yaml").write_text(yaml.safe_dump(cfg))
    stubs = {"text": HEAD + _ro("text", "D_0") + _asm("text", "func_80100000"),
             "text_80100040": HEAD + _ro("text_80100040", "D_A") + _asm("text_80100040", "func_80100040"),
             "text_80100060": HEAD + _ro("text_80100060", "D_B") + _asm("text_80100060", "func_80100060")
             + _asm("text_80100060", "func_80100080")}
    stubs = {k: v.replace("asm/us/ovl", "/tmp/s/asm/us/ovl") for k, v in stubs.items()}
    monkeypatch.setattr(sp, "ROOT", tmp_path)
    monkeypatch.setattr(sp.gen, "load_units", lambda version="us": [{"id": "st99", "vram": "0x80100000"}])
    monkeypatch.setattr(sp.gen, "splat_yaml_path", lambda version, uid: tmp_path / "st99.yaml")
    monkeypatch.setattr(sp, "scratch_stubs", lambda uid, version, path: stubs)
    return folder


def _blobs(folder):
    """{blob: [(file, path)]} over every C file of the unit."""
    out = {}
    for f in sorted(folder.glob("*.c")):
        for ln in f.read_text().splitlines():
            if m := sp.INCLUDE_RODATA.match(ln):
                out.setdefault(m.group(2), []).append((f.stem, ln.split('"')[1]))
    return out


def test_main_recutting_a_split_unit_puts_each_rodata_blob_in_one_file_under_its_own_folder(unit_tree):
    assert sp.main([]) == 0
    assert _blobs(unit_tree) == {"D_0": [("text", "asm/us/ovl/st99/nonmatchings/text")],
                                 "D_A": [("text_80100040", "asm/us/ovl/st99/nonmatchings/text_80100040")],
                                 "D_B": [("text_80100060", "asm/us/ovl/st99/nonmatchings/text_80100060")]}
    new = (unit_tree / "text_80100060.c").read_text()
    assert new.index("D_B") < new.index("func_80100060") < new.index("func_80100080")
    assert "func_80100060" not in (unit_tree / "text_80100040.c").read_text()
    assert sp.main(["--check"]) == 0
    assert sp.main([]) == 0 and sp.main(["--check"]) == 0                   # idempotent


def test_check_fails_on_a_duplicated_or_a_stale_rodata_include(unit_tree, capsys):
    assert sp.main([]) == 0
    new = unit_tree / "text_80100060.c"
    good = new.read_text()
    new.write_text(good + _ro("text_80100040", "D_A"))                      # D_A also here, naming the other file's folder
    assert sp.main(["--check"]) == 1
    err = capsys.readouterr().err
    assert "D_A is duplicated" in err and "stale INCLUDE_RODATA path for D_A" in err
    new.write_text(good.replace('nonmatchings/text_80100060", D_B', 'nonmatchings/text_80100040", D_B'))   # the old folder
    assert sp.main(["--check"]) == 1 and "stale INCLUDE_RODATA path for D_B" in capsys.readouterr().err
    new.write_text(good + _ro("text_80100060", "D_Z"))                      # a blob the splat stub of the file does not have
    assert sp.main(["--check"]) == 1 and "D_Z is not a blob of this file" in capsys.readouterr().err


def test_line_function_reads_a_named_function_through_the_symbols():
    syms = {"Zz_row": 0x80100020}
    assert sp.line_function('INCLUDE_ASM("asm/x/nonmatchings/text", func_80100000);') == ("func_80100000", 0x80100000)
    assert sp.line_function('INCLUDE_ASM("asm/x/nonmatchings/text", Zz_row);', syms) == ("Zz_row", 0x80100020)
    assert sp.line_function('INCLUDE_ASM("asm/x/nonmatchings/text", Zz_row);') is None            # no address to give
    assert sp.line_function("void Zz_row(Rec *r) {", syms) == ("Zz_row", 0x80100020)
    assert sp.line_function("static u8 *Zz_row(int a,", syms) == ("Zz_row", 0x80100020)
    assert sp.line_function("void func_80100060(Rec *r) {") == ("func_80100060", 0x80100060)
    assert sp.line_function("int x = 3;", syms) is None


def test_place_rodata_finds_a_named_function_in_the_file_and_in_the_stub():
    src = SRC.replace("func_80100020", "Zz_row").replace("func_80100000", "Zz_first")
    stub = ('INCLUDE_ASM("asm/x/nonmatchings/text", Zz_first);\n\n'
            'INCLUDE_RODATA("/tmp/s/asm/us/ovl/st99/nonmatchings/text", D_80100200);\n\n'
            'INCLUDE_ASM("asm/x/nonmatchings/text", Zz_row);\n')
    syms = {"Zz_first": 0x80100000, "Zz_row": 0x80100020}
    out = sp.place_rodata(src, stub, "st99", "text", syms)
    line = 'INCLUDE_RODATA("asm/us/ovl/st99/nonmatchings/text", D_80100200);'
    assert out.index(line) < out.index("nonmatchings/text\", Zz_row")             # before the named function that follows, not at the end
    assert not out.rstrip().endswith(line)
    with pytest.raises(ValueError, match="Zz_row"):
        sp.place_rodata(src, stub, "st99", "text", {"Zz_first": 0x80100000})        # the symbol files do not place it


def test_split_cuts_at_a_named_function_found_by_address():
    """A cut function with a name of its own (docs/naming.md): an INCLUDE_ASM or a definition, placed by the symbol files."""
    syms = {"Zz_asm": 0x80100020, "Zz_c": 0x80100060}
    src = SRC.replace("func_80100020", "Zz_asm").replace("func_80100060", "Zz_c")
    with pytest.raises(ValueError, match="expected one function at 0x80100020"):
        sp.split(src, [("text", 0), ("text_80100020", 0x20)], VRAM)                    # without the names nothing sits there
    out = sp.split(src, [("text", 0), ("text_80100020", 0x20), ("text_80100060", 0x60)], VRAM, syms)
    assert "void func_80100000(Rec *r) {" in out["text"] and "Zz_asm" not in out["text"].replace("void Zz_asm(Rec *);", "")
    assert '"asm/us/ovl/st99/nonmatchings/text_80100020", Zz_asm' in out["text_80100020"]
    assert out["text_80100060"].index("void Zz_c(Rec *r) {") > out["text_80100060"].index("#include")
    assert "Zz_c(Rec *r) {" not in out["text_80100020"]


# ---- functions splat's stubs have and the source lacks (a CODE_BEFORE_ENTRY unit: the code before the old text.c's first function) --------
def test_place_asm_adds_the_missing_functions_before_the_one_that_follows_them_in_the_stub():
    stub = (_asm("text", "func_80100000") + _asm("text", "func_80100008") + _asm("text", "func_80100010")      # before the first function of the source
            + _asm("text", "func_80100020") + _asm("text", "func_80100030") + _asm("text", "func_80100038"))   # one in the middle, one at the end
    src = (HEAD + "void func_80100010(Rec *r) {\n    r->a = 1;\n}\n\n" + _asm("text", "func_80100020") + "/* about it */\n"
           + "void func_80100030(Rec *r) { /* a ; in the comment */\n    r->a = 2;\n}\n")
    out = sp.place_asm(src, stub, "st99", "text")
    order = list(dict.fromkeys(re.findall(r"func_8010(\w{4})", out)))
    assert order == ["0000", "0008", "0010", "0020", "0030", "0038"]                    # address order kept, the C functions stay where they are
    assert out.count("void func_80100010(Rec *r) {") == 1 and "r->a = 2;" in out
    assert '"asm/us/ovl/st99/nonmatchings/text", func_80100000);\n\nINCLUDE_ASM("asm/us/ovl/st99/nonmatchings/text", func_80100008);' in out
    assert out.rstrip().endswith('func_80100038);')
    assert sp.place_asm(out, stub, "st99", "text") == out                               # idempotent
    assert sp.missing_functions(out, stub) == [] and [n for n, _ in sp.missing_functions(src, stub)] == ["func_80100000", "func_80100008", "func_80100038"]


def test_place_asm_sees_a_named_function_by_name_and_by_address():
    stub = _asm("text", "Zz_row") + _asm("text", "func_80100020")
    src = HEAD + _asm("text", "Zz_row") + "void func_80100020(Rec *r) {\n}\n"
    assert sp.missing_functions(src, stub, {"Zz_row": 0x80100000}) == []
    assert sp.missing_functions(HEAD + "void func_80100020(Rec *r) {\n}\n", stub, {"Zz_row": 0x80100000}) == [("Zz_row", 0x80100000)]


@pytest.fixture
def two_units(tmp_path, monkeypatch):
    """Two fake units whose code starts before the first function of their old text.c: `stA` is cut in two files (the missing functions
    are the first ones of its first file and the first of its second), `stB` is one file, as the st1b / st0c tree looked before the fix."""
    import yaml
    units, stubs = [], {}
    shape = {"stA": [("text", 0), ("text_80100040", 0x40)], "stB": [("text", 0)]}
    for uid, files in shape.items():
        (tmp_path / "src" / "ovl" / uid).mkdir(parents=True)
        sub = lambda kind: [[off, kind, name] for name, off in files]
        cfg = {"options": {"migrate_rodata_to_functions": True}, "segments": [{"name": f"{uid}_text", "subsegments": sub(".rodata") + sub("c")}]}
        (tmp_path / f"{uid}.yaml").write_text(yaml.safe_dump(cfg))
        units.append({"id": uid, "vram": "0x80100000"})
    asm = lambda uid, name, *fns: "".join(_asm(name, f).replace("st99", uid) for f in fns).replace("/tmp/s/", "")
    stubs["stA"] = {"text": HEAD + asm("stA", "text", "func_80100000", "func_80100008", "func_80100010", "func_80100020"),
                    "text_80100040": HEAD + asm("stA", "text_80100040", "func_80100040", "func_80100048", "func_80100060")}
    stubs["stB"] = {"text": HEAD + asm("stB", "text", "func_80100000", "func_80100008", "func_80100010", "func_80100020")}
    # the old text.c of each unit: the first two functions of the code are not in it (stA's second file also lacks its second function)
    old = lambda uid, *fns: HEAD + "".join(_asm("text", f).replace("st99", uid) for f in fns)
    (tmp_path / "src" / "ovl" / "stA" / "text.c").write_text(old("stA", "func_80100010", "func_80100020", "func_80100040", "func_80100060"))
    (tmp_path / "src" / "ovl" / "stB" / "text.c").write_text(old("stB", "func_80100010", "func_80100020"))
    monkeypatch.setattr(sp, "ROOT", tmp_path)
    monkeypatch.setattr(sp.gen, "load_units", lambda version="us": units)
    monkeypatch.setattr(sp.gen, "splat_yaml_path", lambda version, uid: tmp_path / f"{uid}.yaml")
    monkeypatch.setattr(sp, "scratch_stubs", lambda uid, version, path: stubs[uid])
    return tmp_path / "src" / "ovl"


def _functions(path):
    return re.findall(r"func_(\w{8})", path.read_text())


def test_main_inserts_the_functions_a_code_before_entry_unit_exposes_and_check_notices_their_absence(two_units, capsys):
    assert sp.main(["--check"]) == 1                                                   # not split, and functions are missing
    assert sp.main([]) == 0
    assert _functions(two_units / "stB" / "text.c") == ["80100000", "80100008", "80100010", "80100020"]
    assert _functions(two_units / "stA" / "text.c") == ["80100000", "80100008", "80100010", "80100020"]
    assert _functions(two_units / "stA" / "text_80100040.c") == ["80100040", "80100048", "80100060"]
    assert 'nonmatchings/text_80100040", func_80100040' in (two_units / "stA" / "text_80100040.c").read_text()
    assert sp.main(["--check"]) == 0
    before = {p: p.read_text() for p in two_units.glob("*/*.c")}
    assert sp.main([]) == 0 and {p: p.read_text() for p in two_units.glob("*/*.c")} == before     # nothing changes on a second run
    path = two_units / "stB" / "text.c"
    path.write_text(path.read_text().replace(_asm("text", "func_80100008").replace("st99", "stB"), ""))   # one function lost again
    capsys.readouterr()
    assert sp.main(["--check"]) == 1 and "stB/text: func_80100008 (a function of splat's stub) is missing" in capsys.readouterr().err
    assert sp.main([]) == 0 and path.read_text() == before[path]                       # and the tool puts it back where it was
