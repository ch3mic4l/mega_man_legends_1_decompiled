# Names: shl_03

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of shl_03, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Per-task naming notes

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_03 func_800D8804` | `Stg_dispatch_and_queue_contact` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function runs the shell state selected by f08, then queues its contact target and clears f7C. The complete family membership is recorded in [the task log](naming-log.md#m7-solsw92-r1). |
| `shl_03 func_800D8854` | `Shl03_initialize_shot` | func | Behaviour (m7-solsw92 r1): This function initializes an accelerating shot from the player aim and heading. |
| `shl_03 func_800D8C6C` | `Shl03_spawn_impact` | func | Behaviour (m7-solsw92 r1, renamed when MATCHING in m7-retry20c r1): This function allocates an impact effect at the shot position when contact ends its flight. |
| `shl_03 func_800D8D5C` | `Shl03_register_collision` | func | Behaviour (m7-solsw92 r1): This function registers the current and previous shot positions with the player-selected extent. |
| `shl_03 D_800D8E34` | `Shl03_state_handlers` | data | Behaviour (m7-solsw92 r1): The dispatcher uses byte +0x08 to index this state-handler table. |
| `shl_03 D_800D8E24` | `Shl03_collision_extents` | data | Behaviour (m7-solsw92 r1): The initializer copies the selected byte to +0x98, and collision registration uses that value for both extents. |
| `shl_03 D_800D8E2C` | `Shl03_impact_variants` | data | Behaviour (proposed; m7-solsw92 r1): The impact helper writes the player-selected byte from this table to effect f0D. The name is proposed because its substitution selects lint that requires a body edit. |
| `shl_03 func_800D8CF4`, `shl_06 func_800D8CC0` | `Shl_spawn_trail_effect` | func | Behaviour (m7-solsw92 r1): This function allocates a kind-1, variant-0x83 trail effect at the source position. The 104-byte exact family contains only the shl_03 and shl_06 copies, and Shl03_update_shot is the only direct C caller. |

### m7-namepass12 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_03 0x800D8E2C` | `Shl03_impact_variants` (was `D_800D8E2C`) | data | `Shl03_spawn_impact` at `src/ovl/shl_03/text.c:191`. The selected player level indexes the variant written to the spawned impact effect. |

### m7-shllogoname1 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_03 D_800D8E18` | `Shl03_collision_bounds` | data | `Shl03_initialize_shot` puts this 12-byte object at record +0x78. `Map_wall_probe_actor` passes that field to the wall probe as six signed halfword bounds. |
