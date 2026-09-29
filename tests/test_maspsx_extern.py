"""Tests for our local patch to the pinned maspsx (tools/maspsx-patches/0001-extern-small-data.patch,
applied by tools/maspsx-patch.sh): a small `.extern sym, size` object is addressed through $gp.

Runs maspsx's real command line on small hand-written assembly in cc1's output format (made-up
symbols; no game data, docs/legal.md). The "unpatched" reference is the pinned commit's own
maspsx.py + maspsx/__init__.py, read from the submodule's git object store with `git show HEAD:`,
so it does not depend on the working tree being patched. Rules under test (docs/compiler.md,
"maspsx extern patch"): 0 < size <= -G is small data; larger, zero and missing sizes stay
absolute; -G0 is a no-op; the symbol is never emitted; symbol+offset and `la` follow the same
aspsx-version switches as .comm (gp_allow_offset from 2.70, gp_allow_la from 2.80).
"""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
SUB = ROOT / "tools" / "maspsx"
MASPSX = SUB / "maspsx.py"
HAVE_AS = shutil.which("mipsel-linux-gnu-as") is not None
HAVE_OBJDUMP = shutil.which("mipsel-linux-gnu-objdump") is not None

# cc1 emits `.extern<TAB>name, size` (space after the comma) for each external object it uses.
SRC = """\
\t.file\t1 "t.c"
\t.text
\t.extern\tbig_obj, 64
\t.extern\tsmall_w, 4
\t.extern\tsmall_b, 1
\t.extern\tsmall_arr, 16
\t.extern\tzero_obj, 0
\t.extern\tno_size
\t.globl\tf
f:
\tlw\t$2,small_w
\tsw\t$2,small_w
\tsb\t$2,small_b
\tla\t$3,small_w
\tlw\t$4,small_arr+8
\tlw\t$5,big_obj
\tlw\t$6,big_obj+8
\tlw\t$7,zero_obj
\tlw\t$8,no_size
"""

LINES = {
    "load": "lw\t$2,%gp_rel(small_w)($gp)",
    "store": "sw\t$2,%gp_rel(small_w)($gp)",
    "store_byte": "sb\t$2,%gp_rel(small_b)($gp)",
    "la": "la\t$3,%gp_rel(small_w)($gp)",
    "offset": "lw\t$4,%gp_rel(small_arr+8)($gp)",
}


def _run(script, src, aspsx, g):
    proc = subprocess.run(
        [sys.executable, str(script), f"--aspsx-version={aspsx}", "--expand-div", f"-G{g}"],
        input=src,
        capture_output=True,
        text=True,
        check=True,
        cwd=script.parent,
    )
    return proc.stdout


@pytest.fixture(scope="module")
def unpatched(tmp_path_factory):
    """The pinned commit's maspsx.py and package, checked out of git into a temp dir."""
    d = tmp_path_factory.mktemp("maspsx_pinned")
    (d / "maspsx").mkdir()
    for rel in ("maspsx.py", "maspsx/__init__.py"):
        blob = subprocess.run(
            ["git", "-C", str(SUB), "show", f"HEAD:{rel}"], capture_output=True, check=True
        ).stdout
        (d / rel).write_bytes(blob)
    return d / "maspsx.py"


def _patched(aspsx, g, src=SRC):
    return _run(MASPSX, src, aspsx, g)


def _code(out):
    return [ln for ln in out.splitlines() if ln and not ln.startswith(("#", ".", "f:"))]


# ---- the patch is applied -----------------------------------------------------------------


def test_patch_is_applied():
    """Fail fast on a stale checkout: `make setup` / `make maspsx-patch` applies the patch."""
    r = subprocess.run(
        [str(ROOT / "tools" / "maspsx-patch.sh"), "status"], capture_output=True, text=True
    )
    assert r.returncode == 0, f"maspsx patches not applied; run `make maspsx-patch`:\n{r.stdout}{r.stderr}"
    assert LINES["load"] in _code(_patched("2.56", 32))


def test_pinned_reference_differs_from_patched(unpatched):
    """The reference really is the unpatched maspsx: it leaves every extern absolute."""
    out = _run(unpatched, SRC, "2.56", 32)
    assert "%gp_rel" not in out
    assert out != _patched("2.56", 32)


# ---- small externs become gp-relative -----------------------------------------------------


@pytest.mark.parametrize("aspsx", ["2.56", "2.67"])
def test_small_extern_load_store_gp_relative_old_aspsx(aspsx):
    code = _code(_patched(aspsx, 32))
    for key in ("load", "store", "store_byte"):
        assert LINES[key] in code
    assert "la\t$3,small_w" in code  # gp_allow_la is off before 2.80
    assert "lw\t$4,small_arr+8" in code  # gp_allow_offset is off before 2.70, like .comm


@pytest.mark.parametrize("aspsx", ["2.77", "2.79"])
def test_small_extern_offset_gp_relative_from_2_70(aspsx):
    code = _code(_patched(aspsx, 32))
    for key in ("load", "store", "store_byte"):
        assert LINES[key] in code
    assert LINES["offset"] in code
    assert "la\t$3,small_w" in code


@pytest.mark.parametrize("aspsx", ["2.80", "2.86"])
def test_small_extern_la_gp_relative_from_2_80(aspsx):
    code = _code(_patched(aspsx, 32))
    assert LINES["la"] in code
    assert LINES["offset"] in code


# ---- size rules ---------------------------------------------------------------------------


@pytest.mark.parametrize("aspsx", ["2.56", "2.77", "2.80"])
def test_extern_larger_than_g_or_sizeless_stays_absolute(aspsx):
    code = _code(_patched(aspsx, 32))
    for line in ("lw\t$5,big_obj", "lw\t$6,big_obj+8", "lw\t$7,zero_obj", "lw\t$8,no_size"):
        assert line in code


def test_size_boundary_is_inclusive():
    src = "\t.extern\tfits, 8\n\t.extern\ttoo_big, 9\n\tlw\t$2,fits\n\tlw\t$3,too_big\n"
    assert _code(_patched("2.56", 8, src)) == ["lw\t$2,%gp_rel(fits)($gp)", "lw\t$3,too_big"]
    assert _code(_patched("2.56", 9, src)) == [
        "lw\t$2,%gp_rel(fits)($gp)",
        "lw\t$3,%gp_rel(too_big)($gp)",
    ]


def test_extern_ignored_at_g0(unpatched):
    """-G0 must be byte-identical to the unpatched maspsx, for every aspsx version we model."""
    for aspsx in ("2.34", "2.56", "2.67", "2.77", "2.80"):
        out = _patched(aspsx, 0)
        assert "%gp_rel" not in out
        assert out.encode() == _run(unpatched, SRC, aspsx, 0).encode()


def test_extern_is_never_emitted_as_a_definition():
    lines = _patched("2.80", 32).splitlines()
    assert ".extern\tsmall_w, 4" in lines  # the directive passes through unchanged
    assert not [ln for ln in lines if ln.startswith((".section", ".comm", ".space", ".lcomm"))]


def test_object_defined_in_this_unit_is_not_treated_as_extern(unpatched):
    """`.extern` plus a definition of the same symbol keeps its sdata behaviour (offset gp-relative
    at aspsx 2.56, unlike common/extern symbols), identical to the unpatched maspsx."""
    src = (
        "\t.extern\tdefd, 8\n\t.sdata\n\t.globl\tdefd\ndefd:\n\t.word\t1\n\t.word\t2\n"
        "\t.text\n\tlw\t$2,defd+4\n"
    )
    out = _patched("2.56", 32, src)
    assert "lw\t$2,%gp_rel(defd+4)($gp)" in out
    assert out == _run(unpatched, src, "2.56", 32)


@pytest.mark.parametrize(
    "defn",
    [
        "\t.data\n\t.globl\tdefd\ndefd:\n\t.word\t1\n",
        "\t.rdata\ndefd:\n\t.word\t1\n",
        "\t.section\t.mydata\ndefd:\n\t.word\t1\n",
    ],
    ids=["data", "rdata", "explicit_section"],
)
@pytest.mark.parametrize("extern_first", [True, False], ids=["extern_first", "definition_first"])
def test_object_defined_in_ordinary_section_is_not_extern(unpatched, defn, extern_first):
    """A definition in .data/.rdata/an explicit section (not tracked by the small-data tables)
    also cancels the `.extern`, whichever comes first: the load stays absolute, byte-identical to
    the unpatched maspsx."""
    ext = "\t.extern\tdefd, 4\n"
    body = defn + "\t.text\n\tlw\t$2,defd\n"
    src = ext + body if extern_first else defn + ext + "\t.text\n\tlw\t$2,defd\n"
    for aspsx in ("2.56", "2.80"):
        out = _patched(aspsx, 32, src)
        assert "%gp_rel" not in out
        assert out.encode() == _run(unpatched, src, aspsx, 32).encode()


@pytest.mark.parametrize(
    "defn",
    [
        "defd: .word 1\n",
        "defd:\t.word\t1\n",
        "defd: # comment\n\t.word\t1\n",
        "defd:.word 1\n",
        "other: defd: .word 1\n",
    ],
    ids=["label_directive", "label_tab_directive", "label_comment", "label_no_space", "two_labels"],
)
@pytest.mark.parametrize("extern_first", [True, False], ids=["extern_first", "definition_first"])
def test_label_followed_by_anything_still_defines(unpatched, defn, extern_first):
    """cc1 puts a label alone on its line, but `name: .word 1` and `name: # comment` define the
    symbol too, so the `.extern` is cancelled (byte-identical to the unpatched maspsx)."""
    ext = "\t.extern\tdefd, 4\n"
    defn = "\t.data\n" + defn
    text = "\t.text\n\tlw\t$2,defd\n"
    src = ext + defn + text if extern_first else defn + ext + text
    for aspsx in ("2.56", "2.80"):
        out = _patched(aspsx, 32, src)
        assert "%gp_rel" not in out
        assert out.encode() == _run(unpatched, src, aspsx, 32).encode()


def test_non_labels_do_not_cancel_extern():
    """A `:` inside a string or a `%gp_rel(x)` operand is not a label: the extern stays small data."""
    src = (
        '\t.extern\tkeep, 4\n\t.rdata\n\t.ascii\t"keep: x"\n\t.text\n'
        "\tlw\t$2,keep\n\t# keep: comment\n"
    )
    assert "lw\t$2,%gp_rel(keep)($gp)" in _patched("2.56", 32, src)


# ---- `status` also checks the submodule's real index and worktree -----------------------------


@pytest.fixture()
def sub_copy(tmp_path):
    """A throwaway root (script + patches + a clone of the pinned submodule, patched), so the real
    submodule is never touched. Returns (script, submodule dir)."""
    (tmp_path / "tools").mkdir()
    shutil.copy(ROOT / "tools" / "maspsx-patch.sh", tmp_path / "tools")
    shutil.copytree(ROOT / "tools" / "maspsx-patches", tmp_path / "tools" / "maspsx-patches")
    sub = tmp_path / "tools" / "maspsx"
    subprocess.run(
        ["git", "clone", "-q", "--no-hardlinks", str(SUB), str(sub)], check=True
    )
    script = tmp_path / "tools" / "maspsx-patch.sh"
    subprocess.run([str(script), "apply"], check=True, capture_output=True)
    return script, sub


def _status(script):
    return subprocess.run([str(script), "status"], capture_output=True, text=True)


def test_status_detects_unrelated_staged_change_with_restored_worktree(sub_copy):
    script, sub = sub_copy
    assert _status(script).returncode == 0
    # stage an unrelated edit, then restore that file's worktree contents: worktree == expected tree
    victim = sub / "maspsx.py"
    original = victim.read_bytes()
    victim.write_bytes(original + b"# unrelated\n")
    subprocess.run(["git", "-C", str(sub), "add", "maspsx.py"], check=True)
    victim.write_bytes(original)
    index = sub / ".git" / "index"
    before = (index.read_bytes(), (sub / "maspsx" / "__init__.py").read_bytes())
    r = _status(script)
    assert r.returncode == 1
    assert "EXTRAS" in r.stderr and "maspsx.py" in r.stderr
    assert "staged" in r.stderr
    # status is read-only: real index and worktree unchanged
    assert (index.read_bytes(), (sub / "maspsx" / "__init__.py").read_bytes()) == before
    assert victim.read_bytes() == original
    # unstaging brings it back to clean
    subprocess.run(["git", "-C", str(sub), "reset", "-q", "maspsx.py"], check=True)
    assert _status(script).returncode == 0


def test_status_detects_edit_and_untracked_file(sub_copy):
    script, sub = sub_copy
    (sub / "stray.txt").write_text("x\n")
    r = _status(script)
    assert r.returncode == 1 and "stray.txt" in r.stderr
    (sub / "stray.txt").unlink()
    (sub / "maspsx.py").write_text((sub / "maspsx.py").read_text() + "# edit\n")
    r = _status(script)
    assert r.returncode == 1 and "EXTRAS" in r.stderr


# ---- assembled result ---------------------------------------------------------------------


@pytest.mark.skipif(not (HAVE_AS and HAVE_OBJDUMP), reason="mipsel binutils not installed")
def test_assembles_at_g0_with_gp_relocations(tmp_path):
    out = _patched("2.80", 32)
    s = tmp_path / "t.s"
    o = tmp_path / "t.o"
    s.write_text(out)
    subprocess.run(
        ["mipsel-linux-gnu-as", "-march=r3000", "-mtune=r3000", "-no-pad-sections", "-O1", "-G0", "-o", str(o), str(s)],
        check=True,
    )
    relocs = subprocess.run(
        ["mipsel-linux-gnu-objdump", "-r", str(o)], capture_output=True, text=True, check=True
    ).stdout
    gp = [ln for ln in relocs.splitlines() if "R_MIPS_GPREL16" in ln]
    assert {ln.split()[-1].split("+")[0] for ln in gp} == {"small_w", "small_b", "small_arr"}
    assert "big_obj" not in "".join(gp)
