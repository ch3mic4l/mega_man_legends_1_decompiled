# Names: shl_07

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of shl_07, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Per-task naming notes

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_07 func_800D8804` | `Stg_dispatch_state` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function runs the shell state selected by f08 through its local handler table. The complete family membership is recorded in [the task log](../naming-log/main-80040000.md#m7-solsw92-r1). |
| `shl_07 0x800D8840` | `Shl07_initialize_attraction` (was `func_800D8840`) | func | Applied by m7-stgapply73 r1 (ruling 23: no live claim of another lane covers `src/ovl/shl_07/attract_effect.c`). Behaviour (the m7-solsw92 r1 proposal): state 0 of `Shl07_state_handlers`: clears the near-object mask and frame counter, then enters the attraction state and queues sound 0x12B at the record's position. It stayed a proposal while its unused frame space had only an other-overlay witness; m7-shlname4 r1 made it FAKEMATCH(frame-pad), and `tools/fakematch.py` follows a `[sym]` default-name rename of a FAKEMATCH function's own definition (m7-shlname3 r1), so the body is unchanged and the functest moved with the name. |
| `shl_07 func_800D888C` | `Shl07_attract_effects` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function moves nearby variant-0x87 effects toward the owner using the selected radius and speed. |
| `shl_07 D_800D8C28` | `Shl07_state_handlers` | data | Behaviour (m7-solsw92 r1): The dispatcher uses f08 to index this state-handler table. |
| `shl_07 D_800D8C30` | `Shl07_attraction_speeds` | data | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): D_800B56E0 selects a speed from this table; positive values scale normalized effect motion, and nonpositive values select relocation. |

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_07/attract_effect.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_07/attract_effect.c` |
| `StgFx.f38` | `pos` (was `f38`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_07/attract_effect.c` |
