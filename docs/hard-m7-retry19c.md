# m7-retry19c: main pool functions that stay FUNCTIONAL

Lane decomp (mml-coder2), base `3d72e5190`, no master merge. Figures from `tools/diff.py FUNC --nonmatching` on the lane tree, 2026-11-08.
Pool: `game_80037534.c` (80039B80, 8003B540, 8003B4BC, 80038370, 8003A264, 8003AD14), `game_8002D004.c` (8002EA50 left over after this round's three matches) and `game_800203A8.c` (80024BAC, 800267AC).
Promoted in r1: `func_8002DDA0` (8bdb7d69a), `func_8002FA38` (2599fa641), `func_8002D320` (1ffabc7a5 + 722a29926), all `game_8002D004.c`. After the r1 review (r2) only `func_8002D320` stays MATCHING, its four list addresses now `u32` and translated only where a loop follows them; the other two are back to FUNCTIONAL (table below).

## Functions tried here

| Function | Before | Form tried | After | Why it misses |
|---|---|---|---|---|
| `func_8003A264` (336 B) | 28 lines, score 590 | The two arc compares respelled as plain arithmetic (form c: `current - goal > goal + 0x1000 - current`, its mirror). Also tried: a `goal - (current - 0x1000) < current - goal`; b `goal - current + 0x1000`; d `goal - (current - 0x1000)`; e the operands swapped with `<`; f a `(s32)` cast on `0x1000 + goal - current`. On form c: p0..p5 (the `camera->f24 = D_80098688` store at six places among the set-up stores) and c1..c4 (the `0x200` pair as chained or split assignments) | **24 lines, score 170, 336 / 336 B** (form c, committed 15e675d33); the others 170..590 | Only the `D_80098688` load is left. The target loads it after `li 0x200` and the two `0x200` stores, ours before them (`f24` is written early). Every placement of the `f24` store (p0..p5) and every spelling of the `0x200` pair (c1..c4) keeps the load above `li`. Farm permuter job `8gt6iveh` (30 min, nfs) was still queued at wrap-up (the 32-CPU quota was full of farmtest jobs). |
| `func_800267AC` (416 B) and its forwarding twin `func_80024BAC` | 22 lines, score 823 | read only: the tried list in `hard-m7-solsw94.md`, `hard-m7-farmhits26.md` and the older rows (fns after `bits[0] &=` 20 lines / 999, model after the GTE ops 42, a direct `*p` 22, an inline table index 48, the group end first, a while loop 25, the packed word read twice, three set-up orders 22 or 27) | unchanged | The register choice differs: the target puts the mask `0xFFFFFF` in s6 and the group end in s5 (ours are swapped), `fns` in s7 and the packed word in v1 (ours a0). No honest form left untried. Farm permuter job `8gt7dr57` was still queued at wrap-up. |
| `func_8003AD14` (1,068 B) | score 277 | read only: lane6big10, mainfifth1, mainbig5 and the solsw rounds measured every counter pairing | unchanged | Over 1,000 B, and the residue is the strength-reduced record counters. Farm permuter job `8gt6lupa` (30 min, 8 cores): best 195 on the permuter's own scale, no match; output not inspected for devices. |

## Returned to FUNCTIONAL after the r1 review (r2)

| Function | Matching form kept as the PC body | Temp-free forms measured | Why not MATCHING |
|---|---|---|---|
| `func_8002DDA0` (100 B) | `t0` carries word 1 across the `t.b` store and the word 3 read (`t2` dropped) | a 12-byte struct assignment from a named tail (`Word3 t = tbl[i].tail;`) 8 lines, score 283; the plain three stores in field order 7 lines, score 435, size 104 vs 100 B | The carry temp across a store is refused (11-02, 11-08). The asm stores word 2 between its reads, so a form with no read between the stores has to be one block copy, and that one misses. New functest `src/pc/functest/func_8002DDA0.c` (none existed before; 74 checks, 2 hand mutants killed). |
| `func_8002FA38` | `table += 4;` before `func_8002FE74`, its only use after the call, and the store through `MEMMAP_PTR(ENTRY_NOT_FOUND_TRAP)` | not measured (the brief returns it until ruled) | Both forms are unruled; two questions to the user in the r2 report. Functest restored from `3d72e5190` (59,181 checks, 1 hand mutant killed). If both are allowed, removing the guards makes it MATCHING with no other change. |

## Not tried (closed by a ruling or exhausted)

| Function | Score now | Reason |
|---|---|---|
| `func_8002EA50` (1,088 B) | 2,245 | Over 1,000 B, already the subject of lane6big7 and maintwentyfirst1. No new ruling opens its residue. |
| `func_80039B80` | 20 | Matches only with the constant `1` parked in a local (devicelint D4). 11-04 refused a const local without a loop, and the plain form differs. |
| `Stage_choice_increment` (132 B) | 35 | Matches only with the negated index `(u32 *)row - -(rec >> 4)` or PS1_A arithmetic, which orders the address `addu` operands. Both are devices (lane4g/4h, solsw2, nearmiss1). The honest spellings are listed in `hard-m7-lane4g.md`. |
| `Stage_choice_set` (116 B) | 60 | The same device as its twin `Stage_choice_increment`. The farm permuter (farmhits26) found nothing better than 15. |
| `func_80038370` | 10 | The 0x60-byte frame gap. No same-file sibling covers it, and 11-04 refused a cross-file sibling and an unused array (D5). |
