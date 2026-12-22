# m7-stagefam7 r1: four stage families (lane3)

Baseline: lane3 at `cc0d253ae` (master merged; merge-base `867cbf2f1`). Every member was FUNCTIONAL at the baseline and
was measured with `tools/diff.py --nonmatching` before any source edit. Figures are differing lines (score); a 0 for a
FUNCTIONAL body is an asm measurement of that body, not approval of its form.

## Step 0

| Family | Members: lines (score), size when different | Best member | Earlier rounds | Decision |
|---|---|---|---|---|
| 252 B | st0e `func_80100BAC` 0 (0); st14 `func_8010E0B0` 0 (0) | either (0) | `hard-m7-farmhits23.md` (both), `hard-m7-stageasm45.md`, `hard-m7-families2.md` | **Excluded.** Both zeros come from the D7 held pointer `sub = rec + 0x500` (single-use, src/ovl/st0e/stage_entry_and_cutscene.c); the plain form is 236/252 B. No new device-free angle in the pooled rounds. |
| 520 B | st0b `func_80115270` 74 (3048) 540/520 B; st0e `func_8010DC00` 74 (3048) 540/520 B | both equal | `hard-m7-swfix7.md`, `hard-m7-nearmiss1.md` (st0b); `hard-m7-farmhits24.md`, `hard-m7-stageasm8.md` (st0e) | **In.** New angle: one row pointer for both arms. **MATCHED** (below). |
| 668 B | st0a `func_80110AC4`, st0b `func_801102A4`, st17 `func_801114E4`, st19 `func_8010A924`: each 172 (12825) 688/668 B | all equal | `hard-m7-farmhits16.md` (st19 676 B, score 3840), `hard-m7-farmhits17.md` (permuter already run: st19 best 2165, st0a 2215), `hard-m7-stageasm34/37/44/48/50/55.md` ("no further fresh device-free technique") | **Excluded.** Permuter already searched; 172 lines is past the 8-line limit for a new run; no new angle. |
| 764 B | st0a `func_80110D60`, st0b `func_80110540`, st17 `func_80111780`, st19 `func_8010ABC0`: each 175 (12246) 712/764 B | all equal | `hard-m7-farmhits24.md` (st19 best 96 lines, 772 B, score 3060, with an `s16 v[8]` device), stageasm rounds ("no further fresh idea") | **Excluded.** The closest honest form is 175 lines; the 96-line figure needs a device; no new angle. |

## 520 B: MATCH (both copies)

The FUNCTIONAL body had one pointer per arm (`StgSparkRowA *a` / `StgSparkRowB *b`). cc1 hoisted both rows' addresses
out of the loop (74 lines, 20 B over). The target hoists only `idx * 0x14` and sets one register in each arm. The new
form sets one `StgSparkRow *row` in both arms, so that cc1 keeps that one register. `StgSparkRow` is a union of the two row
types and `StgSparkHead`, the twelve bytes they share (speed, three halfwords, the word f8).
After the if/else, the shared fields are read through `row->head`,
which is the common initial sequence. With `pos` typed as the `s16 *` parameter itself (no copy into a local), the idx/pos
register swap went away. Both copies are byte-identical with `make check`, and both functests are kept and pass.

Device check: the form has no pad local, no volatile and no order shuffle. `row` is used for 5+ field accesses in each
path, so it is not a D7 single-use hold. The union is the honest type for a pointer into one of two tables whose rows
share a head; it is not a fake record view.

**Candidates for the same form (not listed in this task, not touched):** the 0x1000 sibling spawners st0b
`func_80115068` and st0e `func_8010D9F8`. They have the same two arms with one pointer per arm.
