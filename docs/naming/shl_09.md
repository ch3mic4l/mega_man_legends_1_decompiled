# Names: shl_09

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of shl_09, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Per-task naming notes

| Address | Name | Kind | Source |
|---|---|---|---|
| `shl_09 func_800D8804` | `Shl09_dispatch_effect` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function clears mask 0x80 from the effect selector and runs the selected D_800D9730 handler. |
| `shl_09 func_800D8848` | `Shl09_dispatch_attached_state` | func | Behaviour (m7-solsw92 r1 proposal `Stg_dispatch_state`, applied by m7-shlname1 r1 with an own name): runs the effect state selected by f08 through `Shl09_attached_states`. shl_09 holds three copies of the dispatch family, so each takes its table's name instead of the family name. |
| `shl_09 func_800D8884` | `Shl09_initialize_attached_effect` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function initializes an effect at the player attachment position and copies its motion history. |
| `shl_09 func_800D896C` | `Shl09_update_attached_effect` | func | Behaviour (m7-solsw92 r1): This function follows the player attachment position and refreshes matrix and collision until the timer expires. |
| `shl_09 func_800D8A5C` | `Shl09_dispatch_flying_state` | func | Behaviour (m7-solsw92 r1 proposal `Stg_dispatch_state`, applied by m7-shlname1 r1 with an own name): runs the effect state selected by f08 through `Shl09_flying_states`. shl_09 holds three copies of the dispatch family, so each takes its table's name instead of the family name. |
| `shl_09 func_800D8A98` | `Shl09_initialize_flying_effect` | func | Behaviour (m7-solsw92 r1): This function initializes a flying effect at the player attachment position using current aim and yaw. |
| `shl_09 func_800D8C64` | `Shl09_update_flying_effect` | func | Behaviour (m7-solsw92 r1): This function advances the flying effect and its saved positions, then refreshes collision. |
| `shl_09 func_800D8D68` | `Shl09_fade_flying_effect` | func | Behaviour (m7-solsw92 r1): This function shrinks the flying effect matrix and fades its colour using the remaining-frame counter. |
| `shl_09 func_800D8E2C` | `Shl09_dispatch_transient_state` | func | Behaviour (m7-solsw92 r1 proposal `Stg_dispatch_state`, applied by m7-shlname1 r1 with an own name): runs the effect state selected by f08 through `Shl09_transient_states`. shl_09 holds three copies of the dispatch family, so each takes its table's name instead of the family name. |
| `shl_09 D_800D9730` | `Shl09_mode_handlers` | data | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): The dispatcher indexes this mode-handler table with f3 after clearing mask 0x80. |
| `shl_09 D_800D973C` | `Shl09_attached_states` | data | Behaviour (m7-solsw92 r1): The first mode dispatcher indexes this state-handler table with f08. |
| `shl_09 D_800D9744` | `Shl09_flying_states` | data | Behaviour (m7-solsw92 r1): The flying-mode dispatcher indexes this state-handler table with f08. |
| `shl_09 D_800D9750` | `Shl09_transient_states` | data | Behaviour (m7-solsw92 r1): The third mode dispatcher indexes this state-handler table with f08. |
| `shl_09 func_800D8E68` | `Shl09_initialize_transient_effect` | func | Behaviour (m7-solsw92 r1): This function initializes the transient effect display, first table-driven size pair and frame counter. |
| `shl_09 func_800D8EDC` | `Shl09_update_transient_effect` | func | Behaviour (m7-solsw92 r1): This function advances the transient effect frame and loads its display size pair from D_800D9724/D_800D9725. |
| `shl_09 func_800D8F50` | `Shl09_register_attached_effect` | func | superseded: named `Shl09_update_attachment_matrix` (m7-shlname2 proposal, m7-shlname4 r1). Behaviour (proposed; m7-solsw92 r1): This function builds the effect matrix from the player matrix and registers its offset collision span. The name is proposed because its substitution selects lint that requires a body edit. |
| `shl_09 func_800D922C` | `Shl09_register_forward_span` | func | Behaviour (m7-solsw92 r1): This function registers a forward span below the player using current aim and the player's slot-9 contact value. |
| `shl_09 func_800D9398` | `Shl09_register_flying_collision` | func | Behaviour (m7-solsw92 r1): This function registers the flying effect's current and previous positions with radii 8 and 0x5C. |
| `shl_09 func_800D942C` | `Shl09_spawn_flying_child` | func | Behaviour (m7-solsw92 r1, renamed when MATCHING in m7-retry20c r1): This function allocates a flying-mode child carrying the source effect type and owner. |
| `shl_09 func_800D947C` | `Shl09_spawn_forward_effect` | func | Behaviour (m7-solsw92 r1, renamed in m7-retry20c r1, FUNCTIONAL with its test since r2): This function allocates a transient effect carrying the source effect type and owner. |
| `shl_09 func_800D9570` | `Shl09_copy_attachment_position` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function copies D_800B5578 into the effect's position, fixed-point coordinates and display position. |
| `shl_09 func_800D9608` | `Shl09_calculate_forward_step` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function writes a three-component forward step from current aim, player yaw and the supplied length. |
| `shl_09 D_800D9724` | `Shl09_display_size_pairs` | data | Behaviour (m7-solsw92 r1): Byte pairs in this table supply transient-effect display bytes +0x96 and +0x97. |
| `shl_09 D_800D9725` | `Shl09_display_heights` | data | Behaviour (m7-solsw92 r1): This interior symbol starts one byte into Shl09_display_size_pairs, and stride-two reads supply display byte +0x97. |
| `shl_09 D_800D9758` | `Shl09_attachment_offsets` | data | Behaviour (m7-solsw92 r1): The player level selects a multiplier from this table for the collision offset derived from the player matrix. |
| `shl_09 D_800D9778` | `Shl09_attachment_radii` | data | Behaviour (m7-solsw92 r1): The player level selects a radius from this table for both extents of attached-effect collision registration. |
| `shl_09 D_800D9798` | `Shl09_attachment_scales` | data | Behaviour (m7-solsw92 r1): The player level selects y and xz matrix scale adjustments from this table, and each adjustment is added to 0x1000. |
| `shl_09 D_800D9704` | `Shl09_flying_contact_values` | data | Behaviour (m7-solsw92 r1): The player level selects the flying-effect contact value from this table. |
| `shl_09 D_800D97D8` | `Shl09_forward_radii` | data | Behaviour (m7-solsw92 r1): The player level selects a radius from this table for both extents of the forward collision span. |

### Actor reach box (m7-nearmain1 r1)

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_09 0x800D8F50` | `Shl09_update_attachment_matrix` (was `func_800D8F50`) | func (FUNCTIONAL) | m7-shlname4 r1, the m7-shlname2 r1 proposal applied (test `src/pc/functest/shl_09_Shl09_update_attachment_matrix.c`): behaviour: builds the attached effect's matrix from the player's matrix and the level tables `Shl09_attachment_offsets` / `_scales` / `_radii`, and registers it in the near-object table; run by the effect's set-up and its per-frame step. |

### m7-shllogoname1 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_09 D_800D96F8` | `Shl09_collision_bounds` | data | `Shl09_initialize_attached_effect` puts this 12-byte object at record +0x78. `Map_wall_probe_actor` passes that field to the wall probe as six signed halfword bounds. `Shl09_initialize_flying_effect` installs the same bounds. |
| `shl_09 D_800D979C` | `Shl09_first_attachment_xz_scale` | data | Four-byte X/Z scale in row 0 of `Shl09_attachment_scales[8]`. `Shl09_update_attachment_matrix` reads row +4 with an eight-byte stride and adds 0x1000 for both X and Z. The linked fragment from this member through row 7 is 60 bytes. |

### m7-subrec135 r1 (sub-record typing, first pass on `text.c`)

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_09 Shl09MatrixRec.matrix` (+0x8C) | `matrix` (file-local `Shl09MatrixRec`, already at BASE; typedef moved above its first user) | field (MATRIX) | Readers: `Shl09_initialize_flying_effect` (RotMatrixYXZ / ScaleMatrix build it), `Shl09_fade_flying_effect` (the shade step reads it through its `matrix` local); bytes identical. |
| `shl_09 StgRec +0xC8` | shared `StgHitC4.f4.w` (`include/ovl/stgrec.h`, unchanged) | field (u32, sw) | `Shl09_initialize_attached_effect` and `Shl09_initialize_flying_effect` clear the hit mask word through the shared view (cast tagged PS1-layout, as the header asks). |

Kept raw and tagged: the player's signed byte +0x53C in `Shl09_register_forward_span` (the typed `PL_WORK.f4F4.attachment_level` read was withdrawn: subreclint could not tie the folded `D_800B51B0+0x53C` address to the field) and in `Shl09_register_flying_collision` (lbu read sign-extended at the index: sign differs); the `Nearobj_append_pair` position arguments +0x14/+0x2C/+0xC4 (owner extents passed to a callee); +0x44 passed to `Shl09_calculate_forward_step` (owner extent); the FAKEMATCH, FUNCTIONAL and INCLUDE_ASM bodies untouched.

### m7-subrec233 r1 (sub-record typing, second pass on `text.c`, from `Shl09_dispatch_transient_state`)

No new type, field or name: the pass reuses shared views only.

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_09 StgRec +0x96/+0x97` | shared `StgEffectMotionRec.shape_u` / `shape_v` (`include/ovl/stgrec.h`, unchanged) | field (u8, sb) | `Shl09_update_transient_effect` stores both shape bytes, `Shl09_initialize_transient_effect` the +0x97 one; bytes identical (3 landed stores across 2 functions after `m7-subrec233fix1 r1`). |

Kept raw and tagged: the two +0xC8 stores of `Shl09_register_forward_span` and `Shl09_register_flying_collision` (signedness
carry: BASE writes through `s32 *` while shared `StgHitC4.f4.w` is `u32`; restored in `m7-subrec233fix1 r1`); the +0x96 store of
`Shl09_initialize_transient_effect` (under its NEEDED f0D-reread comment, protected); the
halfword stores +0x98/+0x9A (one writer, no reader: [M33]); the display position halfwords +0xAC/+0xAE/+0xB0 and the `StgPos`
copy to +0xAC (stores only, and `StgRec` declares `s8 anim_id`/`s16` there: sign and width differ); the upper halves of the
16.16 words +0x1E/+0x22/+0x26 (halfword views of word members: WORD VIEW class); the player byte +0x53C; owner and callee
extents (`Nearobj_append_pair` +0x14/+0x2C/+0xC4, `Shl09_calculate_forward_step` +0x44, `func_8002F9C4` +0x3); the FAKEMATCH and
NON_MATCHING bodies.

## m7-wordview2 (StgRecPosHalves, 2026-12-13)

- `text.c`: the 3 `u16` reads of StgRec's position high halves (+0x1E / +0x22 / +0x26, the integer parts of the 16.16 words `f1C` / `f20` / `f24`) now read `((StgRecPosHalves *)rec)->f1C_hi` / `f20_hi` / `f24_hi`, a view cast over the owner record, still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). Functions: `Shl09_update_flying_effect`.
- Kept raw: none in this file.
- No names changed.

### m7-frenb4 r1 (row SH)

| Address | Name | Kind | Source |
|---|---|---|---|
| `Shl09MatrixRec.f0F` | `frames_left` (was `f0F`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:30); sites: `src/ovl/shl_09/attached_effect.c` |

### m7-frenb4 r1 (row hSTG)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgHitC4.f4` | `hit_mask` (was `f4`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr5:29); sites: `include/ovl/stgrec.h`, `src/ovl/shl_09/attached_effect.c` |

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_09/attached_effect.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/shl_09/attached_effect.c` |
