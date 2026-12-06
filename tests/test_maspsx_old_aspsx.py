"""Tests for our second patch to the pinned maspsx (tools/maspsx-patches/0002-old-aspsx-negative-offset.patch): a load or
store with a numeric offset below -32768 is `li $at; addu $at,$at,base; op 0($at)` for an aspsx below 2.50, and unchanged
from 2.50 on (docs/compiler.md, "maspsx old-aspsx patch"). Runs maspsx's command line on made-up lines in cc1's format."""

import pytest

from test_maspsx_extern import MASPSX, _code, _run, unpatched  # noqa: F401  (`unpatched` is a fixture)

OLD, NEW = ("2.21", "2.34"), ("2.56", "2.67", "2.80")
HEAD = '\t.file\t1 "t.c"\n\t.text\n\t.globl\tf\nf:\n'
LOAD = HEAD + "\tlbu\t$2,-2146693696($4)\n"
STORE = HEAD + "\tsb\t$2,-2146693696($4)\n"
LOW_HALF_ZERO = HEAD + "\tlw\t$2,-2146435072($4)\n"
# offsets the patch must leave alone at every version: in range, the limit itself, positive, no base, a symbol
OTHERS = HEAD + "".join(f"\t{l}\n" for l in (
    "lw\t$2,-32768($4)", "lw\t$2,32767($4)", "lhu\t$2,49344($4)", "sw\t$2,56200($4)", "lw\t$2,528482304", "lbu\t$2,sym($4)", "sb\t$2,sym($4)"))


def patched(src, aspsx):
    return _run(MASPSX, src, aspsx, 32)


@pytest.mark.parametrize("aspsx", OLD)
def test_negative_offset_is_li_then_addu_below_2_50(aspsx):
    li = ["lui\t$at,(-2146693696 >> 16) & 0xFFFF", "ori\t$at,$at,-2146693696 & 0xFFFF", "addu\t$at,$at,$4"]
    assert _code(patched(LOAD, aspsx))[:4] == [*li, "lbu\t$2,0x0($at)"]
    assert _code(patched(STORE, aspsx))[:4] == [*li, "sb\t$2,0x0($at)"]


def test_a_zero_low_half_needs_no_ori():
    assert _code(patched(LOW_HALF_ZERO, "2.34"))[:3] == [
        "lui\t$at,(-2146435072 >> 16) & 0xFFFF", "addu\t$at,$at,$4", "lw\t$2,0x0($at)"]


@pytest.mark.parametrize("aspsx", NEW)
def test_nothing_changes_from_2_50_on(unpatched, aspsx):  # noqa: F811
    for src in (LOAD, STORE, LOW_HALF_ZERO, OTHERS):
        assert patched(src, aspsx) == _run(unpatched, src, aspsx, 32)


@pytest.mark.parametrize("aspsx", OLD)
def test_other_offsets_are_unchanged_below_2_50(unpatched, aspsx):  # noqa: F811
    assert patched(OTHERS, aspsx) == _run(unpatched, OTHERS, aspsx, 32)
    assert patched(LOAD, aspsx) != _run(unpatched, LOAD, aspsx, 32)      # the reference is the unpatched maspsx
