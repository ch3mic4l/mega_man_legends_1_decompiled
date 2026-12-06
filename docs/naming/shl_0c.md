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
