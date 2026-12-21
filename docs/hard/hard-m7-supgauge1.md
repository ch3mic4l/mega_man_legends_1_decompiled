# m7-supgauge1 r1: Support_draw_weapon_gauge (F248), typed panel and packet records

Unit `src/ovl/support/support_screen.c` (gcc 2.7.2-psx, `-O2 -G0`), 892 B. Claude Opus 5.5, branch `decomp`, 2026-12-04, 09:37 to 11:20 PST.

**Result: FUNCTIONAL, 196 → 40 lines** (`tools/diff.py --nonmatching`; best before 137, 844 B). The same body is byte-identical once the unit declares
`D_80098934` as a scalar (MJS `261204-110120-a05e3e`: `make check` green, `tools/diff.py` MATCH for this function and `Support_draw_frame`, in that job's clone only).

## What is left: one declaration

`include/support.h:72` declares `extern u32 D_80098934[1]`. At `-G0` an array element at offset 0 makes cc1 keep the word's address in a register across the two bar
packets; the original reads the word by its own `lui`/`lw` each time, which only a scalar gives (`config/xdecl_exceptions.yaml` records the same for
`title_backdrop.c`, `title_menu_draw.c` and st0b). To land it:

1. `include/support.h`: drop the `[1]` line (`src/main/game_states.c` includes the header and has its own `[]` declaration); declare `extern u32 D_80098934;` in `text.c`.
2. `text.c`: `D_80098934[0]` → `D_80098934` in `Support_draw_frame` (stays MATCH) and five times in `Support_draw_weapon_list` (F247, FUNCTIONAL).
3. Remove the gauge's `#ifdef NON_MATCHING`; add the `xdecl_exceptions` row.

Step 2 edits the body of `Support_draw_weapon_list`, which this task's brief excluded, so it was not done. The alternative is a source file of its own for the gauge.
Tier on landing: `bottom` carries the panel's y over the texture stores (the asm does the same): FAKEMATCH(carry-temp) with the whole test.
That carry temp is the form refused on 2026-11-02 ([M15], `docs/lane-rules-history.md`).
A form without it (`poly->y2 = poly->y3 = panel->y + top + 8;` where `bottom` is read) also gives the original bytes, but fails the overlap rows.
Evidence, MJS `261204-145019-245fd9` at `072f37ed65`, that job's clone only: `make check` green and `tools/diff.py` MATCH; the functest aborts in scene 2665
(overlap class 2, the packet over the buffer word `D_80098934`, pool 0x800988CC): the early y store changes the buffer pointer before the link reads it.
The form that reads y at the late store instead does not give the original bytes (the overlay is 12 B short) and fails 9 scenes of overlap class 1 (MJS `261204-141451-ce39cf`).

**Landed (m7-supgauge2, SUP-Q1 (a), user 2026-12-04):** the scalar is declared in `text.c` and the gauge is FAKEMATCH(carry-temp). `xdeclcheck` asked for no exceptions row.

## The fields the asm reads and writes, in order

| access | width | other readers |
|---|---|---|
| `SupScreen.f0A` (0x801DC212), the scroll count | `lh` | `Support_draw_weapon_list` |
| scratchpad +0x70, the next free primitive (read, then + 0x28) | word | every packet writer |
| packet tag (0x09000000), then r0..code (0x2C808080) | word, word | the GPU list |
| panel x (0x801DC26C, state block +0x64): x2, x0; read again: x3, x1 | `lhu`; `sh` | `Support_draw_weapon_list`, `Support_roll_change_weapon`, `Support_roll_enhance_weapon` |
| panel y (0x801DC26E): y1, y0; read again before the texture stores: y3, y2 after them | `lhu`; `sh` | `Support_draw_weapon_list` (the two roll routines only write it) |
| u, v bytes, clut, tpage | `sb`, `sh` | the GPU list |
| `D_80098934`, then `SupDB.ot[2]` (+0x78) twice | word | every packet writer of the file |

The marker (the packet of a full-length entry) reads the buffer word after all its stores. The bar and its end cap read it before clut, tpage and the lower y.

## What moved it

| form | lines |
|---|---|
| committed body (accessor functions with barriers) | 196 |
| plain `POLY_FT4` fields, `SUPSCR` panel, shared locals | 207 |
| panel as a two-halfword record | 161 |
| with the buffer pointer in the link's own block, and locals for the row and the right edge | 66 |
| scalar `D_80098934` | 33 |
| the marker reads the panel through the state block, with a row local of its own | 0 (the 21 lines left are symbol names) |

x is at offset 0 of the panel record, so cc1 keeps its address in a register; y folds to its own `lui`. The marker reaches x at +0x64 of the state block and folds
both. The pool word is copied to the packet pointer (`next`), which gives the original's `move`.

350 scored builds (some repeat a form under the other declaration): MJS `261204-094114-bf6255`, `261204-094625-6b8672`, `261204-100127-6a9aa7`, `261204-100834-f6d9f8`,
`261204-101233-568a82`, `261204-101921-5adfa7`.
