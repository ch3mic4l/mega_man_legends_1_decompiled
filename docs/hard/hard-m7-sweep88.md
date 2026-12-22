# m7-sweep88 (decomp lane, r1): hard log

Range base: the merge of master at the start of the task (`56734938b`, `make check` green). `tools/next.py` fails on master (a main function neither defined nor
`INCLUDE_ASM`), so the candidates came from an `INCLUDE_ASM` census (overlay functions up to 400 B, no identical copy in another overlay, not hard-logged, unclaimed).

Converted: see `git log 56734938b..HEAD`. Two forms worth knowing: a counter in a pointer-induction loop must be unsigned with the cast word form
(`*(s16 *)((u8 *)rec + 0x186 + i * 8)`; an s8 counter does not match, `func_80100BAC`), and `x++` on an s8 global matches where `x += 1` does not (`func_801008FC`).

## Left as `INCLUDE_ASM`

| Function | Unit | Best plain form | What differs |
|---|---|---|---|
| func_801006DC | st14/stage_entry_and_scene_25 | 104 B vs 108 B, score 645 | the `D_800B51C4`/`D_800B51C8` window test; the one farm permuter hit (score 270) needs `long new_var` (a parked intermediate): a device |
| func_80100ED0, func_80101810 | st07/attract_demo | not matched | the only permuter hit uses `new_var` (a parked intermediate): a device |
| func_80102B14 | st0d/boat_shop_scenes | score 10 | the exact match needs an out-of-bounds `f180[i].pad` index (`StgRec.f180` is 11 entries, the loop writes past it): widening `StgRec.f180` first would make it plain; follow-up |
| func_801004C8 | st18/takeoff | score 610 | `lh` against `lhu` on a halfword the original reads unsigned and compares signed; a farm permuter run was submitted but had not returned when this was written |
| func_801D8CC8 | support/support_screen | score 2410 | a long straight-line function; a farm permuter run was submitted but had not returned when this was written |
| func_80100F88 | st02/opening_flight_scene | 328 B vs 332 B, score 1690; 425 with a `~2` mask held in a local | the target keeps `-3` in a register for four `&= ~2` byte clears (`li v1,-3`; `and`) and loads the second record pointer after the global stores; the plain form folds each `&= ~2` to `andi 0xfd` (the same mask-in-a-register case as sibling `func_80100A28`, which carries `s32 mask = ~2`, a constant parked in a local: not MATCHING) |

Skipped without an attempt (long and branchy for the time left): st1d `func_80101DFC`, st17 `func_80100ACC`, st1a `func_80100FC4`.
