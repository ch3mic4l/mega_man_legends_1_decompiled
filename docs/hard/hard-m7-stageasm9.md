# m7-stageasm9 r1: st17 `INCLUDE_ASM` functions (decomp lane, 2026-10-29)

The st17 functions, smallest first. Lines off = `tools/diff.py` differing lines; size = our object vs the expected symbol size.

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `func_8010A7E4` | `orbit_actor.c` | 160 / 160 | 2 | FUNCTIONAL + functest (`st17_St17_apply_first_hit`) |
| `func_80100E5C` | `text.c` | 180 / 180 | 0 | MATCHING (device-free: `s8 i`, `s32 off = i * 8`, argument expressions `obj + (off + K)`; earlier sw29/sweep rows needed a parked constant, the compiler hoists 0x02000000 itself) |
| `func_8011696C` | `air_battle_timeline.c` | 248 / 248 | 0 | MATCHING (device-free: `s16` extern, `u32 node` declared inside the loop body against rotation, second loop keeps `rec` as an offset from STAGE_IDX (a full address reorders the base setup, 5 lines off); found by the farm permuter) |
| `func_80118578` | `air_battle_timeline.c` | 212 / 212 | 19 | FUNCTIONAL + functest (`st17_St17_step_timeline_unlock_and_spawn_records`). Register allocation only: the target keeps the three object pointers in v1 and -3 in a1, ours swaps them. The farm permuter's score-0 form (job tg4xds98) needs `if (v = (arg0 && arg0) && arg0) {}`, a scheduling device, so it is not taken |

## func_8010A7E4
Device-free form: a `do`/`while` over the eight 8-byte entries of `D_80122AC8` with the 24-bit hit mask, `goto found` on the first nonzero entry. Same size and instruction set as the target. The only difference is the placement of the `lui/ori` that loads the 0xFFFFFF mask: the target does it after the entry test and loads `a0`/`v1` in the `beq` delay slot, this form fills that slot with the loop counter. The permuter reached score 0 only with the mask parked in a new local (a constant in a local, a device), so no MATCHING form.
