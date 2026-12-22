# m7-scalez3a: STG_SET_SCALEZ_COLOUR over the st17 FUNCTIONALs

Lane 4 (mml-coder4), base `7357af5bd`, no master merge, measured 2026-11-08. The pool is the 13 "strong" st17 FUNCTIONALs that the
hard-doc triage (hardtriage1a/1b, tables (b)) flagged. In these, the cast word store at +0x15C was the only known blocker. In every
function that store is now `STG_SET_SCALEZ_COLOUR(rec, z, colour)`. z is the low half and colour the high half, split as the asm splits
the constant. Where the asm stores the word and then f15E on top, both stores stay, as the macro word plus `f15E = ...`. The figures come
from `tools/diff.py FUNC --unit st17/<file> [--nonmatching]`. Before each file, `git diff --name-only master...<b>` for farmhits, decomp,
lane3, swfix and lane6 named none of the six files, so no function was skipped.

Rule applied (the brief, after scalez1-r1 P2): the macro is the only cast store allowed. A function that still holds another hand-written
cast or byte-offset store or read over typed fields stays FUNCTIONAL even when its C matches. Each promoted body was grepped for
`\*\((u|s)(32|16) \*\)` and for `+ 0x` inside a cast, and had no hits.

Result: 11 MATCHING, 2 FUNCTIONAL with the macro, 0 skipped.

## Functions

| Overlay | Function | Site | Result |
|---|---|---|---|
| st17 | `func_80100828` | `st17/stage_entry_and_health_hits.c:177` | MATCHING |
| st17 | `func_80100978` | `st17/stage_entry_and_health_hits.c:207` | MATCHING |
| st17 | `func_80100BD0` | `st17/stage_entry_and_health_hits.c:285` | MATCHING |
| st17 | `func_80101130` | `st17/flyby_actors.c:60` | MATCHING |
| st17 | `func_8010130C` | `st17/flyby_actors.c:112` | MATCHING. The `(u32)(u16)` / `(u32)(s32)` casts on the `pos << 16` copies stay: they are the UB guards that extentlint asks for (value casts, not stores) |
| st17 | `func_80101534` | `st17/flyby_actors.c:183` | MATCHING (`&rec->f03` passed to the callee) |
| st17 | `func_80102D3C` | `st17/air_battle_parts.c:66, 102` | MATCHING (two macro sites) |
| st17 | `func_80103014` | `st17/air_battle_parts.c:141` | MATCHING |
| st17 | `func_801033E4` | `st17/air_battle_parts.c:311` | FUNCTIONAL: one more cast word store over f64/f66 (+0x64). The honest two-field form (`rec->f64 = 0; rec->f66 = 0;`) misses by 5 lines (320 vs 316 B). Its C keeps the macro and the old +0x64 store |
| st17 | `func_80104F98` | `st17/part_motion_particles.c:951` | MATCHING |
| st17 | `func_801050C8` | `st17/part_motion_particles.c:993` | MATCHING. formlint's two PLAIN MATCHES were applied: the f0C rereads are now cached in a new local `step`, which is s32 |
| st17 | `func_80100F10` | `st17/actor_roll.c:60` | MATCHING |
| st17 | `func_80106B70` | `st17/group_06_scripts.c:82` | FUNCTIONAL: the C matches with the macro, but the body stores scene byte +7 (`sc[7] = n`). That byte lies inside the typed state word `SceneRec.f04`. No honest typed form exists, since a byte view of f04 would need a union (refused), so it was not tried. It also reads scene +9 / +0x10 through byte offsets and takes the address of the +0x4E0 sub-record. Only the macro changed |
