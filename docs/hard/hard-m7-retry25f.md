# m7-retry25f: the one miss (st05 `func_80116A2C`)

Lane 6 (mml-coder6), r2, measured 2026-11-10. r1 promoted twelve census-listed FUNCTIONALs; review r1 (P2) found that st05 `func_80116A2C`
copied the fixed-point position with a struct assignment, `D_80137F58[0] = ((StgMove *)rec)->fix`, whose source and destination overlap
partly when the record sits just below `D_80137F58` (the deleted fixture's `rec = FIX - 0x20` case). A partly overlapping struct
assignment is undefined in C (6.5.16.1), so the function needs a snapshot first. The asm loads all four words (80116AA4..80116AB0)
before it stores any (80116AB4..80116AC0).

Result: **11 of 12 MATCHING**; `func_80116A2C` is back to FUNCTIONAL with its fixture and registration restored.

| Form | Figures (`tools/diff.py func_80116A2C --unit st05/leashed_route_actors`) | Why it misses |
|---|---|---|
| `StgPos32 fix = ...->fix; D_80137F58[0] = fix;` (the FUNCTIONAL body now) | 25 differing lines, score 1351, 356 B against 324 B | the PS1 compiler keeps the struct local on the stack: four loads, four stores to sp+0x18, four reloads, then the stores; frame 0x38 against 0x28 |
| four `s32` locals, loaded, then stored to `D_80137F58[0].x..w` | 17 lines, score 825, 336 B | the stores go through `lui at` + absolute `%lo` addresses, not one `a1` base; `addiu a0,s1,0xC` moves up. Close to the refused 11-02 local-pair record copy anyway |
| the same plus `StgPos32 *saved = D_80137F58` | 22 lines, score 1103, 336 B | the pointer takes s2 (a third saved register, frame 0x28 + one slot) |

The FUNCTIONAL body keeps the pos read after the scratch stores in plain source order; no `PS1_ORDER()` is needed (the PC build uses
`-fno-strict-aliasing`, and the unit takes `D_80137F58`'s address). The restored fixture passes without it: `pc-functest: PASS (15700
checks, 1 function(s))`, 1737 cases (5 literal rows, 232 overlapping placements).

## The other eleven
None holds a struct assignment between objects a deleted fixture overlapped. None of their ten deleted fixtures (the st03 one covered
st0a `func_80107700` too) had an overlapping or aliasing placement (no `overlap`/`alias` case in any of them). The struct assignments left are st04 `func_801054B0` / st10 `func_80104D84`
(`fix` into an automatic local; `sub->pos = obj->pos` inside one record at fixed, disjoint offsets 0x354 and 0x14) and st0a
`func_80104030` (`tail->pos = rec->pos`, offsets 0x35C and 0x14 of one record).
