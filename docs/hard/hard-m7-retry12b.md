# hard.md continued: m7-retry12b

## m7-retry12b r1 (lane6, 2026-11-03): FUNCTIONAL retries in main `actor_anim.c` / `nearobj_slots.c` and support `text.c`

Pool: the FUNCTIONALs of main `actor_anim.c` and `nearobj_slots.c` and of support `text.c`, closest first, free files
only. Figures are `tools/diff.py --nonmatching` (lines, size, score) on a fresh ELF. No function was made MATCHING; the
tries below were made in place and the files left unchanged.

| Function | File | Figures | Why it stays | Next |
|---|---|---|---|---|
| `func_801D9388` | support/support_screen | best honest form 34 lines, 392 vs 380 B | the original sets `s3 = 0x200` once before the loop and uses it for one store only; every honest form (a `const` local at the top for all three uses or for the +0x28 use only, a block-scope `const` in the loop, all literals, each with the tail stores in the three free orders of 11-01) gives 34-37 lines: gcc hoists the constant and strength-reduces `&D_801DC0AE[index]` into a +2 pointer. The loop matches only with a non-const `scale = 0x200` assigned in each iteration (the refused parked constant); even then the tail is 7 lines off (376 vs 380 B) because the original reads the selection (`lb D_800B5322`, `lhu`) before both zero stores, an early read with no opaque call (11-03 does not cover it) | none |
| `func_801D8490` | support/support_screen | 8 lines, 148 B, score 250 (unchanged) | new tries: the `ot` local with the 2D-array ends `&((u32 (*)[0x1000])D_800A4D40)[i][0xFFF]` copied from main `func_800137D4` (itself FUNCTIONAL), and an `s32 buf` local with 2D-array ends: both 8 lines. The original puts `D_800A4D40` in `a0` and the byte in `a1` and forms base + index twice; ours adds 0x3FFC to the index first. Earlier: swfix13/15/18, leftover1, farmhits22/25 (45 min permuter, best 115) | none |
| `func_80035724` | main/nearobj_slots | 17 lines, 432 vs 452 B (unchanged) | gcc cross-jumps the common tail of the two `side` arms (the last position copy and the hit-slot address); the original keeps both arms whole. New tries: `s16 hp` (30 lines, 436 B), `idx << 3` in one arm, the slot address first in one arm, the `hp` read in each arm (each 17 lines, 432 B), `s16 hp` read in each arm (19 lines, 444 B, still cross-jumped, plus an `lhu`/`sll`/`sra`). Earlier: about 40 variants and a 32 min permuter (mainrule1) | none |
| `Actor_bone_pose_build` | main/actor_anim | | 8-byte frame hole at sp+0x30 with no sibling (devsweep2, mainsecond2): D5, not retried | none |
| `func_80035508` | main/nearobj_slots | byte-identical with the pad word `sxy[1]` | no sibling shares the pad (m7-lane6big12); not retried | none |
| `func_80033F04` | main/actor_anim | | gp-relative against absolute `sym+offset` extern (D1); the single-member struct near match is a device; not retried | none |
| `func_800329D4` | main/actor_anim | historical (`hard-m7-mainbig6.md:40`): 522 -> 474 lines, 2008 / 1996 B (explicit padded vectors, word extraction) | not retried here. No refused device: the gap is structural (the original unpacks in place on the scratchpad, dispatches through a table and allocates registers differently), far past the 8-line permuter bar | none |
| `func_801DA7DC`, `func_801D9C74` | support/support_screen | 196 and 574 lines | too far for the time box; not retried | none |
