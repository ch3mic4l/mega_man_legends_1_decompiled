# Names: shl_03

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of shl_03, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Per-task naming notes

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_03 func_800D8804` | `Stg_dispatch_and_queue_contact` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function runs the shell state selected by f08, then queues its contact target and clears f7C. The complete family membership is recorded in [the task log](../naming-log/main-80040000.md#m7-solsw92-r1). |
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
| `shl_03 0x800D8E2C` | `Shl03_impact_variants` (was `D_800D8E2C`) | data | `Shl03_spawn_impact` at `src/ovl/shl_03/trail_shot.c:191`. The selected player level indexes the variant written to the spawned impact effect. |

### m7-shllogoname1 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_03 D_800D8E18` | `Shl03_collision_bounds` | data | `Shl03_initialize_shot` puts this 12-byte object at record +0x78. `Map_wall_probe_actor` passes that field to the wall probe as six signed halfword bounds. |

### m7-subrec141 r1: `text.c` first pass (existing shared views only)

No new type, field or name; the file-local `Shl03P16` (four words, used once) is
gone. Existing shared members replace raw accesses of the same offset, width and
signedness:

- `StgRec.f08` (`u8`, +0x08): the state byte `Stg_dispatch_and_queue_contact`
  indexes the handler table with (was `rec[8]` on a `u8 *`).
- `StgMove.fix` / `fix2` (`StgPos32`, +0x1C / +0x34) and `StgMove.pos` / `pos2`
  (`StgPos`, +0x14 / +0x2C): the two block copies of `Shl03_initialize_shot`, in
  the form `Shl03_update_shot` already has.
- `StgPosUV.u` / `v` (`u8`, +0x96 / +0x97 through the display position at +0x90):
  the two size-byte stores of `Shl03_initialize_shot` (still tagged: the view is a
  cast of record + 0x90).

Kept raw and tagged in `Shl03_initialize_shot`: the word clear at +0xC8 (an `s32`
store; `StgRec.fC8` is `u16`, `StgHitC4.f4.w` is `u32`); the 8-byte direction
copy at +0xA4 (`StgRec.fA4` is a byte); the `u16` reads at +0x1E / +0x22 / +0x26
(the high halves of the fixed-point words; one reader function); the `u16` stores
at +0x90 / +0x92 / +0x94 and at +0x32 (`StgPosUV.x/y/z` and `StgPos.w` are `s16`:
signedness); the `u16` store over `f98`; the player's signed byte +0x50C
(`PL_WORK` has no member there). Kept as they are: the owner extents
`Shl03_register_collision` passes to `Nearobj_append_pair` (+0x14, +0x2C, +0xC4)
and the FAKEMATCH body `Shl03_update_shot`.

## m7-wordview2 (StgRecPosHalves, 2026-12-13)

- `text.c`: the 3 `u16` reads of StgRec's position high halves (+0x1E / +0x22 / +0x26, the integer parts of the 16.16 words `f1C` / `f20` / `f24`) now read `((StgRecPosHalves *)rec)->f1C_hi` / `f20_hi` / `f24_hi`, a view cast over the owner record, still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). Functions: `Shl03_initialize_shot`.
- Kept raw: none in this file.
- No names changed.

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_03/trail_shot.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_03/trail_shot.c` |
| `StgFx.f38` | `pos` (was `f38`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_03/trail_shot.c` |
