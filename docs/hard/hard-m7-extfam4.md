# m7-extfam4 (lane4, r1): hard log

Range base: the merge of master at the start of the task (`132d69510d`, `make check` green).

## st0f `Stg_step_player_turn_sequence` (0x80103A74, 436 B): devicelint D7 early-address kept

Carried from the m7-extfam3 r1 review (P2, inherited at `src/ovl/st0f/area_spawns_and_near_actors.c:2060`). devicelint reports
`[D7 early-address] pointer sub takes the address &rec->sub and is first used at line 2096, after a call`.
The target computes `addiu a0,s0,0x348` once, before the state switch (0x80103AA0), and reads the halfword through it
in case 4 only (0x80103B98); no call lies between the two on that path. devicelint counts the calls of case 2 in text
order (that arm breaks before the use), so the ruled R1 form (set once, used once, no call between) is not recognised.

| Try | Form | Result |
|---|---|---|
| 1 | plain `rec->sub.flags` in case 4, no local | 15 differing lines, 432 vs 436 B: the early `addiu` is lost and the jump-table targets shift |
| 2 | the pointer scoped to a `case 4: { StgSub *sub = &rec->sub; ... }` block | the same 15 lines, 432 vs 436 B |

Kept: the commented R1 form at BASE (`diff.py` MATCH). A checker change that follows paths instead of text order
would clear it; that is a tooling question, not a source change.
