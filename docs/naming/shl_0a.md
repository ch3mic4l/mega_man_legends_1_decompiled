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
| `shl_0a 0x800D8F40` | `Shl0a_shell_frame_uv` (was `D_800D8F40`) | data | `Shl_update_ballistic_shell` at `src/ovl/shl_0a/text.c:167`. The low three frame-counter bits select a pair copied to display_pos.u and display_pos.v. |

### m7-shllogoname1 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_0a D_800D8F04` | `Shl0a_collision_bounds` | data | `Shl_initialize_ballistic_shell` puts this 12-byte object at record +0x78. `Map_wall_probe_actor` passes that field to the wall probe as six signed halfword bounds. |
| `shl_0a D_800D8F20` | `Shl0a_shell_texture_words` | data | Eight 32-bit words. `Shl_initialize_ballistic_shell` selects one by player +0x544 and stores it at shell +0x88. `Actor_draw_pools_10C` passes that field to draw handler 2, `Model_draw_billboard`, which uses the high half for the CLUT and the low half for the texture page. |
