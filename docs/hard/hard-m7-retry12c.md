# hard.md continued: m7-retry12c

## m7-retry12c r1 (lane6, 2026-11-03): main FUNCTIONAL retries under the 11-01..11-03 rulings

Pool: the FUNCTIONALs of main `game.c`, `game_800155A4.c` and `game_8001DDE4.c`, closest first, free files only.
Figures are `tools/diff.py FUNC --nonmatching --by-name` (lines, size, score). No function was made MATCHING; the
tries below were made in place and the files left unchanged.

| Function | File | Figures | Why it stays | Next |
|---|---|---|---|---|
| `func_800131FC` | main/game | committed (zero-index device) 2 reloc lines; best honest form **8 lines, 104 vs 112 B, score 240** | new form: the task record as a sized two-byte struct (`state`, `sub`) read and written by field, its address passed to the handler. The loop shape is now the original's (no hoist, no merged address); the 8 lines are only addressing: at -G32 cc1 makes the 2-byte record `$gp`-relative (`sb zero,%gp_rel`, `lb %gp_rel`), the original uses absolute `lui`/`%lo` per access with no CSE. At `-G 0` (and with an unsized `[]` record) cc1 CSEs the address into `s0`: 23 lines, 120 B. So the original treated the symbol as small (no CSE) but the assembler placed it absolute: the D1 extern-addressing class (as `Frame_vsync_cb`), not a form problem. A sized struct of more than 32 bytes is not honest (`Pool_class40_in_use` starts 4 bytes later). Earlier: mainretry1, devsweep1, retry3a (17-22 lines) | D1 question in the report |
| `func_80012BC4` | main/game | committed form 25 lines, 192 vs 188 B (score 1425) | the original reads the TCB base through the kernel table of tables (`li t2,0x100` before the loop, `lw v0,0x10(t2)` early in each iteration). New tries: both reads as `*PS1_KUSEG_P(u32, PS1_KVAR_TCB)` 32 lines, 184 B; a table-of-tables pointer `u32 *tot = PS1_KUSEG_P(u32, 0x100)` with `tot[4]` before and in the loop 31 lines, 184 B (`t2 = 0x100` now right, but the in-loop load is scheduled after the `gp` store and the registers rotate). The early-load ruling (11-03) needs an opaque call; the loop has none | none |
| `Title_toggle_stage` | main/game | 10 lines (score 365, unchanged) | cc1's scheduler hoists `li v0,-0x80` and the `func_800155A4` address above the `B61` store. The `B92`-first store order gives 8 lines but is not the original's order (the original stores `B61` then `B92`, the source order already); no other independent-store order exists. Not a ruling form | none |
| `func_800137D4` | main/game | 8 lines (score 250, unchanged) | the original forms `Main_ordering_tables + 0x3FFC` first and then adds the scaled index; new try: the tail-first 2-D view `&((u32 (*)[0x1000])&Main_ordering_tables[0xFFF])[b][0]` is also 8 lines (the same `a0`/`a1` order as the committed form). Same pattern as support `func_801D8490` (retry12b) | none |
| `func_80015DB4` | main/game_800155A4 | 18 lines (score 300, unchanged) | the same `a0`/`a1` swap; swfix18 logged 12 variants and 5 index sums, the permuter 172k iterations with nothing; no 11-01..11-03 form applies. Not retried | none |
| `func_8001E4C4` | main/game_8001DDE4 | 6 lines (score 38, unchanged) | an `s1`/`s2` register swap; loop shapes and the permuter are exhausted (earlier logs); none of the new forms changes the allocation order. Not retried | none |
| `func_8001E968` | main/game_8001DDE4 | 25 lines (score 133) | the device-bound do-while, 20+ lines in every honest form (mainninth1, swfix25/26/27, farmhits6). Not retried | none |
| `Frame_vsync_cb` | main/game | 7 lines, 36 vs 40 B | the volatile count needs a `%hi` per access: a volatile `-G0` cut (D1, not authorised here) | none |
| `func_800133D8` | main/game | 9 lines, 52 vs 64 B | a `$gp`-relative access at the D1 `-G` boundary (farmperm4) | none |
| `func_80011C90` | main/game | 51 lines, 620 vs 628 B | the same D1 volatile/`-G` boundary plus the boot frame loop; too far for the time box | none |
| `func_80016E90` | main/game_800155A4 | 74 lines, 328 vs 324 B | array-base lifetime; the scalar and `-G` experiments are D1 (mainleast1, mainold1) | none |
| `func_800175D8`, `func_800175FC` | main/game_800155A4 | 6 and 4 lines, 8 vs 32 B and 8 vs 24 B | stack-switch stubs (`$sp` writes C cannot express) | none |
| `func_8001E550` | main/game_8001DDE4 | 60 lines, 364 vs 368 B | reads a never-assigned stack word (`a[3]`): UB, stays FUNCTIONAL (mainsecond4) | none |

No family port: nothing matched, so `tools/families.py` copies were not touched.
