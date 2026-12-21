# Names: shl_05

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of shl_05, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

### The farmhits22 conversion (m7-farmhits22 r1, 2026-10-27): name kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `shl_05 0x800D8D60` | same | func | kept: end of the record's flight, display set up from the fixed-point position, an effect record handed to func_800D9450, the record released |
| `shl_05 0x800D8FEC` | same | func | kept: sets the record up for its next placement (display words, position refresh, size bytes, bit 1 of the flags) |

## Per-task naming notes

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_05 func_800D8804` | `Shl05_dispatch_and_register_shot` | func | Behaviour (m7-solsw92 r1): This function runs the shot state, then registers its display position for contact. |
| `shl_05 func_800D8928` | `Shl05_initialize_shot` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-rul28b r1 once MATCHING): state 0 of a shot (the siblings `Shl05_update_flying_shot`, `Shl05_update_landed_shot` are states 1 and 3); sets the velocity from the aim and the player-selected scale, the display fields and the distance, and queues the firing sound. |
| `shl_05 func_800D8B90` | `Shl05_update_flying_shot` | func | Behaviour (m7-solsw92 r1): This function advances the flying shot, motion history and six-frame display cycle. |
| `shl_05 func_800D8D60` | `Shl05_release_shot` | func | Behaviour (m7-solsw92 r1): This function refreshes the shot's display and position from its fixed-point coordinates. |
| `shl_05 func_800D8DF4` | `Shl05_update_landed_shot` | func | Behaviour (m7-solsw92 r1): This function advances the landed shot and display cycle, updating the distance value. |
| `shl_05 func_800D8FEC` | `Shl05_refresh_shot_display` | func | Behaviour (m7-solsw92 r1): This function refreshes the shot's display position and motion history from fixed-point coordinates. |
| `shl_05 func_800D90B0` | `Shl05_resolve_shot_contact` | func | Behaviour (m7-solsw92 r1): This function tests terrain contact, reflects or stops the shot and returns whether it settled. |
| `shl_05 0x800D935C`, `st00 0x80110070`, `st05 0x80122764`, `st06 0x8011DEA8`, `st09 0x80113878`, `st0a 0x80112638`, `st0b 0x80111558`, `st13 0x80102C7C`, `st14 0x801107AC` | `Stg_integrate_clamped_velocity` | func | Behaviour (proposed m7-solsw92 r1; adopted m7-famren1 r1, one `[sym]` commit for all nine, identical asm): adds acceleration to the shot velocity, clamps each component and advances fixed-point position. MATCHING since m7-selfstore1 (six copies) and m7-selfstore2 (`st05`, `st0a`, `st13`). |
| `shl_05 func_800D9450` | `Shl05_fill_impact_effect` | func | Behaviour (m7-solsw92 r1): This function initializes an allocated impact effect at the source shot position. |
| `shl_05 func_800D94C0` | `Shl05_update_distance_value` | func | Behaviour (m7-solsw92 r1): This function stores the scaled distance from the player to the shot in D_800D9600. |
| `shl_05 func_800D9508` | `Shl05_distance_3s16` | func | Behaviour (m7-solsw92 r1 proposal `Math_distance_3s16`, applied by m7-shlname1 r1 under an overlay name): returns the integer distance between two three-coordinate positions using SquareRoot0. Main's copy holds `Math_distance_3s16`, a global the overlay cannot define again; st05 `func_80118D74` keeps its address name (lane6). |
| `shl_05 func_800D9574` | `Stg_fill_position_effect_19` | func | Behaviour (m7-solsw92 r1 proposal, applied to this copy by m7-shlname1 r1): This function fills a kind-1, variant-0x19 effect at the source position. The stage copies keep their address names (lane6 files); the family name is proposed for them: `st00:func_801101BC`, `st05:func_801228B0`, `st06:func_8011DFF4`, `st09:func_801139C4`, `st0a:func_80112784`, `st0b:func_801116A4`, `st13:func_80102DC8`, `st14:func_801108F8`. |
| `shl_05 D_800D95EC` | `Shl05_state_handlers` | data | Behaviour (m7-solsw92 r1): The dispatcher indexes this state-handler table with f08 before registering the shot display position. |
| `shl_05 D_800D9600` | `Shl05_player_distance` | data | Behaviour (m7-solsw92 r1): The distance helper stores the player-to-shot distance divided by 64 below 0x1C00, or 0x80 at and above that threshold. |
| `shl_05 D_800D95BC` | `Shl05_display_size_pairs` | data | Behaviour (m7-solsw92 r1): Six word pairs in this table supply display bytes +0x96 and +0x97, with f09 selecting the pair. |
| `shl_05 D_800D95C0` | `Shl05_display_heights` | data | Behaviour (m7-solsw92 r1): This interior symbol starts four bytes into Shl05_display_size_pairs, and stride-two reads supply display byte +0x97. |

### m7-shllogoname1 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_05 D_800D95B0` | `Shl05_collision_bounds` | data | `Shl05_initialize_shot` puts this 12-byte object at record +0x78. `Map_wall_probe_actor` passes that field to the wall probe as six signed halfword bounds. |

### m7-subrec114 r1

First sub-record pass on `src/ovl/shl_05/landing_shot.c` (PS1-layout tags 38 -> 33). No new type or field: the pass reuses the shared `StgMove`
view and this file's own `StgDisp`.

| Site | Typed form | Source |
| --- | --- | --- |
| `Shl05_update_flying_shot`, `Shl05_update_landed_shot`, `Shl05_refresh_shot_display`: the `StgMove *motion` base view | `(StgMove *)rec`, untagged | `StgMove` is the shared stage motion view (`include/ovl/stgrec.h`); the cast is a plain base view, as in the other typed overlays. |
| `Shl05_release_shot`, `Shl05_refresh_shot_display`: `sh` of 0x20 at +0x98 | `((StgDisp *)rec)->f98` | `StgDisp.f98` (u16) is this file's field, already written by `Shl05_initialize_shot` (0x18); same offset, width and store opcode. |

Kept raw and tagged: the +0x90..+0x97 display words (subrec shared-header carry row 46, NO PAIR), the hi halves at 0x1E/0x22/0x26 and the
byte at 0x8C (one reader each), the `StgCopy34` block copies and the owner extents passed to callees, the comment lines, and the FUNCTIONAL
`Shl05_initialize_shot` body.

### m7-frenb4 r1 (row SH)

| Address | Name | Kind | Source |
|---|---|---|---|
| `Shl05Tuning.f0` | `contact_value` (was `f0`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:22); sites: `src/ovl/shl_05/landing_shot.c` |
| `StgDisp.f96` | `display_size` (was `f96`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:25); sites: `src/ovl/shl_05/landing_shot.c` |
| `StgDisp.f97` | `display_height` (was `f97`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:25); sites: `src/ovl/shl_05/landing_shot.c` |
| `StgDisp.f90` | `display_x` (was `f90`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:24); sites: `src/ovl/shl_05/landing_shot.c` |
| `StgDisp.f92` | `display_y` (was `f92`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:24); sites: `src/ovl/shl_05/landing_shot.c` |
| `StgDisp.f94` | `display_z` (was `f94`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:24); sites: `src/ovl/shl_05/landing_shot.c` |

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_05/landing_shot.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_05/landing_shot.c` |
| `StgFx.f38` | `pos` (was `f38`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_05/landing_shot.c` |
