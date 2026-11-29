# Names: shl_04

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of shl_04, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Per-task naming notes

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_04 func_800D8804` | `Stg_dispatch_state` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function runs the shell state selected by f08 through its local handler table. The complete family membership is recorded in [the task log](naming-log.md#m7-solsw92-r1). |
| `shl_04 func_800D8840` | `Shl04_initialize_follow` | func | Behaviour (m7-solsw92 r1): This function clears the near-object mask and frame counter, then enters the follow state. |
| `shl_04 func_800D89F8` | `Shl04_register_follow_collision` | func | Behaviour (m7-solsw92 r1): This function registers the followed object's transformed position and its extrapolated position. |
| `shl_04 func_800D8AE4` | `Shl04_update_follow_matrix` (was `func_800D8AE4`) | func | Behaviour (proposed in m7-solsw92 r1; renamed in m7-shlname3 r1 now that it is FAKEMATCH and `tools/fakematch.py --check --range` accepts a `[sym]` default-name rename): `Shl04_update_follow` calls it each frame with the followed object and a y rotation; it transforms D_800DD600's offset through that object's base matrix +0x228 and writes the rotated matrix +0x248 and the position +0x3C8. Its assembly-derived fixture is retained. |
| `shl_04 D_800D8C44` | `Shl04_state_handlers` | data | Behaviour (m7-solsw92 r1): The dispatcher uses f08 to index this state-handler table. |

### m7-namepass4 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_04 0x800D8ADC` | `Shl04_follow_contact_nop` (was `func_800D8ADC`) | func | Behaviour: Shl04_update_follow calls this empty hook with the follow record and 1 on contact. |
