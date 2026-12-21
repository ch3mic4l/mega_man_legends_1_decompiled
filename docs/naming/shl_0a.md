# Names: shl_0a

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of shl_0a, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Names

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_0a 0x800D8A88` | `Shl_update_ballistic_shell` (was `func_800D8A88`) | func (FUNCTIONAL) | m7-fnname2 r1: applies the earlier proposal (deferred for its D12 arms; a rename leaves the body unchanged): behaviour: advances the shell's motion and size; a hit or nonzero f7C spawns `Shl_spawn_shell_burst`, plays sound 0x130 and frees it, else refreshes its contact; locals `header`, `shell`. Test `src/pc/functest/shl_0a_Shl_update_ballistic_shell.c` |

## Per-task naming notes

| `shl_0a func_800D8854` | `Shl_initialize_ballistic_shell` | func | behaviour: state 0 of D_800D8F50; player pitch and record heading form velocity, player variant selects width/damage, sound 0x12F. Unique body; callers/table are in this unit. |
| `shl_0a func_800D8A88` | `Shl_update_ballistic_shell` | func | applied by m7-fnname2 r1 (its own row; the rename leaves the D12 identical arms as they are). behaviour: hit/f7C termination with radial burst and sound 0x130, otherwise ballistic motion and size animation. |
| `shl_0a func_800D8BE8` | `Shl_spawn_shell_burst` | func | behaviour (m7-shlname1 r1, the earlier proposal applied): termination helper allocates a central effect and four/eight radial effects selected by D_800B56F4. The FUNCTIONAL flight caller `func_800D8A88` only has its call renamed (PC wraps renamed by tools/rename.py). |
| `shl_0a func_800D8E48` | `Shl_update_shell_contact` | func | behaviour (m7-shlname1 r1, the earlier proposal applied): width at +0x98, current/saved positions and player damage feed func_8003430C with f0C-dependent contact mask. |
| `shl_0a D_800D8F10` | `Shl_shell_widths` | data | behaviour: initializer selects width at +0x98 by player variant; the contact helper passes that halfword as both endpoint widths. All users are in this file. |

### Actor reach box (m7-nearmain1 r1)

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_0a func_800D8804`, `shl_0b func_800D8804` | `Stg_dispatch_and_queue_contact` | func | Behaviour (m7-shlname1 r1, family name of m7-solsw92's proposal): runs the state handler selected by f08, then `func_80051BAC` queues the record and clears f7C; the same family as shl_02/03/06/08. The main and stage copies keep their address names (other lanes). |
| `shl_0a D_800D8F50`, `shl_0b D_800D8F88`, `shl_0c D_800D90EC`, `shl_0d D_800D92B4` | `Shl0a_state_handlers`, `Shl0b_state_handlers`, `Shl0c_state_handlers`, `Shl0d_state_handlers` | data | Behaviour (m7-shlname1 r1): the overlay's dispatcher indexes this table by f08 and calls the entry, as `Shl02_state_handlers` ... `Shl08_state_handlers`. |

### m7-namepass12 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_0a 0x800D8F40` | `Shl0a_shell_frame_uv` (was `D_800D8F40`) | data | `Shl_update_ballistic_shell` at `src/ovl/shl_0a/ballistic_shell.c:167`. The low three frame-counter bits select a pair copied to display_pos.u and display_pos.v. |

### m7-shllogoname1 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_0a D_800D8F04` | `Shl0a_collision_bounds` | data | `Shl_initialize_ballistic_shell` puts this 12-byte object at record +0x78. `Map_wall_probe_actor` passes that field to the wall probe as six signed halfword bounds. |
| `shl_0a D_800D8F20` | `Shl0a_shell_texture_words` | data | Eight 32-bit words. `Shl_initialize_ballistic_shell` selects one by player +0x544 and stores it at shell +0x88. `Actor_draw_pools_10C` passes that field to draw handler 2, `Model_draw_billboard`, which uses the high half for the CLUT and the low half for the texture page. |

### m7-subrec166 r1: `text.c` first pass (nothing typed; kept-raw list)

No new type, no new field, no renames, and no code change: `text.c` is at BASE again.
The first pass wrote the two display-size bytes of `Shl_initialize_ballistic_shell`
(+0x96 / +0x97, `u8` stores) through the file's existing kind type `Shl0aShellRec`
(`display_pos.u`, `display_pos.v`, the members `Shl_update_ballistic_shell` stores each
frame), with the type moved above its first user (d79cd37c84). `tools/subreclint.py`
cannot read that type's layout (`unproven: type Shl0aShellRec has no layout`), so the
two stores were withdrawn and the type is back in its BASE place (bd0c5ce374). A later
pass can type them once the lint lays the type out.

Kept raw and tagged (15 `PS1-layout` lines, 15 at BASE):

- `Shl_initialize_ballistic_shell`: the two `u8` stores at +0x96 / +0x97 (withdrawn,
  above); the `s32` clear at +0xC8 (`StgRec.fC8` is `u16`,
  the shared `StgHitC4.w` is `u32`: the sign differs, and it would be a one-field
  view); the `SVECTOR` copy to +0xA4 (a store only, no reader in this file; `StgRec.fA4`
  is `u8`); the player's signed byte +0x544 (no named `PL_WORK` field; its first line
  carries a codegen note and is protected); the three `u16` reads at +0x1E / +0x22 /
  +0x26 (the upper halves of the `s32` words f1C / f20 / f24: no field of that width,
  and the cast-read macro of the update function is a FAKEMATCH device); the three
  `u16` stores at +0x90 / +0x92 / +0x94 (`display_pos.x/y/z` are `s16`: the sign
  differs); the `u16` store at +0x98 (`StgRec.f98` is `u32`).
- `Shl_update_shell_contact`: the owner extents `(u8 *)shell + 0x14`, `+ 0x2C` and
  `+ 0xC4` passed to `Nearobj_append_pair` (two lines, three tags each).
- `Shl_update_ballistic_shell` (FAKEMATCH) is untouched.

## m7-wordview2 (StgRecPosHalves, 2026-12-13)

- `text.c`: the 3 `u16` reads of StgRec's position high halves (+0x1E / +0x22 / +0x26, the integer parts of the 16.16 words `f1C` / `f20` / `f24`) now read `((StgRecPosHalves *)rec)->f1C_hi` / `f20_hi` / `f24_hi`, a view cast over the owner record, still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). Functions: `Shl_initialize_ballistic_shell`.
- Kept raw: none in this file.
- No names changed.

### m7-frenb4 r1 (row SH)

| Address | Name | Kind | Source |
|---|---|---|---|
| `Shl0aShellRec.f44` | `vel_x` (was `f44`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:33); sites: `src/ovl/shl_0a/ballistic_shell.c` |
| `Shl0aShellRec.f46` | `vel_y` (was `f46`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:33); sites: `src/ovl/shl_0a/ballistic_shell.c` |
| `Shl0aShellRec.f4C` | `accel_x` (was `f4C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:33); sites: `src/ovl/shl_0a/ballistic_shell.c` |

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_0a/ballistic_shell.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_0a/ballistic_shell.c` |
| `StgFx.f38` | `pos` (was `f38`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_0a/ballistic_shell.c` |

### m7-frenb4 r1 (row hSR)

| Address | Name | Kind | Source |
|---|---|---|---|
| `SceneRec.f08` | `first_selector` (was `f08`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/shl_0a/ballistic_shell.c` |
