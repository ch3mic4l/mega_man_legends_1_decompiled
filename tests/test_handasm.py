"""The "hand-written assembly" tier (FM8-R R4, restored by TAIL-Q2 (a) + TAIL-Q2b, user 2026-12-15; m7-hasmtier1; the scratchpad
pair of game_states joined by TAILPLAN-Q2c, user 2026-12-17; m7-hasmtier2):
tools/handasm.py's fixed list, tools/progress.py's `handasm` tier (counted apart, not credited, not FUNCTIONAL), and the
tier order tools/demotecheck.py and tools/reportfill.py read."""
import shutil
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import demotecheck  # noqa: E402
import handasm  # noqa: E402
import progress  # noqa: E402
import reportfill  # noqa: E402

needs_cpp = pytest.mark.skipif(shutil.which(progress.configure.CPP) is None, reason="needs the build cpp (configure.CPP)")
FLAGS = ["-undef", "-nostdinc", f"-I{ROOT / 'include'}", "-DVERSION_US"]

BLOCK = '''\
#include "include_asm.h"
#ifdef NON_MATCHING
void Memory_range_zero(int *first, int *last) { while (first <= last) { *first++ = 0; } }
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Memory_range_zero);
#endif
#ifdef NON_MATCHING
void Fade_draw_overlay(void) {}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Fade_draw_overlay);
#endif
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Memory_range_clear);
void Memory_clear_mask_bits(void) {}
'''


BLOCK_NINE = {"Stack_switch_high", "Stack_restore_high", "Memory_copy_blocks16", "Memory_copy_blocks32",
              "Cd_flush_marked_image_pages", "Memory_range_zero", "Memory_range_clear",
              "Memory_range_is_clear", "Memory_clear_mask_bits"}
SCRATCHPAD_PAIR = {"Stack_switch_scratchpad", "Stack_restore_scratchpad"}
BLOCK_SOURCE = "src/main/cd_loader.c"
PAIR_SOURCE = "src/main/game_states.c"


def test_the_list_is_the_nine_of_the_block_and_the_scratchpad_pair():
    assert handasm.MEMBERS == {BLOCK_SOURCE: ("main/cd_loader", BLOCK_NINE),
                               PAIR_SOURCE: ("main/game_states", SCRATCHPAD_PAIR)}
    assert handasm.NAMES == BLOCK_NINE | SCRATCHPAD_PAIR
    assert handasm.census_key("main/cd_loader:Memory_range_is_clear")
    assert handasm.census_key("main/cd_loader:Memory_copy_blocks32")
    assert handasm.census_key("main/cd_loader:func_800176DC")  # pinned census
    assert not handasm.census_key("main/game_states:func_800176DC")
    assert not handasm.census_key("main/cd_loader:Fade_draw_overlay")      # the rest of the unit is open
    assert not handasm.census_key("main/game_80012345:Memory_range_zero")
    assert handasm.census_key("main/game_states:Stack_switch_scratchpad")
    assert handasm.census_key("main/game_states:Stack_restore_scratchpad")
    assert not handasm.census_key("main/game_states:Screen_curtain_draw")    # the rest of game_states is open
    assert not handasm.census_key("main/cd_loader:Stack_switch_scratchpad")  # each name only in its own file
    # a census of a revision before m7-filenames1 keys them by the old file stems
    assert handasm.census_key("main/game_80017618:Memory_range_zero")
    assert handasm.census_key("main/game_80017618:func_800176DC")
    assert handasm.census_key("main/game_800155A4:Stack_switch_scratchpad")
    assert not handasm.census_key("main/game_800155A4:Memory_range_zero")
    assert not handasm.census_key("main/game_80017618:Fade_draw_overlay")
    assert not handasm.census_key("main/game_states:Stack_switch_high")
    assert handasm.in_source(BLOCK_SOURCE, "Stack_switch_high")
    assert handasm.in_source("/tmp/x/src/main/cd_loader.c", "Stack_switch_high")
    assert not handasm.in_source(BLOCK_SOURCE, "Sound_init")
    assert not handasm.in_source("src/main/game_8001.c", "Stack_switch_high")
    assert handasm.in_source(PAIR_SOURCE, "Stack_restore_scratchpad")
    assert not handasm.in_source(PAIR_SOURCE, "Stack_switch_high")
    assert not handasm.in_source(BLOCK_SOURCE, "Stack_switch_scratchpad")
    assert handasm.names_in("/w/" + PAIR_SOURCE) == SCRATCHPAD_PAIR and handasm.names_in("src/main/x.c") == frozenset()


@needs_cpp
def test_progress_counts_only_functional_block_functions_as_handasm(tmp_path):
    src = tmp_path / BLOCK_SOURCE
    src.parent.mkdir(parents=True)
    src.write_text(BLOCK)
    flags = [*FLAGS, f"-I{tmp_path}"]
    tiers = progress.source_tiers(BLOCK_SOURCE, flags, tmp_path, fakematch_tier=True)
    assert tiers["Memory_range_zero"] == "handasm"          # FUNCTIONAL form, on the list
    assert tiers["Fade_draw_overlay"] == "functional"       # FUNCTIONAL form, not on the list
    assert tiers["Memory_range_clear"] == "asm"             # only the FUNCTIONAL form is relabelled
    assert tiers["Memory_clear_mask_bits"] == "matching"    # a match would show as such (R4 forbids it; the tier never hides it)
    # without the full tier split (tools/next.py's view) the form is plain FUNCTIONAL
    assert progress.source_tiers(BLOCK_SOURCE, flags, tmp_path)["Memory_range_zero"] == "functional"
    # the same names in another file are not the block
    other = tmp_path / "src/main/game_other.c"
    other.write_text(BLOCK)
    assert progress.source_tiers("src/main/game_other.c", flags, tmp_path, fakematch_tier=True)["Memory_range_zero"] == "functional"


def test_handasm_is_counted_apart_and_not_credited(tmp_path):
    units = [({"category": "main"}, {"a": ("matching", 4), "b": ("handasm", 4), "c": ("functional", 4), "d": ("asm", 4)})]
    t = progress.totals(units)
    assert t["main"]["handasm"] == [1, 4] and t["main"]["functional"] == [1, 4] and "handasm" not in progress.DONE_TIERS
    line = [ln for ln in progress.format_table(t).splitlines() if ln.startswith("main")][0]
    assert line.split()[6] == "1" and " 25.00" in line       # the handasm column; 1 of 4 credited
    header = progress.csv_header()
    assert header[-12:] == [f"{c}_{u}_handasm" for c in ("total", *progress.CATEGORIES) for u in ("funcs", "bytes")]
    assert progress.csv_row(t, "2026-12-16", "x")["main_funcs_handasm"] == 1


def test_an_old_csv_without_the_handasm_columns_migrates(tmp_path):
    header = progress.csv_header()
    before = [c for c in header if not c.endswith("_handasm")]
    path = tmp_path / "progress.csv"
    old_row = ",".join(["2026-12-15", "a"] + ["0"] * (len(before) - 2))
    path.write_text(",".join(before) + "\n" + old_row + "\n")
    zero = {c: {k: [0, 0] for k in progress.TIERS} for c in (*progress.CATEGORIES, "total")}
    assert progress.append_row(path, progress.csv_row(zero, "2026-12-16", "b")) is False
    assert path.read_text().splitlines()[0].split(",") == header and path.read_text().splitlines()[1] == old_row
    zero["total"]["handasm"] = [9, 540]
    assert progress.append_row(path, progress.csv_row(zero, "2026-12-17", "c")) is True
    _, rows = progress.read_rows(path)
    assert rows[0]["total_funcs_handasm"] == "0" and rows[1]["total_funcs_handasm"] == "9"


def test_handasm_ranks_with_functional():
    pairs = [("main", "f", "f", "functional", "handasm"), ("main", "g", "g", "handasm", "functional"),
             ("main", "h", "h", "handasm", "asm")]
    dem, promo = demotecheck.judge(pairs, named=set())
    assert promo == 0 and [d[1] for d in dem] == ["h"]
    assert demotecheck.LABEL["handasm"] == reportfill.LABEL["handasm"] == "HANDASM"
    assert reportfill.RANK == demotecheck.RANK


@needs_cpp
@pytest.mark.parametrize("source", sorted(handasm.MEMBERS))
def test_the_real_sources_hold_exactly_their_handasm_functions(source):
    unit, names = handasm.MEMBERS[source]
    flags = progress.unit_cpp_flags(unit, source)
    tiers = progress.source_tiers(source, flags, ROOT, fakematch_tier=True)
    assert {n for n, t in tiers.items() if t == "handasm"} == names
