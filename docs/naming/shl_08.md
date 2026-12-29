# Names: shl_08

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of shl_08, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Per-task naming notes

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_08 func_800D8804` | `Stg_dispatch_and_queue_contact` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function runs the shell state selected by f08, then queues its contact target and clears f7C. The complete family membership is recorded in [the task log](../naming-log/main-80040000.md#m7-solsw92-r1). |
| `shl_08 func_800D8854` | `Shl08_initialize_homing_shot` | func | Behaviour (m7-solsw92 r1): This function initializes an aimed shot with random spread, a matrix and four saved trail positions. |
| `shl_08 func_800D8AE0` | `Shl08_update_homing_shot` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function updates shot history, steering toward stored target coordinates while homing is active. |
| `shl_08 func_800D8E38` | `Shl08_register_collision` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function registers current and previous shot positions with extent 0x30. |
| `shl_08 func_800D8F0C` | `Shl08_spawn_impact` | func | Behaviour (m7-solsw92 r1, renamed when MATCHING in m7-retry20c r1): This function allocates an impact effect at the source position after shot contact. |
| `shl_08 func_800D8F98` | `Shl08_draw_trail` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function queues four shaded 3D lines from the shot through its four saved positions. |
| `shl_08 D_800D90E8` | `Shl08_state_handlers` | data | Behaviour (m7-solsw92 r1): The dispatcher uses f08 to index this state-handler table. |
| `shl_08 D_800D90F0` | `Shl08_impact_variants` | data | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): The impact helper writes the selected byte from this table to effect f0D. |
| `shl_08 D_800D90D8` | `Shl08_speed_scales` | data | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): D_800B56E6 selects a value from this table that multiplies each shot velocity component. |
| `shl_08 D_800D90F8` | `Shl08_trail_colours` | data | Behaviour (m7-solsw92 r1): Five colours in this table supply successive shaded-line endpoints along the four-segment trail. |

### m7-shllogoname1 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_08 D_800D90CC` | `Shl08_collision_bounds` | data | `Shl08_initialize_homing_shot` puts this 12-byte object at record +0x78. `Map_wall_probe_actor` passes that field to the wall probe as six signed halfword bounds. The next linked object starts at +0x0C. The overlay takes only the address of its wider declaration. |
| `shl_08 D_800D90FC` | `Shl08_trail_colour1` | data | Four-byte word at index 1 of `Shl08_trail_colours[5]`. `Shl08_draw_trail` uses it for the first line and indexes from it for later endpoints. |
| `shl_08 D_800D9100` | `Shl08_trail_colour2` | data | Word at index 2 of the same array. `Shl08_draw_trail` indexes from this word for the rgb0 endpoint of the three later lines. The linked fragment extends 1,792 bytes to the next label. |

### m7-subrec119 r1: deferred shot view

The proposed file-local `Shl08ShotRec` view was withdrawn after subreclint could
not tie the object loads to its six fields in either homing-shot reader.
Unsigned coordinate halves at +0x1E/+0x22/+0x26 and eight-byte trail copies at
+0xD4/+0xDC/+0xE4 retain their original raw, tagged accesses. No new type or field
is retained. A future pass needs object-proven reader evidence before typing
these sites; shared headers and protected lines remain unchanged.

## m7-wordview2 (StgRecPosHalves, 2026-12-13)

- `text.c`: the 6 `u16` reads of StgRec's position high halves (+0x1E / +0x22 / +0x26, the integer parts of the 16.16 words `f1C` / `f20` / `f24`) now read `((StgRecPosHalves *)rec)->f1C_hi` / `f20_hi` / `f24_hi`, a view cast over the owner record, still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). Functions: `Shl08_initialize_homing_shot`, `Shl08_update_homing_shot`.
- Kept raw: none in this file.
- No names changed.

## m7-wordview3 (hit word +0x35C, mask word +0xC8, 2026-12-14)

- `text.c`: the `u32` store of 0 to StgRec's hit mask word +0xC8 now writes `((StgHitC4 *)((u8 *)r + 0xC4))->f4.w`, the shared hit group view's mask word (`sw`, as shl_09 does), still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). Functions: `Shl08_initialize_homing_shot`.
- Kept raw (tagged as before): none in this file.
- No names changed.

## m7-wordview4 (StgRec words +0x44, +0xBC, +0x374 through StgRecWords, 2026-12-15)

- `text.c` `Shl08_initialize_homing_shot` tests the target word +0xBC as `((StgRecWords *)rec)->wBC` (`lw`); still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). No names changed.
- Kept raw: `Shl08_update_homing_shot` (+0xBC, line 147): the line sits under its codegen note (fC0 reread, 24 differing lines), a protected line.

### m7-frenb4 r1 (row hSTG)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgHitC4.f4` | `hit_mask` (was `f4`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr5:29); sites: `include/ovl/stgrec.h`, `src/ovl/shl_08/homing_shot.c` |

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_08/homing_shot.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_08/homing_shot.c` |
| `StgFx.f38` | `pos` (was `f38`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_08/homing_shot.c` |
