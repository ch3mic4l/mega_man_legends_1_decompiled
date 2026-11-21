# m7-stagefam5 r1: four stage families (424, 472, 772, 920 B)

Base `867cbf2f1` (after merging master as `011792faa`). Every member was measured fresh with
`tools/diff.py --nonmatching` before any source edit. Figures are differing lines (score), with the
size when it differs from the target. All work used the normal overlay pipeline at -G0; no flag changed.

## Step 0: inventory

| Family B | Members: lines (score), size | Closest member | Earlier rounds | In or excluded |
|---|---|---|---|---|
| 424 | `st03:func_8011137C` 44 (1952) 436 B<br>`st05:func_80123878` 44 (1952) 436 B<br>`st06:func_8011FC94` 30 (1493) 420 B<br>`st08:func_8010B0A0` 43 (1947) 436 B<br>`st0c:func_80109974` 81 (6004) 504 B<br>`st12:func_80106F28` 44 (1952) 436 B<br>`st19:func_8010B64C` 44 (1952) 436 B<br>`st1b:func_8010A380` 44 (1952) 436 B | st06, 30 | `hard-m7-families3.md` (st05 permuter), `hard-m7-farmhits14.md` (st03 permuter: the 0x48 frame "needs an unused aggregate local, a device"), `hard-m7-famport3.md`, `hard-m7-smallasm2.md`, `hard-m7-sweep100.md`, stageasm rounds | **In**: new angle = s16 locals (honest 0x48 frame) plus re-reading the route heading after each f56 store, as the asm does |
| 472 | `st03:Stg_intro_step` 50 (1073) 440 B<br>`st08:func_80108D18` MATCH (0)<br>`st10:Stg_intro_step` 50 (1073) 440 B<br>`st12:func_80105DA0` 50 (1073) 440 B<br>`st13:func_80110E1C` 50 (1073) 440 B<br>`st1b:Stg_intro_step` 50 (1073) 440 B | st08, 0 (device) | `hard-m7-farmhits1.md`, `hard-m7-devsweep2.md` (st08 matches only through the `s16 turn = 0` device), `hard-m7-famport3.md`, `hard-m7-walkstops1.md`, `hard-m7-farmwalk1.md`, `hard-m7-sweep82.md`, `hard-m7-sw29.md` | **Excluded**: the only zero is a recorded device path; the other five sit at 50 after permuter and port rounds; no new angle |
| 772 | `st03:func_801125F8` 75 (4176) 728 B<br>`st05:func_8012478C` 76 (4181) 728 B<br>`st0e:func_8010714C` 76 (4181) 728 B<br>`st14:func_801115E0` 75 (4176) 728 B<br>`st1a:func_80120950` 76 (4181) 728 B | st03 / st14, 75 | `hard-m7-families4.md`, `hard-m7-farmhits24.md`, `hard-m7-sweep100.md`, stageasm rounds: the 44 B gap is a dead SVECTOR / frame pad (device) | **Excluded**: every recorded path to the missing 44 B is a frame-shaping device; no new angle |
| 920 | `st09:Stg_vram_strip_scroll` 42 (985) 892 B<br>`st0e:Stg_vram_strip_scroll` 124 (6100) 740 B<br>`st11:Stg_vram_strip_scroll` 124 (6100) 740 B<br>`st14:Stg_vram_strip_scroll` 124 (6100) 740 B | st09, 42 | `hard-m7-farmhits24.md` (permuter on the family), `hard-m7-famport2.md`, `hard-m7-famport3.md`, `hard-m7-stageasm13.md`, `-34`, `-37`, `-55` | **In**: new angle = port st09's row-indexed form to the three 124-line copies |

No permuter ran: no admitted member came within 8 lines with an unsearched form (424 best 26–28, 920 best 42).

## Results

| Family | Retained result | Trials and why they stopped |
|---|---|---|
| 424 | `st03:func_8011137C` closer FUNCTIONAL, **28 (1473) 420 B**, from 44 (1952) 436 B; functest passes. The seven other copies stay as they were. | s16 `cur`/`tgt` and a typed `St03Route` sub-record give the 0x48 frame without a pad. Re-reading `route->heading` after each f56 store follows the asm's second `lh 0xE4`. The same body on st06 measured 26 in a scratch harness (from 30), not committed: one closer member per family. A 20-line variant needed one local reused for two unrelated values only to steer allocation (a device), so it was rejected. Left: `diff` held in a different register, and the final `f44` update order. st0c (81 lines, 504 B) has a different body shape and was not tried. |
| 472 | Excluded, unchanged. | See inventory. |
| 772 | Excluded, unchanged. | See inventory. |
| 920 | `st11:Stg_vram_strip_scroll` closer FUNCTIONAL, **42 (985) 892 B**, from 124 (6100) 740 B: it now equals st09. The family functest (`st14_Stg_vram_strip_scroll`, all four copies) passes, 2161 checks. st0e/st14 stay at 124 (lane4 overlays: they change only in a MATCH commit, and the same port would bring them to 42). | `D_8010E230[row_index].field` instead of a `St11ScrollRow *row` pointer. Left: the target loads the scratchpad cursor (`lui s4,0x1f80`) in the branch delay slot after the flag test and copies each allocation through `v0` (`move s0,v0`); ours hoists the cursor and loads straight into `s0`. The row-pointer form (`St11ScrollRow *row`) was the 124-line body; only the indexing changed. |

## Remaining ranking (closest member first)

| Closest lines | Family B | Next angle |
|---|---|---|
| 0 (device) / 50 | 472 | none without a device; stays FUNCTIONAL |
| 26 (st06 scratch) / 28 (st03) | 424 | `diff` register and `f44` order; the permuter is open once a member is within 8 |
| 42 | 920 | cursor load placement; then port the form to st0e/st14 in a MATCH commit |
| 75 | 772 | none without a frame device |
