# Names: shl_0c

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of shl_0c, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Per-task naming notes

| `shl_0c func_800D8840` | `Shl_initialize_player_bound_effect` | func | behaviour: state 0 of D_800D90EC seeds aim, scale and position from the player, registers contact and plays sound 0x134. Unique body; state table is in this unit. |
| `shl_0c func_800D8A88` | `Shl_update_player_bound_effect` | func | behaviour (m7-shlname1 r1, the earlier proposal applied): state 1 of `Shl0c_state_handlers`: follows the player aim and f3C8, reports contact/proximity at player +0x44C, ends on the player gate or the +0x55A timer with sound 0x135. The formlint plain forms (s16 casts, u32 locals) applied, the two `& 0xFF` masks commented NEEDED. |
| `shl_0c func_800D8D28`, `shl_0d func_800D8A6C` | `Shl_test_player_effect_end` | func | behaviour (m7-shlname1 r1, the earlier proposal applied to both copies): termination gate returns zero only for overlapping player flag masks and successful func_8004324C; the shl_0d copy takes an unused record parameter. |
| `shl_0c func_800D8D74` | `Shl_update_player_effect_contact` | func | behaviour (m7-shlname1 r1, the earlier proposal applied): two func_800341BC areas ahead of the fixed position use D_800D90AC[f0F], then clears their results. The s16 casts removed (formlint plain form). |
| `shl_0c func_800D8E8C` | `Shl_test_nearby_record_bearing` | func | behaviour (m7-shlname1 r1, the earlier proposal applied): scans D_8009CF88 live records with squared distance <=999999 and an open bearing interval around player yaw, half-angle from the variant table. |
| `shl_0c D_800D90CC` | `Shl_record_bearing_half_angles` | data | behaviour: nearby-record query selects the open bearing-window half-angle by f0F. All users are in this file; same-address symbols in shl_06/08 belong to separate overlays. |

### Actor reach box (m7-nearmain1 r1)

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_0c func_800D8804`, `shl_0d func_800D8804` | `Stg_dispatch_state` | func | Behaviour (m7-shlname1 r1, family name of m7-solsw92's proposal): runs the state handler selected by f08 through the overlay's table; the same family as shl_04/07. |
| `shl_0c D_800D908C` | `Shl0c_variant_scales` | data | behaviour (m7-shlname3 r1): indexed by the record's variant byte f0F (copied from the player's byte +0x558), the one factor `Shl_initialize_player_bound_effect` and `Shl_update_player_bound_effect` put in all three axes of `ScaleMatrix` for the effect's matrix +0x8C. |

### m7-shllogoname1 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `shl_0c D_800D9080` | `Shl0c_collision_bounds` | data | `Shl_initialize_player_bound_effect` puts this 12-byte object at record +0x78. `Map_wall_probe_actor` passes that field to the wall probe as six signed halfword bounds. |
| `shl_0c D_800D90AC` | `Shl0c_contact_radii` | data | `Shl_update_player_effect_contact` indexes eight 32-bit radii by the effect variant and passes the selected radius to both near-object registrations. `func_800341BC` stores it in quarter units. |

### m7-subrec145 r1: `text.c` first pass (nothing typed; kept-raw list)

No new type, no renames: the file is at its BASE text. The pass first put the matrix at
+0x8C behind a file-local `Shl0cMatrixRec` (`u8 prefix[0x8C]; MATRIX matrix;`, the form
of shl_02's `Shl02MatrixRec`) and took it back: `tools/subreclint.py` reports the field
`unproven` (its address only goes to `RotMatrixYXZ`, `ScaleMatrix` and `ApplyMatrix`;
no function of the file loads it, so it has no two readers, [M33]).

Kept raw and tagged (26 `PS1-layout` lines, 26 at BASE):

- `Shl_initialize_player_bound_effect` and `Shl_update_player_bound_effect`: the
  matrix address `(MATRIX *)((u8 *)rec + 0x8C)` (see above: no reader in this file).
- `Shl_initialize_player_bound_effect`: the word clear at +0xC8 (a `u32` store;
  `StgRec.fC8` is `u16`, and the file's `StgSubWords.fC8` has writers only); the
  player's byte +0x558 (inside `PlTail`'s padding: needs a shared member in
  `include/plwork.h`); the `u16` reads at +0x1E / +0x22 / +0x26 (the upper halves
  of the `s32` `StgMove.fix` words: no field of that width there).
- `Shl_update_player_bound_effect`: the same three `u16` reads; the three `u16`
  stores at +0xAC / +0xAE / +0xB0 through the base `rec + 0x88` (the fields are
  `s8`/`u8` and `s16`; the base is the function's own register); the player's
  flag byte +0x44C (`PL_WORK` padding) and timer halfword +0x55A (`PlTail`
  padding), whose lines carry codegen notes.
- `Shl_update_player_effect_contact`: the two owner extents `(u8 *)w + 0xC4` and
  `+ 0xBC` passed to `func_800341BC`, and the `StgSubWords` comment line.
- `Shl_test_nearby_record_bearing`: the base cast of the pool `D_8009CF88`
  (0x10C-byte records, declared as bytes in every unit) to `StgRec`.

## m7-wordview2 (StgRecPosHalves, 2026-12-13)

- `text.c`: the 6 `u16` reads of StgRec's position high halves (+0x1E / +0x22 / +0x26, the integer parts of the 16.16 words `f1C` / `f20` / `f24`) now read `((StgRecPosHalves *)rec)->f1C_hi` / `f20_hi` / `f24_hi`, a view cast over the owner record, still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). Functions: `Shl_initialize_player_bound_effect`, `Shl_update_player_bound_effect`.
- Kept raw: none in this file.
- No names changed.

## m7-wordview3 (hit word +0x35C, mask word +0xC8, 2026-12-14)

- `text.c`: the `u32` store of 0 to StgRec's hit mask word +0xC8 now writes `((StgHitC4 *)((u8 *)r + 0xC4))->f4.w`, the shared hit group view's mask word (`sw`, as shl_09 does), still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). Functions: `Shl_initialize_player_bound_effect`.
- Kept raw (tagged as before): none in this file.
- No names changed.

### m7-frenb4 r1 (row SH)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgSubWords.fBC` | `first_hit_word` (was `fBC`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:34); sites: `src/ovl/shl_0c/player_bound_effect.c` |
| `StgSubWords.fC0` | `first_near_slots` (was `fC0`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:34); sites: `src/ovl/shl_0c/player_bound_effect.c` |
| `StgSubWords.fC4` | `second_hit_word` (was `fC4`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:34); sites: `src/ovl/shl_0c/player_bound_effect.c` |
| `StgSubWords.fC8` | `second_near_slots` (was `fC8`) | field | `.team/m7-renameplan1fix1-r1-report.md` row SH (grp2:34); sites: `src/ovl/shl_0c/player_bound_effect.c` |

### m7-frenb4 r1 (row hSTG)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgHitC4.f4` | `hit_mask` (was `f4`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr5:29); sites: `include/ovl/stgrec.h`, `src/ovl/shl_0c/player_bound_effect.c` |
