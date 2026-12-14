# Names: shl_0b

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of shl_0b, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Per-task naming notes

| `shl_0b func_800D8854` | `Shl_initialize_timed_effect` | func | behaviour: state 0 of D_800D8F88 sets timer 240, player-selected tint/damage, matrix/velocity, contact mask 0x4000 and sound 0x132. Unique body; callers/table are in this unit. |
| `shl_0b func_800D8AAC` | `Shl_update_airborne_effect` | func | behaviour: state 1 advances the effect, transitions to grounded state on collision and frees it on missing floor/f7C/empty tile. Unique body; state table is in this unit. |
| `shl_0b func_800D8C1C` | `Shl_update_grounded_effect` | func | behaviour: state 2 snaps motion to floor and decrements the existing timer, then reloads 60 and selects timed state 3; refreshes contact mask 0x6000. Unique body; state table is in this unit. |
| `shl_0b func_800D8E64` | `Shl_update_effect_contact` | func | behaviour: state helpers register contact at position y minus 0x28 with caller mask and tail.ending damage, then clear the four result words. Unique body; game callers are all in this file; PC doubles/configuration move with it. |
| `shl_0b func_800D8EF4` | `Shl_spawn_ending_effect` | func | behaviour: ending states allocate one effect at the source position with f0D picked by tail.alternate through the ending-variant table. Unique body; game callers are all in this file; PC doubles/configuration move with it. |
| `shl_0b D_800D8F98` | `Shl_ending_effect_variants` | data | behaviour: ending-effect allocation maps tail.alternate to StgFx.f0D. All users are in this file. |

### m7-shllogoname1 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_0b D_800D8F7C` | `Shl0b_collision_bounds` | data | `Shl_initialize_timed_effect` puts this 12-byte object at record +0x78. `Map_wall_probe_actor` passes that field to the wall probe as six signed halfword bounds. |

### m7-subrec170 r1: `text.c` first pass (one store typed; kept-raw list)

No new type, no new field and no renames. `PS1-layout` lines in `text.c`: 14 at BASE `5b51510fe2`, 13 at the tip.

Typed (existing file-local type, same offset, width and signedness):

- `Shl_initialize_timed_effect`: the `u32` clear at +0xC8 (`sw`) now goes through `ShlFxRec.fC8` (`u32`), the member
  `Shl_update_effect_contact` already clears each contact update (d0fd2c1508).

Kept raw and tagged (13 lines):

- The `ShlFxTail` comment (a type comment, not an access).
- `Shl_initialize_timed_effect`: the `MATRIX` view at +0x8C (one function; handed to `RotMatrixYXZ`, `ScaleMatrix` and
  `ApplyMatrix`: an owner extent); the player's signed byte +0x54C (`PL_WORK` has no named field there and the shared
  header is not this task's to edit).
- `Shl_initialize_timed_effect` and `Shl_update_airborne_effect`: the three `u16` reads at +0x1E / +0x22 / +0x26 (`lhu`;
  the upper halves of the `s32` words f1C / f20 / f24). No existing field has that width. A file-local halves view was
  tried and builds byte-identical, but both readers load from a saved register (`$s2`, `$s0`), not from a parameter
  register, so `tools/subreclint.py` would count neither as a proven reader ([M33]: the field would be `unproven`);
  the view was not committed.
- `Shl_update_airborne_effect`: the owner extents `(u8 *)effect + 0x14` (to `Map_cell_tile`) and `+ 0x44` (to
  `Contact_reflect_speed`); the `B8` copy from +0x14 (a byte-typed 8-byte block over f14 / f16 / f18 and the pad: a
  typed source would change the access type).
- `Shl_update_effect_contact`: the owner extent `(u8 *)rec + 0xC4` passed to `func_800341BC`.

## m7-wordview2 (StgRecPosHalves, 2026-12-13)

- `text.c`: the 3 `u16` reads of StgRec's position high halves (+0x1E / +0x22 / +0x26, the integer parts of the 16.16 words `f1C` / `f20` / `f24`) now read `((StgRecPosHalves *)rec)->f1C_hi` / `f20_hi` / `f24_hi`, a view cast over the owner record, still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). Functions: `Shl_initialize_timed_effect`.
- Kept raw: the three `u16` reads at +0x1E / +0x22 / +0x26 in `Shl_update_airborne_effect`: its record is a `ShlFxRec`, not a `StgRec`, so the StgRec view does not apply.
- No names changed.
