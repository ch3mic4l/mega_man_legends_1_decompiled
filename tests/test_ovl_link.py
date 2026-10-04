"""tools/pc/ovl_link.py: an overlay's objects as one object with the overlay's symbols prefixed, on synthetic objects built with the host
gcc and binutils: no game data, no matching build (the overlay ELF's function list is replaced by a set)."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import ovl_link  # noqa: E402

pytestmark = pytest.mark.skipif(any(shutil.which(t) is None for t in ("gcc", "ld", "objcopy", "nm")), reason="needs gcc and binutils")

CFLAGS = ["-m64", "-O1", "-fno-pic", "-fno-pie", "-fno-stack-protector", "-fcommon", "-c"]

# text.c: two C functions of the overlay (one calls the other), a call to a function of the overlay that is still asm, a call to main's
# function, a main data symbol, an overlay data symbol (stays unprefixed: data lives in ps1ram), a common symbol the overlay defines and a
# static helper and a static variable (local: not renamed).
TEXT = """
extern void func_80100200(void);
extern void main_fn(void);
extern int D_80001000, D_80100C88;
int ovl_common;
static int local_var;
__attribute__((noinline)) static void local_helper(void) { local_var++; }
void func_80100010(void) { func_80100200(); main_fn(); local_helper(); }
int func_80100030(void) { func_80100010(); return D_80001000 + D_80100C88 + ovl_common; }
"""
MORE = "void func_80100100(void) {}\n"
OWN = {"func_80100010", "func_80100030", "func_80100100", "func_80100200"}


def build(tmp, name, source):
    src = tmp / f"{name}.c"
    src.write_text(source)
    out = tmp / f"{name}.o"
    subprocess.run(["gcc", *CFLAGS, str(src), "-o", str(out)], check=True)
    return out


def nm(path):
    """{name: type letter} of an object's symbols."""
    out = subprocess.run(["nm", str(path)], capture_output=True, text=True, check=True).stdout
    return {line.split()[-1]: line.split()[-2] for line in out.splitlines() if len(line.split()) >= 2}


@pytest.fixture
def fake_elf(tmp_path, monkeypatch):
    elf = tmp_path / "st01.elf"
    elf.write_bytes(b"")
    monkeypatch.setattr(ovl_link, "own_functions", lambda p: set(OWN))
    return elf


def test_the_defined_symbols_and_the_references_to_the_overlay_s_own_functions_are_prefixed(tmp_path, fake_elf):
    objs = [build(tmp_path, "text", TEXT), build(tmp_path, "more", MORE)]
    out = tmp_path / "build" / "o" / "st01.o"
    assert ovl_link.link("st01", fake_elf, out, objs, root=tmp_path) == (4, 1)        # four definitions, one renamed reference
    syms = nm(out)
    assert syms["st01__func_80100010"] == "T" and syms["st01__func_80100030"] == "T" and syms["st01__func_80100100"] == "T"
    assert syms["st01__ovl_common"] == "C"
    assert syms["st01__func_80100200"] == "U"                          # the asm function: the closure's stub carries this name
    for kept in ("main_fn", "D_80001000", "D_80100C88"):               # main's function and the data: unprefixed
        assert syms[kept] == "U"
    assert not [n for n in syms if n.startswith("func_") or n == "ovl_common"]
    assert syms["local_helper"] == "t" and syms["local_var"] == "b"    # a local symbol is not touched


def test_the_output_is_deterministic_and_the_map_is_sorted(tmp_path, fake_elf):
    objs = [build(tmp_path, "text", TEXT)]
    a, b = tmp_path / "build" / "a.o", tmp_path / "build" / "b.o"
    ovl_link.link("st01", fake_elf, a, objs, root=tmp_path)
    ovl_link.link("st01", fake_elf, b, objs, root=tmp_path)
    assert a.read_bytes() == b.read_bytes()
    text = ovl_link.render_map({"zz": "st01__zz", "aa": "st01__aa"})
    assert text == "aa st01__aa\nzz st01__zz\n"


def test_prefix_map_refuses_a_bad_id_and_a_name_that_already_carries_the_prefix():
    assert ovl_link.prefix_map("shl_02", {"f"}, set(), set()) == {"f": "shl_02__f"}
    assert ovl_link.prefix_map("support", set(), {"g", "h"}, {"g"}) == {"g": "support__g"}
    for bad in ("st1", "stage01", "st01x", "ST01", ""):
        with pytest.raises(ovl_link.LinkError, match="not an overlay id"):
            ovl_link.prefix_map(bad, {"f"}, set(), set())
    with pytest.raises(ovl_link.LinkError, match="already carries the prefix"):
        ovl_link.prefix_map("st01", {"st01__f"}, set(), set())


def test_object_symbols_counts_a_common_symbol_as_defined_and_skips_locals(tmp_path):
    defs, undefs = ovl_link.object_symbols(build(tmp_path, "text", TEXT).read_bytes())
    assert defs == {"ovl_common", "func_80100010", "func_80100030"}
    assert undefs == {"func_80100200", "main_fn", "D_80001000", "D_80100C88"}
    with pytest.raises(ovl_link.LinkError, match="not an ELF object"):
        ovl_link.object_symbols(b"not an object")


def test_the_failures_are_exit_codes_and_one_line_on_stderr(tmp_path, fake_elf, capsys):
    good = build(tmp_path, "text", TEXT)
    out = tmp_path / "build" / "x.o"
    base = ["--id", "st01", "--elf", str(fake_elf), "--out", str(out), "--root", str(tmp_path)]
    assert ovl_link.main([*base, str(tmp_path / "missing.o")]) == 2
    assert "not found" in capsys.readouterr().err
    assert ovl_link.main(["--id", "stage1", "--elf", str(fake_elf), "--out", str(out), "--root", str(tmp_path), str(good)]) == 1
    assert "not an overlay id" in capsys.readouterr().err
    assert not out.exists()
    assert ovl_link.main([*base, str(good)]) == 0
    assert "3 definitions and 1 references" in capsys.readouterr().err
    assert out.is_file() and not list(out.parent.glob(".st01.*"))      # the scratch directory is gone
    bad = tmp_path / "bad.o"
    bad.write_bytes(b"\x7fELF-not-really")
    assert ovl_link.main([*base, str(bad)]) == 1


# --- the output path: confined to the repository's build/ before anything is created or run ---

@pytest.fixture
def scratch_repo(tmp_path, fake_elf):
    """A scratch repository root with build/ and src/, the objects to link and the common arguments (no real repository is touched)."""
    root = (tmp_path / "repo").resolve()
    (root / "build").mkdir(parents=True)
    (root / "src").mkdir()
    return root, build(tmp_path, "text", TEXT), fake_elf


def run_main(root, elf, obj, out):
    return ovl_link.main(["--id", "st01", "--elf", str(elf), "--out", str(out), "--root", str(root), str(obj)])


def snapshot(root):
    return sorted((str(p.relative_to(root)), p.is_symlink(), p.read_bytes() if p.is_file() and not p.is_symlink() else None)
                  for p in root.rglob("*"))


def test_an_output_inside_build_is_written_and_a_relative_one_is_read_from_the_root(scratch_repo, capsys):
    root, obj, elf = scratch_repo
    assert run_main(root, elf, obj, "build/pc/ovl/st01.o") == 0
    assert (root / "build/pc/ovl/st01.o").is_file() and not list((root / "build/pc/ovl").glob(".st01.*"))
    assert run_main(root, elf, obj, root / "build/pc/ovl/st01.o") == 0         # replacing its own earlier output is fine
    capsys.readouterr()


def test_an_output_outside_build_creates_nothing(scratch_repo, tmp_path, capsys):
    root, obj, elf = scratch_repo
    (root / "src/text.c").write_text("int keep;\n")
    before = snapshot(root)
    outside = tmp_path / "elsewhere"
    for out in (root / "src/text.c", root / "src/new/x.o", root / "build/../src/x.o", outside / "x.o", "../elsewhere/x.o", root / "build"):
        assert run_main(root, elf, obj, out) == 2, out
        assert "ovl_link: st01: --out" in capsys.readouterr().err
    assert snapshot(root) == before and not outside.exists()
    assert (root / "src/text.c").read_text() == "int keep;\n"


def test_a_symlinked_directory_or_destination_is_refused_and_nothing_is_created(scratch_repo, tmp_path, capsys):
    root, obj, elf = scratch_repo
    outside = tmp_path / "outside"
    outside.mkdir()
    (root / "build/link").symlink_to(outside, target_is_directory=True)
    target = outside / "victim.o"
    target.write_bytes(b"precious")
    (root / "build/file_link.o").symlink_to(target)
    before = snapshot(root)
    for out in ("build/link/st01.o", "build/link/sub/st01.o", "build/file_link.o"):
        assert run_main(root, elf, obj, out) == 2, out
        err = capsys.readouterr().err
        assert "symbolic link" in err or "not under" in err      # the link's target lies outside build/, or the link itself is named
    assert snapshot(root) == before
    assert sorted(p.name for p in outside.iterdir()) == ["victim.o"] and target.read_bytes() == b"precious"


def test_a_hard_linked_destination_a_directory_and_a_source_file_as_out_are_refused(scratch_repo, capsys):
    root, obj, elf = scratch_repo
    dest = root / "build/st01.o"
    dest.write_bytes(b"old object")
    os.link(dest, root / "build/other_name")
    (root / "build/adir").mkdir()
    before = snapshot(root)
    for out in ("build/st01.o", "build/adir"):
        assert run_main(root, elf, obj, out) == 2, out
        assert "plain file with a single hard link" in capsys.readouterr().err
    assert snapshot(root) == before
    assert dest.read_bytes() == b"old object"
    # a source file passed as the output (here the object itself, which lies outside the scratch build/)
    assert run_main(root, elf, obj, obj) == 2
    capsys.readouterr()


def test_a_rejected_output_runs_no_tool(scratch_repo, monkeypatch, capsys):
    root, obj, elf = scratch_repo
    called = []
    monkeypatch.setattr(ovl_link.subprocess, "run", lambda *a, **k: called.append(a))
    assert run_main(root, elf, obj, root / "src/x.o") == 2
    assert called == []
    capsys.readouterr()
