"""tools/tablesum.py (m7-retrolint3): totals against the rows of their tables: a total row, a total line beside a table, a row subset with
its functions and bytes, and a report summary's count against a function inventory. Each form: pass, fail, and the cited review's real
example (m7-bytepair1 r1, m7-retry33a r1) as a fixture."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import reportlint  # noqa: E402
import tablesum  # noqa: E402

TABLE = """| unit | functions | bytes |
|---|---:|---:|
| st00 | 3 | 1,200 |
| st01 | 2 | 800 |
| **all** | **{n}** | **{b}** |
"""


def test_a_total_row_that_sums_passes_and_one_that_does_not_is_named():
    assert tablesum.check(TABLE.format(n=5, b="2,000")) == []
    hits = tablesum.check(TABLE.format(n=6, b="2,000"))
    assert hits == [(5, "the total row says 6 under `functions`; the 2 row(s) above it sum to 5")]


def test_a_total_row_over_a_side_by_side_table_sums_both_halves():
    text = "| u | n | B | u | n | B |\n|---|---|---|---|---|---|\n| a | 1 | 10 | c | 3 | 30 |\n| b | 2 | 20 | d | 4 | 40 |\n| **all** | **10** | **100** | | | |\n"
    assert tablesum.check(text) == []


def test_a_column_with_a_word_in_it_is_not_summed():
    text = "| unit | functions |\n|---|---|\n| st00 | 3 |\n| st01 | some |\n| **total** | **9** |\n"
    assert tablesum.check(text) == []


def test_a_total_line_beside_the_table():
    good = TABLE.format(n=5, b="2,000") + "\nIn total 5 functions (2,000 B).\n"
    bad = TABLE.format(n=5, b="2,000") + "\nIn total 7 functions, 2,100 B.\n"
    prose = TABLE.format(n=5, b="2,000") + "\nThe total matching count went 5131 -> 5207 functions; 56.79 % in all.\n"   # m7-sonnetfam r1: no total beside its count
    assert tablesum.check(good) == [] and tablesum.check(prose) == []
    assert [h[0] for h in tablesum.check(bad)] == [7, 7]


RANKED = """| # | form | rows | bytes | match now | bytes now | kind |
|---|---|---:|---:|---:|---:|---|
| 1 | D16 | 83 | 53,168 | 29 | 15,936 | layout |
| 2 | cast-read | 35 | 19,532 | 13 | 7,976 | layout |
| 3 | views | 15 | 7,824 | 15 | 7,824 | layout |
| 5 | D10 comment | 17 | 6,240 | 17 | 6,240 | style |
| 7 | D12 | 3 | 792 | 3 | 792 | style |
| Q1 | rodata | 1 | 360 | 0 | 0 | tooling |

"""


def test_a_row_subset_that_sums_passes_and_one_that_does_not_is_named():
    assert tablesum.check(RANKED + "The style rows (5, 7) are **20 functions, 7,032 B**. Rows 1-3 are 57 functions, 31,736 B.\n") == []
    hits = tablesum.check(RANKED + "The style rows (5, 7) are **22 functions, 6,340 B**.\n")
    assert len(hits) == 1 and hits[0][0] == 10 and "20 / 7,032 B" in hits[0][1]


def test_a_row_subset_naming_rows_the_table_lacks_is_not_read():
    assert tablesum.check(RANKED + "Rows (5, 9) are 1 functions, 2 B.\n") == []


# review m7-retrolint3 P2: a function total matched any numeric column (the `#` column too), and a row subset any adjacent pair; the review's
# probe passed `3 functions` (the sum of `#`) and `3 functions, 10 B` (`#` beside the function counts). The totals are 10 and 20 B.
NUMBERED = "| # | functions | bytes |\n|---|---:|---:|\n| 1 | 5 | 8 |\n| 2 | 5 | 12 |\n\n"


def test_a_function_total_is_read_against_the_function_column_not_the_number_column():
    hits = tablesum.check(NUMBERED + "In total 3 functions, 20 B.\n")
    assert [h[0] for h in hits] == [6] and "says 3 functions" in hits[0][1]
    assert tablesum.check(NUMBERED + "In total 10 functions, 20 B.\n") == []
    assert [h[0] for h in tablesum.check(NUMBERED + "In total 2 functions, 20 B.\n")] == [6]   # 2 rows, but each row is 5 functions


def test_a_row_subset_pairs_a_count_column_with_a_byte_column_never_the_number_column():
    hits = tablesum.check(NUMBERED + "Rows (1, 2) are 3 functions, 10 B.\n")
    assert len(hits) == 1 and hits[0][0] == 6 and "10 / 20 B" in hits[0][1]
    assert tablesum.check(NUMBERED + "Rows (1, 2) are 10 functions, 20 B.\n") == []


# review m7-retrolint3fix P2: with no column headed for functions, count_cols fell back to every other numeric column; the review's probe
# (`# / function / tests / bytes`, two named functions with five tests each) passed `10 functions` (the tests' sum) in both claim forms and
# refused the correct two-function subset. Only a function-count header or a census label counts; one-function rows give the row count.
MIXED = "| # | function | tests | bytes |\n|---|---|---:|---:|\n| 1 | `func_80010000` | 5 | 8 |\n| 2 | `func_80010100` | 5 | 12 |\n\n"


def test_a_mixed_unit_table_reads_functions_from_the_named_rows_not_another_count_column():
    hits = tablesum.check(MIXED + "In total 10 functions, 20 B.\n")
    assert [h[0] for h in hits] == [6] and "it has 2 rows, one function each" in hits[0][1]
    assert tablesum.check(MIXED + "In total 2 functions, 20 B.\n") == []
    hits = tablesum.check(MIXED + "Rows (1, 2) are 10 functions, 20 B.\n")
    assert len(hits) == 1 and hits[0][0] == 6 and "2 / 20 B (one function per row)" in hits[0][1]
    assert tablesum.check(MIXED + "Rows (1, 2) are 2 functions, 20 B.\n") == []


def test_a_count_column_that_names_no_functions_is_not_checked():
    tests_only = "| # | unit | tests | bytes |\n|---|---|---:|---:|\n| 1 | st00 | 5 | 8 |\n| 2 | st01 | 5 | 12 |\n\n"
    assert tablesum.check(tests_only + "In total 7 functions, 20 B.\n") == []
    assert tablesum.check(tests_only + "Rows (1, 2) are 7 functions, 20 B.\n") == []


def test_a_row_count_stands_for_functions_only_when_each_row_names_one():
    named = "| function | bytes |\n|---|---:|\n| `func_80010000` | 8 |\n| `func_80010100` | 12 |\n\n"
    assert tablesum.check(named + "In total 2 functions, 20 B.\n") == []
    assert [h[0] for h in tablesum.check(named + "In total 3 functions, 20 B.\n")] == [6]


# m7-bytepair1 r1 (docs/ruling-candidates.md at f65243109, the rows and rollups as written, other columns shortened): the family moved from
# group 2 to group 5 and the rollups were not recomputed; the review summed the rows to 25 / 8,800 B and 70 / 37,040 B.
BYTEPAIR1 = """| # | form a ruling refused | refused | rows | bytes | match now | bytes now | kind | the ruling it would take |
|---|---|---|---:|---:|---:|---:|---|---|
| 1 | cast word store (D16) | 11-04 | 83 | 53,168 | 29 | 15,936 | layout | D16 |
| 2 | cast read (`cast-read`) | 11-03 | 35 | 19,532 | 13 | 7,976 | layout | cast-read |
| 3 | record views | 11-09 | 15 | 7,824 | 15 | 7,824 | layout | view |
| 4 | StgRec +0x15C (D14) | 11-04 | 17 | 7,004 | 12 | 5,060 | layout | D14 |
| 5 | FUNCTIONAL comment (D10) | (lint) | 17 | 6,240 | 17 | 6,240 | style | marker |
| 7 | identical if/else arms (D12) | 11-02 | 3 | 792 | 3 | 792 | style | identical-arms |
| 8 | in-loop temp (Frame R3) | 11-11 | 1 | 648 | 1 | 648 | style | loop-temp |
| 9 | unused local (D5) | 10-23 | 1 | 464 | 1 | 464 | style | D5 |
| 11 | cancelling statements (D2) | 10-23 | 1 | 304 | 1 | 304 | style | cancel-pair |
| 12 | narrowed parameters | 11-04 | 1 | 276 | 1 | 276 | style | narrow-local |
| 13 | local union | 11-09 | 1 | 244 | 1 | 244 | layout | local-union |
| 14 | pair copy | 11-02 | 1 | 76 | 1 | 76 | style | pair-copy |

The style-only rows (5, 7, 8, 9, 11, 12, 14) are **{style}**. FAKEMATCH would fit them with no risk to the PC build.
The layout rows (1, 2, 3, 4, 13) are **{layout}** that match today. No layout row is recommended as MATCHING.
"""


def test_bytepair1_r1_rollups_that_no_longer_sum_are_found_and_the_fix_passes():
    bad = tablesum.check(BYTEPAIR1.format(style="22 functions, 6,340 B", layout="73 functions, 39,500 B"))
    assert [h[0] for h in bad] == [16, 17]
    assert "25 / 8,800 B" in bad[0][1] and "70 / 37,040 B" in bad[1][1]
    assert tablesum.check(BYTEPAIR1.format(style="25 functions, 8,800 B", layout="70 functions, 37,040 B")) == []


# m7-retry33a r1 (lane4's report, its summary as reviewed and its three inventories, shortened): the summary said 20 / 11 / 10, the tables
# name 19 / 12 / 9 functions.
RETRY33A = """# m7-retry33a r1 report (lane4)

## Summary

- **31 functions became FAKEMATCH and none became MATCHING.** {asis} of them were byte-identical as written once unwrapped in the real build. The other {new} got a new form in an allowed class.
- **Tries:** 21 rows with a new form. 12 succeeded and {miss} missed. One farm permuter job ran, with no zero result.
- **Triage:** 9 rows were skipped by class. 5 rows were byte-identical as written but are outside the allowed classes. Task items 1 (claims row) and 2 (new forms) done.

## Per function

### Byte-identical as written (the FUNCTIONAL body unwrapped)

| Function | Class | Functest |
|---|---|---|
| st06 `func_80116048`, `func_801160B4`, `func_80116294`, `func_8011692C`, `func_80116760` | D7 | kept |
| st19 `func_80113134`, `func_80113930` | D7 | kept |
| st19 `func_8011327C` | D7, addr-across-call | kept |
| st06 `func_8010A020`, st0b `func_80107F78`, st11 `func_801022CC` | countdown-row | kept |
| main `Camera_aim_at_target`, st13 `func_80102280`, main `func_80067D10` | frame-pad | kept; `func_80067D10` got a new test |
| st09 `func_8010E94C`, st1a `func_8010EB74`, st13 `func_8010F4A0` | D7 | restored |
| st0c `func_801028DC`, st10 `func_80101F5C` | D7 | new tests copied from st05 `func_8010B438` |

### New forms (byte-identical; `make check` green)

| Function | Class | Form |
|---|---|---|
| st1d `func_80101DFC` | D7 | `fx->f5A` replaces `((u8 *)rec)[0x43A]` |
| main `Dbg_menu_step_special_weapon` | carry-temp | read before the `Debug_text_page` store |
| st11 `func_8010011C` | F354 | as in st1e `Stg_entry_setup` |
| main `func_8001A6DC` | reload-block | restored |
| main `func_800433FC` | frame-pad | restored |
| main `Game_run_frame_loop` | volatile | `extern volatile s32 Draw_sync_last` |
| st02 `func_8010469C` | carry-temp | clut first |
| st12 `func_801019EC` | frame-pad, carry-temp | `u8 pad[16]` |
| shl_04 `func_800D8AE4` | frame-pad | `u8 pad[24]` |
| st09 `func_8010E248`, st1a `func_8010E470` | reload-block | zero forms |
| st13 `func_80100CA0` | addr-across-call | `tab->f10` |

### Misses (tried)

- st00 `func_801129D4`: matches only with D16 (Q1).
- main `func_80050C2C`: register allocation.
- main `Player_step_request`: size change.
- shl_06 `func_800D8854`: 12 to 14 lines.
- main `func_80051F08`: a pad gives 26 lines.
- main `func_8005CCF4`: size.
- main `func_80017B24`: 21 lines and size.
- main `Sound_command_start_sequence`: the held address gives 5 lines.
- st16 `func_80100A7C`: the parked mask gives 14 lines.

## Checks

- `make check`: all 251 files byte-identical.
"""


def summary_check(text):
    return tablesum.check(text, summary=True, summary_rows=reportlint.summary_lines(text.splitlines()))


def test_retry33a_r1_summary_counts_against_its_inventories():
    bad = summary_check(RETRY33A.format(asis=20, new=11, miss=10))
    assert [(h[0], h[1].split(";")[0]) for h in bad] == [(5, "says 11 new form..."), (5, "says 20 byte-identical as..."), (6, "says 10 miss...")]
    assert "names 19 functions" in bad[1][1] and "names 12 functions" in bad[0][1] and "names 9 functions" in bad[2][1]
    assert summary_check(RETRY33A.format(asis=19, new=12, miss=9)) == []          # `21 rows with a new form`, `5 rows were ...`, `items 1 and 2`: other counts


def test_the_section_rule_reads_only_reports_and_only_inventories():
    assert tablesum.check(RETRY33A.format(asis=20, new=11, miss=10)) == []        # a doc: no summary to read
    mixed = "## Summary\n\n3 open questions remain.\n\n## Open questions\n\n- `func_80010000`: a\n- the rest: b\n"
    assert summary_check(mixed) == []                                              # not every item names a function


def test_the_cli_exit_codes(tmp_path):
    ok, bad = tmp_path / "ok.md", tmp_path / "bad.md"
    ok.write_text(TABLE.format(n=5, b="2,000"))
    bad.write_text(TABLE.format(n=6, b="2,000"))
    run = lambda *a: subprocess.run([sys.executable, str(ROOT / "tools/tablesum.py"), *a], capture_output=True, text=True)  # noqa: E731
    assert run(str(ok)).returncode == 0
    r = run(str(bad))
    assert r.returncode == 1 and r.stdout.startswith(f"{bad}:5: the total row says 6") and r.stdout.rstrip().endswith("tablesum: 1 finding")
    assert run().returncode == 2 and run(str(tmp_path / "none.md")).returncode == 2
