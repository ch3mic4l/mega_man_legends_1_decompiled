# m7-pitchtail1: Stg_track_player_pitch (st0a, st0c, st10) through the shooter record

Result: F175 st0a, F187 st0c and F195 st10 `Stg_track_player_pitch` are MATCHING (17 -> 0 lines each), with the bodies
unchanged in logic and their one functest kept (`st0a_Stg_track_player_pitch`, which runs all four copies).

## The +0x308 area: readers and writers (the shooter kind of st0a, st0c, st10, st11)

| Offset | Field (`StgShooter308`) | Width | Writers / readers |
|---|---|---|---|
| +0x328 (0x20) | `f328`, the pitch | halfword | `Stg_shooter_init` (pair clear); this function reads it (`lh`/`lhu`) and stores the new target; the step helpers write it |
| +0x338 (0x30) | the chase record (generic `f338..f344`) | 0x10 B | `Stg_shooter_init` (`Chase_init`), `Stg_shooter_step` (`Chase_step_toward_player_with_yaw`) |
| +0x348 (0x40) | `prev_f80`, f80 at the last call | word | `Stg_shooter_init` (`sw 0x348`); this function compares it with f80 at entry and stores f80 back at the end (`sw 0x40(s4)`) |
| +0x34C (0x44) | `probe_shift` (SVECTOR) | halfwords | `Stg_shooter_init` (2, 9, 4); `Stg_shooter_watch` / `Stg_shooter_fire` pass its address to `Actor_probe_player_direction` |
| +0x354 (0x4C) | `probe_offset` (VECTOR) | words | written by `Actor_probe_player_direction` through the same two callers |
| +0x366 (0x5E) | `f366`, launch argument | halfword | `Stg_shooter_init` (0x28); this function and `Stg_shooter_fire` (`sh->f366`) read it |
| +0x368 (0x60) | `f368`, the target pitch | halfword | `Stg_shooter_init` (= f328); this function reads and stores it |

The record was already typed: `StgShooter308` / `StgShooterRec` (`include/ovl/stgrec.h`, m7-matchsweep4fix2 named
`prev_f80`), used by the MATCHING siblings `Stg_shooter_fire` and `Stg_shooter_watch`. No new type was needed, and none was
declared. st11's FAKEMATCH(D7, narrow-latch) copy was read, not edited.

## Forms (st0a, `tools/diff.py --nonmatching`, MJS 261205-122938-d6d2c7)

| Form | Lines |
|---|---|
| A: every +0x308-area field (prev_f80, f328, f366, f368) through `StgShooter308 *sh = &((StgShooterRec *)r)->shooter`, f368 read once into `u16 target` | 0 (final) |
| B: only prev_f80 through `sh` (the refused one-field form, for comparison) | 0 |
| C: A without the `u16 target` local (its old "NEEDED, 5 lines" note no longer holds) | 0 (landed first; formlint then asked for A's local) |
| D: A with f366 read through `r` | 0 |
| E: A with the entry read spelled through `r`'s cast | 0 |

Why it matches: cc1's CSE folds each access through `sh` in the entry block and both branches back to `r` + 0x3xx; only the
joined tail after the step calls loses the equivalence and keeps `sh` (`addiu s4,s0,0x308` ... `sw 0x40(s4)`), which is the
original's code. Form C landed first; `tools/formlint.py` reported caching the twice-read f368 in a new local of its own
type as PLAIN MATCHES, so the final body is form A: plain C, one pointer to a real member used for four distinct fields across calls ([M4]),
no one-field view ([M34]), no callee prototype changed. The 17 lines of the old FUNCTIONAL body came from the entry read
through the record base instead of the pointer.
