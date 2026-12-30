# Names: shl_06

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of shl_06, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Names

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_06 0x800D8854` | `Shl06_initialize_spread_shots` (was `func_800D8854`) | func (FUNCTIONAL) | m7-fnname2 r1: applies the m7-solsw92 proposal (deferred only while FUNCTIONAL; this task names FUNCTIONAL functions): behaviour: state 0 of `Shl06_state_handlers`: aims the shot, then tries two extra shots and up to two more pairs by player level, and queues the firing sound; beside `Shl06_launch_shot`, `Shl06_update_shot`. Test `src/pc/functest/shl_06_Shl06_initialize_spread_shots.c` |

### The farmhits22 conversion (m7-farmhits22 r1, 2026-10-27): name kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `shl_06 0x800D8E44` | same | func | kept: throws the record off at a random heading/speed from the player's value, sets display and size bytes, goes on to func_800D8CB8/func_800D8D28 |

## Per-task naming notes

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_06 func_800D8804` | `Stg_dispatch_and_queue_contact` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function runs the shell state selected by f08, then queues its contact target and clears f7C. The complete family membership is recorded in [the task log](../naming-log/main-80040000.md#m7-solsw92-r1). |
| `shl_06 func_800D8854` | `Shl06_initialize_spread_shots` | func | applied by m7-fnname2 r1 (its own row) while FUNCTIONAL. Behaviour (m7-solsw92 r1 proposal): This function aims the original shot, then attempts two extra shots and up to two additional pairs. Its existing assembly-derived fixture is retained. |
| `shl_06 func_800D8C2C` | `Shl06_spawn_impact` | func | Behaviour (m7-solsw92 r1): This function allocates an impact effect at the shot position when contact ends flight. |
| `shl_06 func_800D8D28` | `Shl06_register_collision` | func | Behaviour (m7-solsw92 r1): This function registers the current and previous shot positions with extent 0x20. |
| `shl_06 func_800D8DD8` | `Shl06_copy_shot` | func | Behaviour (m7-solsw92 r1): This function copies the shot's type, owner, position, fixed-point coordinates and heading to a fresh slot. |
| `shl_06 func_800D8E44` | `Shl06_launch_shot` | func | Behaviour (m7-solsw92 r1): This function launches a shot using the supplied pitch and yaw with random pitch and speed variation. |
| `shl_06 D_800D90CC` | `Shl06_state_handlers` | data | Behaviour (m7-solsw92 r1): The dispatcher uses f08 to index this state-handler table. |
| `shl_06 D_800D909C` | `Shl06_display_size_pairs` | data | Behaviour (m7-solsw92 r1): Six word pairs in this table supply shot display bytes +0x96 and +0x97, with f09 selecting the pair. |

### m7-namecarry1 r1: proven pool-header byte

| Address | Name | Kind | Source |
|---|---|---|---|
| `Shl06Rec +0x01 (text.c)` | `pool_id` (was `pad1`) | field | Shl06_initialize_spread_shots passes Pool_take_child_effect_slot results to Shl06_copy_shot. The allocator uses D_800BFB20; Pool_reset_actor_pools clears the bank and writes 0x10 OR slot index at byte 1. Ruling 1: initialized by the full-bank clear and subsequent byte store, not padding. |

### m7-namepass4 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_06 0x800D8CB8` | `Shl06_shot_launch_nop` (was `func_800D8CB8`) | func | Behaviour: Shl06_launch_shot passes the shot and its rotation matrix to this empty hook before registering collision. |

### m7-shllogoname1 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_06 D_800D9090` | `Shl06_collision_bounds` | data | `Shl06_launch_shot` puts this 12-byte object at record +0x78. `Map_wall_probe_actor` passes that field to the wall probe as six signed halfword bounds. |

### m7-subrec167 r1: first sub-record survey

Surveyed all tagged sites in `src/ovl/shl_06/spread_shot.c` against the existing
file-local `Shl06Rec` (0x68), `Shl06ShotSize` (0x08), and shared views.
No new types or fields were established; no existing names or bodies changed.

- `Shl06_initialize_spread_shots` and `Shl06_update_shot` are frozen FAKEMATCH
  bodies. The latter's display stores at +0x90/+0x92/+0x94 and +0x96/+0x97
  remain untouched.
- Both `Shl06_register_collision` call arms pass owner extents at +0x14,
  +0x2C and +0xC4; these remain owner-relative addresses.
- `Shl06_launch_shot` already uses shared `StgPosUV` at +0x90. Making that
  view an owner member would need additional field-reader evidence.
- Launch's +0xC8 clear is an `s32` access (`sw` at object +0x67C), whereas
  `StgRec.fC8` is `u16` and `StgHitC4.f4.w` is `u32`. No compatible field
  or pair of signed-word reader functions was established.
- The +0xA4 `StgPos` aggregate store uses `swl`/`swr` at +0x780..+0x78C;
  the generic record's byte/word fields do not describe that aggregate.
  This function only writes it; no two distinct readers were established.
- High halves +0x1E/+0x22/+0x26 are unsigned reads (`lhu` at +0x790,
  +0x794, +0x798). `StgPos32` exposes signed words, not these halfwords;
  the update handler's word reads and shifts are not halfword readers.
- The +0x98 store is `u16` (`sh` at +0x828); `StgRec.f98` is `u32`.
  No two reading functions were established for a new halfword field.

Opcode evidence: baseline MJS job `261211-082455-2909b6`, revision
`4fb8d32c7086746c43ac5383420688597020dad1`, built shl_06 `text.c.o`.
The whole file was surveyed; these sites are retained for their stated
scope, layout or reader-evidence limits, without a codegen experiment.

## m7-wordview2 (StgRecPosHalves, 2026-12-13)

- `text.c`: the 3 `u16` reads of StgRec's position high halves (+0x1E / +0x22 / +0x26, the integer parts of the 16.16 words `f1C` / `f20` / `f24`) now read `((StgRecPosHalves *)rec)->f1C_hi` / `f20_hi` / `f24_hi`, a view cast over the owner record, still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). Functions: `Shl06_launch_shot`.
- Kept raw: none in this file.
- No names changed.

### m7-frenb4 r1 (row SH)

| Address | Name | Kind | Source |
|---|---|---|---|
| `Shl06Rec.f0C` | `contact_mask_selector` (was `f0C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:28); sites: `src/ovl/shl_06/spread_shot.c` |
| `Shl06Rec.f64` | `launch_yaw` (was `f64`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:28); sites: `src/ovl/shl_06/spread_shot.c` |

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_06/spread_shot.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_06/spread_shot.c` |
| `StgFx.f38` | `pos` (was `f38`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_06/spread_shot.c` |

### m7-frenb4 r1 (row hSR)

| Address | Name | Kind | Source |
|---|---|---|---|
| `SceneRec.f08` | `first_selector` (was `f08`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/shl_06/spread_shot.c` |
