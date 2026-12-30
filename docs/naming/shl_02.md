# Names: shl_02

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of shl_02, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Per-task naming notes

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_02 func_800D8804` | `Stg_dispatch_and_queue_contact` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function runs the shell state selected by f08, then queues its contact target and clears f7C. The complete family membership is recorded in [the task log](../naming-log/main-80040000.md#m7-solsw92-r1). |
| `shl_02 func_800D8C4C` | `Shl_update_aimed_shot` | func | Behaviour (m7-solsw92 r1 proposal, applied to this copy by m7-shlname1 r1): This function updates the aimed shot and its saved positions, then registers its collision span. The stage copies keep their address names (lane6 files); the family name is proposed for them: `st05:func_80126D98`, `st0a:func_801135CC`, `st0c:func_8010A9E8`, `st10:func_8010B3A4`, `st11:func_80107B00`, `st17:func_80112CCC`. |
| `shl_02 func_800D8F08` | `Stg_shot_fx_spawn` | func | Behaviour (m7-solsw92 r1 proposal, applied to this copy by m7-shlname1 r1): This function copies shot position and velocity into an allocated effect. The stage copies keep their address names (lane6 files); the family name is proposed for them: `st05:Stg_shot_fx_spawn`, `st0a:func_80113888`, `st0c:func_8010ACA4`, `st10:func_8010B660`, `st11:func_80107DBC`, `st17:func_80112F88`. |
| `shl_02 D_800D9014` | `Shl02_state_handlers` | data | Behaviour (m7-solsw92 r1): The dispatcher uses f08 to index this state-handler table. |

### m7-shllogoname1 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_02 D_800D9008` | `Shl02_collision_bounds` | data | `Shl_initialize_aimed_shot` puts this 12-byte object at record +0x78. `Map_wall_probe_actor` passes that field to the wall probe as six signed halfword bounds. |

## m7-wordview2 (StgRecPosHalves, 2026-12-13)

- `text.c`: the 3 `u16` reads of StgRec's position high halves (+0x1E / +0x22 / +0x26, the integer parts of the 16.16 words `f1C` / `f20` / `f24`) now read `((StgRecPosHalves *)rec)->f1C_hi` / `f20_hi` / `f24_hi`, a view cast over the owner record, still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). Functions: `Shl_update_aimed_shot`.
- Kept raw: none in this file.
- No names changed.

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_02/aimed_shot.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_02/aimed_shot.c` |
