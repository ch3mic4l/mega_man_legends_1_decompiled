# m7-pitchtail1: Stg_track_player_pitch (st0a, st0c, st10) through the shooter record

Result: F175 st0a, F187 st0c and F195 st10 `Stg_track_player_pitch` matched (17 -> 0 lines each) through `StgShooter308`, but
the fix round m7-pitchtail1fix1 returned them to FUNCTIONAL (see "Fix round" at the end): `prev_f80` and `f368` have no reader
outside this function. The functest `st0a_Stg_track_player_pitch` (all four copies) is kept.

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

## Fix round (m7-pitchtail1fix1): readers outside `Stg_track_player_pitch`

The review of m7-pitchtail1 r1 ([P2]) asked for one reader of each shooter-tail field this function touches, outside this
function (a store in `Stg_shooter_init` does not count). Searched: the C of every function in st0a, st0c, st10 and st11 for
`prev_f80`, `f348`, `f368`, `0x348`, `0x368`, `+ 0x40` and `+ 0x60`, and the assembly of every function still `INCLUDE_ASM` in
those four overlays for `0x348(` / `0x368(` (only the three `Stg_track_player_pitch.s` have them). The angle step helpers
(`Stg_step_angle_*`, `Stg_retarget_angle_*`) take the angles as arguments and only write f328.

| Field | Offset | Width | Reader outside this function (shooter kind) | Writers |
|---|---|---|---|---|
| `f328` | +0x328 | halfword | `Stg_shooter_init` reads it for `f368 = f328` (st0a `src/ovl/st0a/woods_boss.c:1461`, st0c `turning_and_leashed_actors.c:1249`, st10 `npcs_and_shooters.c:1405`) | init pair clear, the four step helpers |
| `f366` | +0x366 | halfword | `Stg_shooter_fire` (`sh->f366`, `src/ovl/st0a/woods_boss.c:1592`) | `Stg_shooter_init` (0x28) |
| `prev_f80` | +0x348 | word | **none** | `Stg_shooter_init` (`sw 0x348`), this function |
| `f368` | +0x368 | halfword | **none** | `Stg_shooter_init` (= f328), this function |

The other +0x348 / +0x368 accesses in these overlays belong to other actor kinds with their own tails (servbot link word,
near actor box half-width, hopper and NPC sub-blocks, walker flags) and are not readers of the shooter's fields.

Outcome: no form of this body matches without the store `sw 0x40(s4)` to `prev_f80` through the +0x308 pointer (the old
FUNCTIONAL body's 17 lines came from avoiding it), so every matching form uses the unproven field. [M4]/[M33] do not ask for
an outside reader, but this task's brief ("type a tail record only if the fields have proven readers") and its review do; by
the fix brief's default the three bodies are FUNCTIONAL again (no reader invented). Lever: a reader of `prev_f80` or `f368`
in a shooter-kind function not yet decompiled elsewhere, or a ruling that a field read and written by one function of an
existing type is honest under [M4].
