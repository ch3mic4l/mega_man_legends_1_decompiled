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

### m7-frenb4 r1 (row SH)

| Address | Name | Kind | Source |
|---|---|---|---|
| `ShlFxRec.fC8` | `near_slots` (was `fC8`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:54); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f7C` | `contact_stop` (was `f7C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:50); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f34` | `previous_fix_x` (was `f34`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:47); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f1C` | `fix_x` (was `f1C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:44); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f38` | `previous_fix_y` (was `f38`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:47); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f20` | `fix_y` (was `f20`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:44); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f3C` | `previous_fix_z` (was `f3C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:47); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f24` | `fix_z` (was `f24`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:44); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f40` | `previous_fix_w` (was `f40`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:47); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f28` | `fix_w` (was `f28`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:45); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f2C` | `previous_pos` (was `f2C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:46); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f46` | `vel_y` (was `f46`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:48); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f4E` | `accel_y` (was `f4E`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:48); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f44` | `vel_x` (was `f44`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:48); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f48` | `vel_z` (was `f48`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:48); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f14` | `pos_x` (was `f14`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:43); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.fAC` | `display_x` (was `fAC`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:51); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f18` | `pos_z` (was `f18`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:43); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.fB0` | `display_z` (was `fB0`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:51); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f16` | `pos_y` (was `f16`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:43); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.fAE` | `display_y` (was `fAE`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:51); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f08` | `state` (was `f08`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:42); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.fB4` | `tint` (was `fB4`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:52); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.f01` | `link_high_byte` (was `f01`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:41); sites: `src/ovl/shl_0b/timed_effect.c` |
| `ShlFxRec.fC4` | `hit_word` (was `fC4`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:54); sites: `src/ovl/shl_0b/timed_effect.c` |

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_0b/timed_effect.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_0b/timed_effect.c` |
| `StgFx.f38` | `pos` (was `f38`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_0b/timed_effect.c` |
