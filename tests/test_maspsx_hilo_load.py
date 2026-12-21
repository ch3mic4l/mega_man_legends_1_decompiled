"""Tests for our third patch to the pinned maspsx (tools/maspsx-patches/0003-hilo-load-nop.patch): when the one
instruction between `mflo`/`mfhi` and a `mult`/`div` is a one-instruction load, a `nop` follows it (after any label),
as ASPSX keeps mult/div two instructions after mflo/mfhi; every other case is unchanged (docs/compiler.md, "maspsx
hi/lo load patch"). Runs maspsx's command line on made-up lines in cc1's format (no game data, docs/legal.md).

The reference is the pinned maspsx with patches 0001 and 0002 only (the tree this patch was cut against), built in a
temp dir from the submodule's git objects, so it does not depend on the working tree."""

import subprocess

import pytest

from test_maspsx_extern import MASPSX, ROOT, SUB, _run

PATCHES = ROOT / "tools" / "maspsx-patches"
HEAD = '\t.file\t1 "t.c"\n\t.text\n\t.globl\tf\nf:\n'
NEW, OFF = "2.56", "2.21"
MULDIV = ("mult\t$6,$3", "multu\t$6,$3", "div\t$0,$6,$3", "divu\t$0,$6,$3")


@pytest.fixture(scope="module")
def base(tmp_path_factory):
    """The pin + 0001 + 0002: maspsx as it was before this patch."""
    d = tmp_path_factory.mktemp("maspsx_0002")
    subprocess.run(["git", "init", "-q", str(d)], check=True)
    (d / "maspsx").mkdir()
    for rel in ("maspsx.py", "maspsx/__init__.py"):
        blob = subprocess.run(["git", "-C", str(SUB), "show", f"HEAD:{rel}"], capture_output=True, check=True).stdout
        (d / rel).write_bytes(blob)
    for name in ("0001-extern-small-data.patch", "0002-old-aspsx-negative-offset.patch"):
        subprocess.run(["git", "-C", str(d), "apply", str(PATCHES / name)], check=True)
    return d / "maspsx.py"


def src(*lines, pre=""):
    return HEAD.replace("\t.text\n", pre + "\t.text\n") + "".join(f"\t{ln}\n" if not ln.endswith(":") else f"{ln}\n"
                                                                    for ln in lines)


def insns(out):
    """Instructions and labels, comments stripped (a `#nop` vanishes), directives and the function label dropped."""
    res = []
    for ln in out.splitlines():
        s = ln.split("#")[0].strip()
        if s and not s.startswith(".") and s != "f:":
            res.append(s)
    return res


def both(base, text, aspsx=NEW, g=0):
    return insns(_run(MASPSX, text, aspsx, g)), insns(_run(base, text, aspsx, g))


# ---- 1. the reproducer: the mult does not read the load ---------------------------------------------------------

@pytest.mark.parametrize("g", (0, 32))
def test_reproducer_gets_the_hilo_nop(base, g):
    new, old = both(base, src("mflo\t$4", "lw\t$2,28($17)", "mult\t$6,$3"), g=g)
    assert new == ["mflo\t$4", "lw\t$2,28($17)", "nop", "mult\t$6,$3"]
    assert old == ["mflo\t$4", "lw\t$2,28($17)", "mult\t$6,$3"]      # the gap this patch closes


# ---- 2. the mult reads the load: one nop, as before ---------------------------------------------------------------

@pytest.mark.parametrize("g", (0, 32))
def test_mult_reading_the_load_keeps_one_nop(base, g):
    new, old = both(base, src("mflo\t$4", "lw\t$2,28($17)", "mult\t$2,$3"), g=g)
    assert new == old == ["mflo\t$4", "lw\t$2,28($17)", "nop", "mult\t$2,$3"]


# ---- 3. every one-instruction load, mfhi, and each mult/div -------------------------------------------------------

@pytest.mark.parametrize("load", ("lb\t$2,-4($17)", "lbu\t$2,3($17)", "lh\t$2,32766($17)", "lhu\t$2,-32768($17)",
                                  "lw\t$2,0($sp)", "lw\t$2,0x1c($17)", "lwl\t$2,31($17)", "lwr\t$2,28($17)"))
@pytest.mark.parametrize("mf", ("mflo", "mfhi"))
@pytest.mark.parametrize("md", MULDIV)
def test_each_load_mf_and_muldiv(base, load, mf, md):
    new, old = both(base, src(f"{mf}\t$4", load, md))
    assert new == [f"{mf}\t$4", load, "nop", md]
    assert old == [f"{mf}\t$4", load, md]


# ---- 4. cases that must stay as they were ------------------------------------------------------------------------

EXTERN = "\t.extern\tsym, 4\n"
UNCHANGED = [
    (("mflo\t$4", "lw\t$2,sym", "mult\t$6,$3"), ""),                      # symbol: absolute or $gp, never one plain insn
    (("mflo\t$4", "lw\t$2,sym", "mult\t$6,$3"), EXTERN),                  # small extern: %gp_rel at -G32 (patch 0001)
    (("mflo\t$4", "lw\t$2,sym($4)", "mult\t$6,$3"), ""),                  # symbol + base: $at expansion
    (("mflo\t$4", "lw\t$2,%lo(sym)($3)", "mult\t$6,$3"), ""),             # %lo: conservative, old path
    (("mflo\t$4", "lw\t$2,40000($4)", "mult\t$6,$3"), ""),                # offset out of range: $at expansion
    (("mflo\t$4", "lw\t$2,-40000($4)", "mult\t$6,$3"), ""),
    (("mflo\t$4", "sw\t$2,28($17)", "mult\t$6,$3"), ""),                  # store: the generic branch, as before
    (("mflo\t$4", "li\t$2,5", "mult\t$6,$3"), ""),                        # li: its own branch
    (("mflo\t$4", "addu\t$5,$5,$7", "lw\t$2,28($17)", "mult\t$6,$3"), ""),  # two instructions between
    (("mflo\t$4", ".set\tnoreorder", "lw\t$2,28($17)", "mult\t$6,$3", ".set\treorder"), ""),  # noreorder
]


@pytest.mark.parametrize("g", (0, 32))
@pytest.mark.parametrize("lines,pre", UNCHANGED)
def test_other_cases_unchanged(base, lines, pre, g):
    new, old = both(base, src(*lines, pre=pre), g=g)
    assert new == old


def test_small_extern_stays_gp_relative_at_g32(base):
    new, _ = both(base, src("mflo\t$4", "lw\t$2,sym", "mult\t$6,$3", pre=EXTERN), g=32)
    assert "lw\t$2,%gp_rel(sym)($gp)" in new


# ---- 5. a label between the load and the mult: the nop goes after it ----------------------------------------------

def test_label_keeps_its_address(base):
    new, old = both(base, src("mflo\t$4", "lw\t$2,28($17)", "$L5:", "mult\t$6,$3"))
    assert new == ["mflo\t$4", "lw\t$2,28($17)", "$L5:", "nop", "mult\t$6,$3"]
    assert old == ["mflo\t$4", "lw\t$2,28($17)", "$L5:", "mult\t$6,$3"]


# ---- 6. expanded div whose load reads the quotient's register: unchanged --------------------------------------------

def test_expanded_div_load_from_quotient_unchanged(base):
    new, old = both(base, src("div\t$2,$2,$7", "lw\t$3,0($2)", "mult\t$3,$8"))
    assert new == old


# ---- 7. aspsx below 2.30 (no hi/lo rule at all): unchanged --------------------------------------------------------

@pytest.mark.parametrize("lines", (("mflo\t$4", "lw\t$2,28($17)", "mult\t$6,$3"),
                                   ("mflo\t$4", "lw\t$2,28($17)", "$L5:", "mult\t$6,$3")))
def test_rule_off_below_2_30(base, lines):
    new, old = both(base, src(*lines), aspsx=OFF)
    assert new == old


# ---- 8. expanded div/divu/rem/remu, then an independent load: the nop survives the division's own handling ----------
# (review of m7-maspsxnop1 r1, P2: the division handler's call for the div line cleared the mark; MJS probe
# 261208-102250-1943e6). The quotient-reading load stays excluded, as in case 6.

DIVS = (("div", "mflo"), ("divu", "mflo"), ("rem", "mfhi"), ("remu", "mfhi"))


@pytest.mark.parametrize("g", (0, 32))
@pytest.mark.parametrize("op,mf", DIVS)
def test_expanded_div_then_independent_load_gets_the_hilo_nop(base, op, mf, g):
    new, old = both(base, src(f"{op}\t$4,$4,$7", "lw\t$2,28($17)", "mult\t$6,$3"), g=g)
    assert new[-4:] == [f"{mf}\t$4", "lw\t$2,28($17)", "nop", "mult\t$6,$3"]
    assert old[-3:] == [f"{mf}\t$4", "lw\t$2,28($17)", "mult\t$6,$3"]      # the gap the review found
    assert new[:-2] == old[:-1]                                             # the expansion itself is unchanged


@pytest.mark.parametrize("g", (0, 32))
@pytest.mark.parametrize("op,mf", DIVS)
def test_expanded_div_then_quotient_load_unchanged(base, op, mf, g):
    new, old = both(base, src(f"{op}\t$4,$4,$7", "lw\t$2,0($4)", "mult\t$6,$3"), g=g)
    assert new == old
