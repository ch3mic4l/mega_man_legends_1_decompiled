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
