# Naming log: st1a

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name st1a most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-names8 r1: lane4 overlay comments and local names (2026-11-01)

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st1a `0x80106FBC` (`func_80106FBC`) | `Stg_sequence_pair_select_first` | func, MATCHING | Selects D_801314EC[index] into the first SeqPair sequence address and clears its cursor and outputs. |
| st1a `0x80106FF4` (`func_80106FF4`) | `Stg_sequence_pair_select_second` | func, MATCHING | Selects D_8013154C[index] into the second SeqPair sequence address and clears its cursor and outputs. |
| st1a `0x8010702C` (`func_8010702C`) | `Stg_sequence_pair_step` | func, MATCHING | Steps both sequences using hold/restart markers and copies current bytes to the paired outputs and player bytes. All three symbol consumers, including declarations and PC doubles, follow the names. |
| st1a (8 files) | other names unchanged | comments / locals | 89 short comments; locals or parameters named in 149 functions (242 mappings). Five site comments in `finale_scene.c` record measured form evidence, and PS1-layout tags in `text.c` cover the second sequence block. Unknown actor, event, table and field meanings keep their names; no code, layout or type change. |
| st1d (7 files) | other names unchanged | comments / locals | 16 short comments; locals or parameters named in 37 functions (90 mappings). Unknown meanings keep their names; no code, layout or type change. |
| st0b (3 files) | other names unchanged | comments / locals | 16 short comments; locals or parameters named in 16 functions (29 mappings). Unknown meanings keep their names; no code, layout or type change. |
| st14 (5 files) | other names unchanged | comments / locals | 10 short comments; locals or parameters named in 7 functions (11 mappings). Unknown meanings keep their names; no code, layout or type change. |

## m7-stagesingle4 r1: single-copy stage FUNCTIONALs (lane4)

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st1a `0x80119320`, `0x80119714` | keep `func_` | func | the init and per-tick update of a foe record (life f6E, block at +0x440); the foe's kind is not known, so no `Subsys_verb_noun` name. Locals `anim` (fAC, the animation number) and `entry` (the D_80132DE4 value stored in f78). The new `static inline` helper `Foe_set_tint` (no symbol) sets the colour halfword of the 16 vectors from 0x180; func_8011C260 writes the same halfwords with 0x7FFF. |
| st1a `0x801146D8` | keep `func_` | func | the per-tick script of an actor driven by the scene record (states f08 0..7 keyed on the scene counter word); which actor is not known. Locals `scene` (the scene record), `sub_rec` (f4E0), `anim` (fAC). |
| st1a `0x8011BC80` | keep `func_` | func | spawns one object (f02 = 0x13) from the `func_80031498` pool and rounds its position; which object is not known. Local `obj`; comment refreshed. |
| st1a `0x80105DD8`, `0x8010693C` | keep `func_` | func | first-tick stage-event steps that clear bit 1 of the player's f00 and of a linked flag byte and set bit 1 of others; which events is not known. Local `pl` (the player). Comments refreshed. (The r1 helper `Stg_flags_clear` was dropped with the review fix: both functions are FUNCTIONAL again.) |
| st1a `0x8012ABE0` | keep `func_` | func | grey fade step of a stage effect: counts the shade f0D down to 0, writes into f18 the signed weighted sum of the shade on three channels with code 0x2E and moves the effect; which effect is not known. Local `shade`. The `static inline` helper `Stg_rgb_code_sum` (no symbol; r1 `Stg_rgb_code_word`, renamed by the r1 review) returns r + g * 0x100 + b * 0x10000 + code * 0x1000000: a GPU colour word only for channels 0..255, since a negative shade borrows into the bytes above (-1 gives 0x2DFEFEFF, not 0x2EFFFFFF). |
| include/scene.h | `SceneRec` | type | a typed view of the scene record `Scene_work` (D_800C4C48): f04 the state word, f08/f09 the bytes at D_800C4C50/51, f10 the scene counter word, f1C, f24 (offsets from the existing PS1-layout reads in st0b, st07, st1b and st19); main keeps its scalar declarations. |

## m7-solsw3 r1

`st1a func_8011C260` keeps its symbol: the damage reaction is clear, but the foe kind and descriptor table are not identified.
The comment is shortened to its inputs, effects and return value. Locals name the hit sub-record, hit word, damage,
threshold test and pad-fill loop. No globals or shared fields are renamed.

## m7-lockmask1 r1 (swfix)
| Address | Name | Kind | Source |
|---|---|---|---|
| st08 `0x801082F0` | same | func | kept: MATCHING since m7-lockmask1 (`lock_clear` mask local, 11-03 ruling); the proposal `Stg_run_camera_hold_scene` (m7-stageasm49) waits: renaming moves its functest key in `src/pc/functest/main.c` / `functest.h`, which other lanes are changing |
| st1a `0x80105DD8` | same | func | kept: a first-tick stage-event step (clears mask 0x02 on the player and on the flag byte at +0x54); which event is not read |
| st1a `0x8010693C` | same | func | kept: the same kind of first-tick event step (mask 0x02 cleared at the player and f24, set at f28 and f2C); which event is not read |
| st1a `0x8010441C` | same | func | kept: the timed player-camera entry (stages the camera, then releases both lock bits with mask 0x02); renaming would move its functest key in `src/pc/functest/main.c` / `functest.h`, which other lanes are changing |

Locals: `rec`, `pl`, `target`, `cam` (st08) and `rec`, `pl` (st1a) and `record`, `player`, `y` (st1a `func_8010441C`) are role names; `lock_clear` is the ~2 mask the asm holds in its own register.

## m7-family185c r1

2026-11-05: st1a `func_8010D468`, the last family 185 copy, took the st13 early-return form
(MATCHING, D12 arms gone) and the st00 comment, naming its caller `func_8010CBD4` (states 1 and 7).
The parameter stays `obj`. Family 491 (st09 `func_8010F780`, st1a `func_8010F9A8`, st13
`func_801102D4`) has no honest form (`docs/hard/hard-m7-family185c.md`). The st09 and st1a copies are
FUNCTIONAL, with a comment that matches st13's; no names were changed. No function or field name is
asserted, so there are no `docs/naming.md` rows.

## m7-solsw123 r1

No promotions or renames. All 15 assigned st1a functions remain FUNCTIONAL after baseline/history screening and eight new, non-matching halfword-store probes. No new name is sufficiently established for a names-table row. See `docs/hard/hard-m7-solsw123.md` for the per-function rulings and untouched family copies.

## m7-solsw136 r1

The promoted st1a `func_80118440` keeps its address name because the object kind
and state-table meanings are unidentified. Its existing four-line behaviour
comment is retained; locals/parameter are now `header`, `obj`, `anim_id`, and
`cursor_block`. The typed `StgAnimCursorBlock` names the two real fields at +2
and +0x12 used by this step. Shared globals and fields keep their names; changing
them would reach outside the pool. The existing `st1a_func_80118440` fixture is
retained unchanged as regression coverage. No other function received a naming
pass because no other pool function was promoted.

## m7-solsw125 r1

`st1a func_801146D8` keeps its existing behaviour comment and readable `rec`, `anim`,
`sub_rec` and `scene` locals; the input header is now `header`. The actor's identity
is not established by its scene-counter script, so its `func_` name stays. The
shared scene record keeps its existing symbol; no shared field or symbol is renamed.
The existing equivalence fixture is retained for regression coverage.

`st1a func_80114CB8` keeps its existing behaviour comment; its parameter and locals
are `header`, `rec`, `anim` and `cursor`. Its actor is known only by its dispatch
table and message cursors, so the function and shared globals keep their names.
The existing equivalence fixture is retained.

`st1a func_80115970` keeps its existing behaviour comment and now uses `header`,
`rec`, `anim` and `cursor`, matching the roles in func_80114CB8. Its actor and
dispatch-table identity remain unknown, so no shared symbol or field is renamed.
The existing equivalence fixture is retained.

`st1a func_801169B0` keeps its existing behaviour comment and uses `rec`,
`hit_meter`, `turn`, `damage`, `start_recoil` and `tail` for its locals. The new local
`Stg1aActorTail` view covers the actual words, bearing position and pursuit counters
at actor +0x4E0; only the position has a semantic field name (`bearing_pos`). The
actor's identity is unknown, so its function, table globals and shared fields keep
their names. There was no dedicated fixture for this function to retire.

`st1a func_80116EBC` keeps its existing behaviour comment and uses `rec`, `player`,
`tail`, `new_heading`, `in_window`, `action_wait`, `flagged_frames`, `step_wait`,
`heading_bits`, `reference_bits`, `heading_delta` and `delta_magnitude`. Its actor
identity and the meanings of the tail's flags remain unknown, so its function and
shared fields keep their names. `Player_heading` is a proposal row in naming.md: its
shared users are outside this pool. The existing equivalence fixture is retained.

## m7-names20 r1: st1a (2026-11-06)

Naming-only cleanup, largest remaining default-name units first. Existing comments, member spellings, types and executable forms are preserved. Local roles follow their declarations, stores and named calls; no function, global or field symbol is renamed. Families reaching other lanes remain deferred. Required checks and exact Tested SHA are in `.team/m7-names20-r1-report.md`.

### ground_actors.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_8010C530` | `arg0` → `obj`, `arg1` → `other`, `arg2` → `state_out` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010C688` | `arg0` → `obj`, `arg1` → `other`, `arg2` → `state_out` | Proposal only; existing required device lacks its own codegen comment: reread `other->f09` x3 cached in a new local of the field's own type; existing required device lacks its own codegen comment: reread `other->f10` x3 cached in a new local of the field's own type |
| `func_8010C784` | `arg0` → `obj`, `arg1` → `other`, `arg2` → `state_out` | Proposal only; existing required device lacks its own codegen comment: reread `other->f09` x4 cached in a new local of the field's own type; existing required device lacks its own codegen comment: reread `other->f10` x4 cached in a new local of the field's own type |
| `func_8010C8A0` | `arg0` → `obj`, `temp_v0` → `delay`, `temp_v0_2` → `delay_left`, `var_a0` → `next_value` | Proposal only; existing required device lacks its own codegen comment: local `delay_left`: s8 -> s32; existing required device lacks its own codegen comment: local `next_value`: u8 -> u32; existing required device lacks its own codegen comment: local `next_value`: u8 -> s32; existing gated device has a plain matching alternative: cast `(u8)` removed; existing gated device has a plain matching alternative: cast `(s8)` removed |
| `func_8010C96C` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010CA38` | `arg0` → `obj`, `sp18` → `offset` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010D00C` | `arg0` → `obj`, `temp_s1` → `group` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010D284` | `arg0` → `obj` | Proposal only; existing required device lacks its own codegen comment: local `left`: u8 -> u32; existing required device lacks its own codegen comment: local `left`: u8 -> s32 |
| `func_8010D2F4` | `arg0` → `obj` | Proposal only; existing required device lacks its own codegen comment: mask `& 0xFF` removed; existing required device lacks its own codegen comment: reread `obj->state` x2 cached in a new local of the field's own type |
| `func_8010D3D0` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010D448` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010D4B4` | `arg0` → `obj`, `sp10` → `result_words`, `sp20` → `test_params` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010D5B4` | `arg0` → `out_pos`, `arg1` → `heading`, `arg2` → `forward`, `arg3` → `height`, `arg4` → `lateral`, `var_a0` → `adjusted_heading`, `var_s2` → `forward_offset`, `var_s1` → `lateral_offset` | Proposal only; existing required device lacks its own codegen comment: local `forward_offset`: s16 -> s32; existing required device lacks its own codegen comment: local `lateral_offset`: s16 -> s32 |
| `func_8010D694` | `arg0` → `obj`, `temp_v0` → `spawned` | Proposal only; existing gated device has a plain matching alternative: local `f56`: u16 -> u32 |
| `func_8010DC90` | `arg0` → `obj`, `temp_s0` → `pos`, `temp_v0` → `heading_result` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8010DEA4` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010DEDC` | `arg0` → `obj`, `temp_v0` → `countdown` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010DF28` | `arg0` → `obj`, `temp_v0` → `countdown` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010DFB8` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E01C` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E13C` | `arg0` → `obj`, `var_a1` → `play_sound`, `temp_v0` → `countdown`, `temp_v1` → `anim_frame`, `temp_v2` → `state`, `temp_v3` → `type_flags` | Proposal only; existing required device lacks its own codegen comment: local `countdown`: u16 -> u32; existing required device lacks its own codegen comment: local `countdown`: u16 -> s32; existing gated device has a plain matching alternative: local `anim_frame`: u8 -> u32; existing gated device has a plain matching alternative: local `state`: u8 -> u32; existing gated device has a plain matching alternative: local `type_flags`: u8 -> u32; existing gated device has a plain matching alternative: cast `(s16)` removed; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010E21C` | `arg0` → `obj`, `var_a0` → `play_sound`, `var_s1` → `finished`, `temp_v0` → `countdown`, `temp_v1` → `anim_frame`, `temp_v2` → `state`, `temp_v3` → `type_flags`, `temp_s2` → `tail` | Proposal only; existing required device lacks its own codegen comment: local `countdown`: u16 -> u32; existing required device lacks its own codegen comment: local `countdown`: u16 -> s32; existing gated device has a plain matching alternative: local `anim_frame`: u8 -> u32; existing gated device has a plain matching alternative: local `state`: u8 -> u32; existing gated device has a plain matching alternative: local `type_flags`: u8 -> u32; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010E354` | `arg0` → `obj`, `temp` → `countdown` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E390` | `arg0` → `obj`, `temp_v0` → `countdown` | Proposal only; existing required device lacks its own codegen comment: local `countdown`: u16 -> u32; existing required device lacks its own codegen comment: local `countdown`: u16 -> s32 |
| `func_8010E430` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E470` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E4F0` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E564` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E588` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E5E0` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E5F8` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E624` | `arg0` → `obj` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8010E658` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E6A8` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010EC5C` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010ECF0` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010ED2C` | `arg0` → `obj`, `temp_v0` → `turn_delta` | Proposal only; existing gated device has a plain matching alternative: local `turn_delta`: s16 -> s32; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010EDBC` | `arg0` → `obj`, `temp_v0` → `turn_result`, `temp_v0_2` → `turn_delta`, `temp_v1` → `anim_frame` | Proposal only; existing gated device has a plain matching alternative: local `anim_frame`: u8 -> u32; existing gated device has a plain matching alternative: cast `(s16)` removed; existing required device lacks its own codegen comment: cast `(s16)` removed; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010EE8C` | `arg0` → `obj`, `temp_v0` → `spawned` | Proposal only; existing required device lacks its own codegen comment: reread `obj->f56` x2 cached in a new local of the field's own type; existing gated device has a plain matching alternative: cast `(u16)` removed; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010EF90` | `arg0` → `obj` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010EFB8` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010EFFC` | `arg0` → `obj`, `temp_v0` → `hit_result` | Proposal only; existing gated device has a plain matching alternative: local `hit_result`: s8 -> s32; existing required device lacks its own codegen comment: cast `(s8)` removed |
| `func_8010F0A4` | `arg0` → `obj` | Proposal only; existing gated device has a plain matching alternative: local `flags`: u16 -> u32; existing gated device has a plain matching alternative: local `h`: u16 -> u32; existing gated device has a plain matching alternative: cast `(u8)` removed; existing gated device has a plain matching alternative: cast `(u16)` removed; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8010F0D8` | `arg0` → `obj`, `temp_v0` → `countdown` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010F284` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010F5C8` | `arg0` → `obj`, `temp_v0` → `hit_result` | Proposal only; existing gated device has a plain matching alternative: local `hit_result`: s8 -> s32; existing required device lacks its own codegen comment: cast `(s8)` removed |
| `func_8010F6CC` | `arg0` → `obj` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8010F744` | `arg0` → `obj` | Proposal only; existing required device lacks its own codegen comment: local `vx`: s16 -> s32; existing required device lacks its own codegen comment: local `vz`: s16 -> s32; existing required device lacks its own codegen comment: local `d`: s16 -> s32; existing required device lacks its own codegen comment: local `a`: s16 -> s32; existing required device lacks its own codegen comment: local `b`: s16 -> s32; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8010FADC` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010FC90` | `arg0` → `obj` | Proposal only; existing required device lacks its own codegen comment: cast `(u16)` removed |
| `func_8010FDE0` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010FFD8` | `arg0` → `hdr` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801101F4` | `arg0` → `obj` | Proposal only; existing required device lacks its own codegen comment: local `tm`: u16 -> u32; existing required device lacks its own codegen comment: local `tm`: u16 -> s32; existing gated device has a plain matching alternative: local `fl`: u8 -> u32; existing gated device has a plain matching alternative: local `st`: u8 -> u32; existing gated device has a plain matching alternative: local `ht`: s16 -> s32; existing gated device has a plain matching alternative: cast `(u16)` removed; existing required device lacks its own codegen comment: reread `obj->f56` x2 cached in a new local of the field's own type; formlint could not validate existing device: reread `obj->f180` x3 cached in a new local of the field's own type |
| `func_8011059C` | `arg0` → `obj` | Proposal only; existing required device lacks its own codegen comment: local `t`: s16 -> s32; existing gated device has a plain matching alternative: local `st`: u8 -> u32; existing gated device has a plain matching alternative: local `flags`: u8 -> u32 |
| `func_8011072C` | `arg0` → `obj`, `temp_v1` → `heading` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80110778` | `arg0` → `obj` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_80110C64` | `arg0` → `obj`, `temp_v0` → `choice` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80110CF4` | `arg0` → `obj`, `temp_v1` → `random_value` | Proposal only; existing gated device has a plain matching alternative: local `random_value`: u16 -> u32 |
| `func_80110D8C` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80110F54` | `arg0` → `obj` | Proposal only; existing gated device has a plain matching alternative: local `idx`: u8 -> u32 |
| `func_801110B4` | `arg0` → `obj`, `arg1` → `value` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011146C` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801115A0` | `arg0` → `obj`, `arg1` → `unused_scene`, `arg2` → `cursors` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80111658` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursors` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80111BF0` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80111C18` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80111C40` | `arg0` → `obj`, `arg1` → `text` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80111D88` | `arg0` → `obj` | Proposal only; existing required device lacks its own codegen comment: reread `obj->f0C` x3 cached in a new local of the field's own type |
| `func_80111E44` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80111F40` | `arg0` → `track_pair`, `arg1` → `index` | Proposal only; inherited D15 carry across an unrelated store; naming-only scope forbids a body repair |
| `func_80111F60` | `arg0` → `track_pair`, `arg1` → `index` | Proposal only; inherited D15 carry across an unrelated store; naming-only scope forbids a body repair |
| `func_80111F80` | `arg0` → `obj`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801120E4` | `arg0` → `obj`, `temp_v1` → `height_fixed` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_80112134` | `arg0` → `obj`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801121AC` | `arg0` → `obj`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112284` | `arg0` → `obj`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801123AC` | `arg0` → `obj`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112420` | `arg0` → `obj`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112494` | `arg0` → `obj`, `arg1` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801124D0` | `arg0` → `obj`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011259C` | `arg0` → `obj`, `temp_s1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011277C` | `arg0` → `obj`, `arg1` → `unused_scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112818` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112854` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112954` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112AA0` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_80112C98` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112D7C` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112DF0` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112F48` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801130A8` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801130D0` | `arg0` → `obj`, `arg1` → `cursor` | Proposal only; existing gated device has a plain matching alternative: local `c`: s8 -> s32 |
| `func_8011318C` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801131DC` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursors` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80110E20` | `temp_v0` → `turn_delta` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed; existing gated device has a plain matching alternative: cast `(u8)` removed |

### boss_and_shots.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_8011C870` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: cast `(u16)` removed; existing required device lacks its own codegen comment: mask `& 0xFF` removed; existing required device lacks its own codegen comment: reread `record->f0B` x3 cached in a new local of the field's own type |
| `func_8011CAB4` | `arg0` → `record`, `temp_v0` → `spawned`, `temp_v1` → `state` | Proposal only; existing gated device has a plain matching alternative: local `state`: u8 -> u32; existing required device lacks its own codegen comment: reread `record->f0B` x2 cached in a new local of the field's own type |
| `func_8011CE4C` | `arg0` → `record`, `sp10` → `target_pos` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011D240` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011DA38` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: local `y`: s16 -> s32; existing gated device has a plain matching alternative: local `st`: u8 -> u32; existing required device lacks its own codegen comment: local `a4`: u8 -> u32; existing required device lacks its own codegen comment: local `a4`: u8 -> s32 |
| `func_8011DCD8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011DE9C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011E9D0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011EAC0` | `arg0` → `pos` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011EAFC` | `arg0` → `record`, `arg1` → `color_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011ED6C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F150` | `arg0` → `record`, `arg1` → `height_step`, `temp_v0` → `next_height`, `var_a2` → `clamped` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F1AC` | `arg0` → `record`, `arg1` → `height_step`, `temp_v0` → `next_height`, `var_a2` → `clamped` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F3E0` | `arg0` → `record`, `temp_a1` → `forward_speed` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F4DC` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F578` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F73C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F9A4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011FA10` | `arg0` → `record`, `arg1` → `effect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011FA50` | `arg0` → `record`, `arg1` → `effect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011FABC` | `arg0` → `record`, `temp_v1` → `position_x`, `temp_a0` → `position_y`, `temp_a1` → `position_z` | Proposal only; existing gated device has a plain matching alternative: local `position_y`: u16 -> u32; existing gated device has a plain matching alternative: local `position_z`: u16 -> u32; existing gated device has a plain matching alternative: local `position_x`: u16 -> u32 |
| `func_8011FB90` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: local `left`: s8 -> s32 |
| `func_8011FC74` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011FCE0` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `x`: u16 -> u32; existing gated device has a plain matching alternative: cast `(u16)` removed |
| `func_8011FFAC` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80120658` | `arg0` → `record_bytes` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012067C` | `arg0` → `record_bytes` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80120D40` | `arg0` → `record`, `temp_v1` → `hit_flags`, `temp_s1` → `sub` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80120E70` | `arg0` → `record`, `sp10` → `rotation_words`, `temp_s1` → `matrix`, `temp_v0` → `fixed_x`, `temp_v1` → `fixed_y`, `temp_a0` → `fixed_z`, `temp_a1` → `fixed_w`, `temp_e6` → `scale` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80121028` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801210B8` | `arg0` → `record`, `temp_v0` → `speed` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80121164` | `arg0` → `record` | Proposal only; formlint could not validate existing device: reread `mat->t` x3 cached in a new local of the field's own type |
| `func_80121710` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801218D0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122000` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122064` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801220D0` | `arg0` → `record`, `temp_v0` → `position_x`, `temp_v1` → `position_y`, `temp_a0` → `position_z` | Proposal only; existing gated device has a plain matching alternative: local `position_z`: u16 -> u32; existing gated device has a plain matching alternative: local `position_x`: u16 -> u32; existing gated device has a plain matching alternative: local `position_y`: u16 -> u32; existing gated device has a plain matching alternative: cast `(u16)` removed |
| `func_8012222C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122448` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801226A8` | `arg0` → `record_bytes` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801226BC` | `arg0` → `record_bytes` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801226D0` | `arg0` → `record_bytes` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122BC8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122C5C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122CC8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122D44` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `v`: u8 -> u32 |
| `func_80122DA4` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_80122DEC` | `arg0` → `fade` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122FA0` | `arg0` → `fade` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80123154` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801236A4` | `arg0` → `part` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80123A64` | `arg0` → `part` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F208` | `temp_v0` → `effect` | Proposal only; existing gated device has a plain matching alternative: cast `(u16)` removed |

### foe_combat.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80117BCC` | `arg0` → `record_bytes`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117C8C` | `arg0` → `record`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117D98` | `arg0` → `record`, `arg1` → `owner` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_80117E8C` | `arg0` → `record`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117F2C` | `arg0` → `record`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011801C` | `arg0` → `record`, `arg1` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011803C` | `arg0` → `record_bytes`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80118138` | `arg0` → `record`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80118234` | `arg0` → `record`, `arg1` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801182DC` | `arg0` → `record`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801183A4` | `arg0` → `record`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80118404` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80118638` | `arg0` → `record`, `arg1` → `scene`, `arg2` → `sub`, `p1` → `scene_data`, `p2` → `sub_data` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80119B18` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80119CA0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011A080` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011A488` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: reread `record->f0F` x2 cached in a new local of the field's own type |
| `func_8011A8A8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011B4B4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011BD08` | `arg0` → `record`, `arg1` → `slot_index` | Proposal only; formlint could not validate existing device: reread `slot->eff` x8 cached in a new local of the field's own type |
| `func_8011C5C4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011C620` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801190C4` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801190EC` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80118440` | Unchanged | Other-branch function: solsw136. |

### near_actor_modes.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80107D68` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: reread `record->pos.y` x2 cached in a new local of the field's own type |
| `func_8010808C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80108620` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `temp`: u16 -> u32 |
| `func_80108958` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `b`: u8 -> u32; existing required device lacks its own codegen comment: reread `s->f04` x2 cached in a new local of the field's own type |
| `func_80108C24` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `step`: s16 -> s32; existing gated device has a plain matching alternative: local `f`: u16 -> u32; existing gated device has a plain matching alternative: reread `record->pos.y` x3 cached in a new local of the field's own type; existing gated device has a plain matching alternative: local `t`: s16 -> s32 |
| `func_80108EC8` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `step`: s16 -> s32; existing gated device has a plain matching alternative: reread `record->pos.y` x3 cached in a new local of the field's own type |
| `func_80109144` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010927C` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `sum`: u16 -> u32; existing gated device has a plain matching alternative: local `id`: s16 -> s32; existing gated device has a plain matching alternative: cast `(u16)` removed; existing required device lacks its own codegen comment: reread `s->f00` x2 cached in a new local of the field's own type |
| `func_80109954` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801099C4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80109A38` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80109AA0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80109AF8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80109B50` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: local `s`: u8 -> u32; existing required device lacks its own codegen comment: local `s`: u8 -> s32; existing required device lacks its own codegen comment: reread `t->fA` x2 cached in a new local of the field's own type |
| `func_80109CB4` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: reread `record->f0F` x2 cached in a new local of the field's own type |
| `func_80109DC0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80109E3C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80109EB8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80109F1C` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: reread `t->fA` x2 cached in a new local of the field's own type |
| `func_8010A004` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: local `delta`: s16 -> s32 |
| `func_8010A0C0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010A164` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010A1E4` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `state`: u8 -> u32; existing gated device has a plain matching alternative: local `e`: u8 -> u32; existing gated device has a plain matching alternative: local `v`: s16 -> s32 |
| `func_8010A384` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010A6B0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010A758` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010A820` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010A87C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010AAA4` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `cur`: s16 -> s32; existing required device lacks its own codegen comment: local `lo2`: s16 -> s32; existing required device lacks its own codegen comment: local `half2`: s16 -> s32; existing gated device has a plain matching alternative: local `cur2`: s16 -> s32; existing gated device has a plain matching alternative: mask `& 0xFF` removed; existing gated device has a plain matching alternative: local `old`: u8 -> u32; existing required device lacks its own codegen comment: cast `(u8)` removed; existing required device lacks its own codegen comment: reread `record->f56` x4 cached in a new local of the field's own type |
| `func_8010AC6C` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: cast `(u8)` removed |
| `func_8010AD14` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010AD78` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010AFC4` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8010B068` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: reread `record->state` x2 cached in a new local of the field's own type |
| `func_8010B4AC` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `r`: u8 -> u32; existing required device lacks its own codegen comment: cast `(s16)` removed; existing required device lacks its own codegen comment: cast `(u8)` removed |
| `func_8010B600` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010B650` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010B6F0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010B850` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8010B8D8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010B990` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010B9E8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010BAF8` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: local `old`: u8 -> u32; existing required device lacks its own codegen comment: local `old`: u8 -> s32; existing required device lacks its own codegen comment: cast `(s16)` removed |
| `func_8010BBE0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010BC60` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010BD00` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: reread `obj->f02` x3 cached in a new local of the field's own type |
| `func_8010BD68` | `arg0` → `kind` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010BE08` | `arg0` → `kind` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010BE18` | `arg0` → `kind` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010BE58` | `arg0` → `record`, `arg1` → `mode` | Proposal only; existing required device lacks its own codegen comment: reread `record->f02` x3 cached in a new local of the field's own type |
| `func_8010C254` | `arg0` → `record`, `arg1` → `sub`, `var_a1` → `next_value` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010C2B0` | `arg0` → `record`, `temp_a1` → `animation` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010C3CC` | `arg0` → `record`, `arg1` → `sub` | Applied; typed record, value flow and calls in this body establish these local roles. |

### actor_chaser.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80113460` | `arg2` → `cursor`, `arg2_` → `cursor_data`, `arg0` → `record`, `arg1` → `scene` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80113E04` | `arg2` → `cursor`, `arg2_` → `cursor_data`, `arg0` → `record`, `arg1` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80113EE8` | `arg2` → `cursor`, `arg2_` → `cursor_data`, `arg0` → `record`, `arg1` → `scene` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80114478` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801144A0` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801144C8` | `arg0` → `record`, `arg1` → `cursor` | Proposal only; existing required device lacks its own codegen comment: local `idx`: s8 -> s32; existing required device lacks its own codegen comment: local `idx2`: s8 -> s32; existing required device lacks its own codegen comment: reread `cursor->f04` x3 cached in a new local of the field's own type; existing required device lacks its own codegen comment: reread `cursor->f08` x3 cached in a new local of the field's own type |
| `func_80114610` | `arg0` → `unused`, `arg1` → `cursor_data` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80114B20` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80114B48` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80114B70` | `arg0` → `record`, `arg1` → `cursor` | Proposal only; existing gated device has a plain matching alternative: local `next`: s8 -> s32; existing gated device has a plain matching alternative: local `b`: u8 -> u32; existing gated device has a plain matching alternative: local `next2`: s8 -> s32; existing gated device has a plain matching alternative: local `b2`: u8 -> u32; existing gated device has a plain matching alternative: cast `(s8)` removed |
| `func_80114DD8` | `arg2` → `cursor`, `arg0` → `record`, `arg1` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80114E90` | `arg2` → `cursor`, `arg2_` → `cursor_data`, `arg0` → `record`, `arg1_` → `scene_data`, `arg1` → `scene` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801157D8` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80115800` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80115828` | `arg0` → `record`, `arg1` → `cursor` | Proposal only; existing required device lacks its own codegen comment: local `idx`: s8 -> s32; existing required device lacks its own codegen comment: local `idx2`: s8 -> s32; existing required device lacks its own codegen comment: reread `cursor->f04` x3 cached in a new local of the field's own type; existing required device lacks its own codegen comment: reread `cursor->f08` x3 cached in a new local of the field's own type |
| `func_80115A90` | `arg2` → `cursor`, `arg0` → `record`, `arg1` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80115B48` | `arg2` → `cursor`, `arg2_` → `cursor_data`, `arg0` → `record`, `arg1_` → `scene_data`, `arg1` → `scene` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801165AC` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801165D4` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801165FC` | `arg0` → `record`, `arg1` → `cursor` | Proposal only; existing required device lacks its own codegen comment: local `idx`: s8 -> s32; existing required device lacks its own codegen comment: local `idx2`: s8 -> s32; existing required device lacks its own codegen comment: reread `cursor->f04` x3 cached in a new local of the field's own type; existing required device lacks its own codegen comment: reread `cursor->f08` x3 cached in a new local of the field's own type |
| `func_80116780` | `arg0` → `record`, `temp_v0` → `initial_health` | Proposal only; existing gated device has a plain matching alternative: local `initial_health`: s16 -> s32; formlint could not validate existing device: reread `record->f4E0` x2 cached in a new local of the field's own type |
| `func_80116B78` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_80116D08` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80116DD0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80116E10` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80116E50` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801170E0` | `arg0` → `record`, `temp_v0` → `animation_frame`, `var_a0` → `play_sound` | Proposal only; existing gated device has a plain matching alternative: local `animation_frame`: u8 -> u32; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_801171E8` | `arg0` → `record`, `temp_v0` → `spawned` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801172D8` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed; existing gated device has a plain matching alternative: cast `(u8)` removed; existing required device lacks its own codegen comment: reread `record->fA4` x3 cached in a new local of the field's own type |
| `func_801173B0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801173F0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117430` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801176B0` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_801176FC` | `arg0` → `record`, `arg1` → `animation` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_80117758` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801177AC` | `arg0` → `record_bytes` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801177CC` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117820` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117910` | `arg0` → `record`, `arg1` → `script_index` | Proposal only; existing D15 table value carried across an unrelated store |
| `func_80117930` | `arg0` → `record`, `arg1` → `script_index` | Proposal only; existing D15 table value carried across an unrelated store |
| `func_80117950` | `arg0` → `record`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117AB4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117B58` | `arg0` → `record`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801146D8` | Unchanged | Other-branch function: solsw125. |
| `func_80114CB8` | Unchanged | Other-branch function: solsw125. |
| `func_80115970` | Unchanged | Other-branch function: solsw125. |
| `func_801169B0` | Unchanged | Other-branch function: solsw125. |
| `func_80116EBC` | Unchanged | Other-branch function: solsw125. |

### effects.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80127AE4` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80127EA4` | `arg0` → `record`, `temp_v0` → `visibility`, `var_v0` → `flags` | Proposal only; existing gated device has a plain matching alternative: local `visibility`: u8 -> u32; existing gated device has a plain matching alternative: local `flags`: u8 -> u32; existing required device lacks its own codegen comment: reread `record->f00` x2 cached in a new local of the field's own type |
| `func_80127EE8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80127F00` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80127F3C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012800C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012806C` | `arg0` → `record`, `temp_v0` → `spawned`, `temp_v1` → `rotation_z` | Proposal only; existing gated device has a plain matching alternative: local `rotation_z`: u16 -> u32; existing gated device has a plain matching alternative: cast `(s16)` removed; existing gated device has a plain matching alternative: cast `(u16)` removed |
| `func_801280DC` | `arg0` → `record`, `temp_v0` → `spawned`, `temp_v1` → `rotation_z` | Proposal only; existing gated device has a plain matching alternative: local `rotation_z`: u16 -> u32; existing gated device has a plain matching alternative: cast `(u16)` removed |
| `func_8012814C` | `arg0` → `record`, `sp10` → `rotation`, `sp18` → `scale`, `temp_s0` → `matrix` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801281F8` | `arg0` → `record`, `sp10` → `scale` | Proposal only; existing gated device has a plain matching alternative: reread `record->f0C` x2 cached in a new local of the field's own type; existing gated device has a plain matching alternative: cast `(u8)` removed; existing required device lacks its own codegen comment: reread `record->f0D` x2 cached in a new local of the field's own type; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8012838C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801283CC` | `arg0` → `record`, `arg1` → `unused`, `temp_v1` → `frame` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed; existing gated device has a plain matching alternative: cast `(s8)` removed |
| `func_80128420` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801284E0` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: reread `h->f3` x2 cached in a new local of the field's own type |
| `func_80128770` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801287D4` | `temp` → `ramp_progress`, `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012890C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80128D9C` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_80128E1C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012941C` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80129544` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801295FC` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: reread `record->f1C` x2 cached in a new local of the field's own type; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_80129648` | `arg0` → `record`, `temp_v0` → `countdown` | Proposal only; existing gated device has a plain matching alternative: local `countdown`: u16 -> u32 |
| `func_80129670` | `arg0` → `fx`, `temp_v0` → `step` | Proposal only; existing required device lacks its own codegen comment: local `step`: s16 -> s32; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8012984C` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80129A60` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80129B7C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80129D64` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80129E68` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012A730` | `arg0` → `fx` | Proposal only; existing required device lacks its own codegen comment: reread `fx->f0D` x4 cached in a new local of the field's own type |
| `func_8012A824` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012A964` | `arg0` → `record_bytes` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012A984` | `arg0` → `fx` | Proposal only; formlint could not validate existing device: reread `sp->p` x4 cached in a new local of the field's own type; formlint could not validate existing device: reread `sp->d` x4 cached in a new local of the field's own type |
| `func_8012AE60` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012B284` | `arg0` → `record`, `temp_v1` → `kind` | Proposal only; existing required device lacks its own codegen comment: local `kind`: u8 -> u32; existing gated device has a plain matching alternative: local `kind`: u8 -> s32 |
| `func_8012B320` | `arg0` → `pos`, `arg1` → `f24_start`, `arg2` → `f24_step`, `arg3` → `warmup_steps`, `arg4` → `vertical_step`, `arg5` → `flag_20`, `arg6` → `f18_init` | Applied; typed record, value flow and calls in this body establish these local roles. (m7-names20 r2: neutral names; the code shows only that f0E seeds f24, f0F is added to f24 each step and the u8 is stored in f18) |
| `func_8012B440` | `arg0` → `x`, `arg1` → `y`, `arg2` → `texture_index`, `arg3` → `x_step`, `arg4` → `y_speed`, `arg5` → `y_acceleration` | Proposal only; existing required device lacks its own codegen comment: cast `(s16)` removed |
| `Stg_anim_start` | `arg0` → `record`, `temp_v0` → `entry_address`, `temp_v1` → `duration`, `temp_a0` → `image_high`, `temp_v0_b` → `image_low` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012B5D4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `Stg_anim_palette_step` | `arg0` → `record`, `sp10` → `unused_frame` | Proposal only; existing unused frame justified by sibling overlays, not a same-overlay sibling; no frame assumptions introduced |

### quad_actors_shutters.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80124060` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80124618` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80124AB4` | `arg0` → `record`, `temp_s1` → `sub` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80124B18` | `arg0` → `record`, `arg1` → `unused`, `arg2` → `sub_data` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80124BA8` | `arg0` → `fx`, `arg1` → `partner_data`, `arg2` → `sub_data` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80125240` | `arg0` → `fx`, `arg1` → `partner`, `arg2` → `sub` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012533C` | `arg0` → `fx`, `arg1` → `partner`, `arg2` → `sub` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80125438` | `arg0` → `record`, `arg1` → `sub`, `sp10` → `scale`, `temp_s0` → `matrix` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801255CC` | `arg0` → `record`, `temp_v0` → `spawned` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80125B34` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80125B50` | `arg0` → `record` | Proposal only; existing unused frame local justified by other overlays; same-overlay sibling frame not attested |
| `func_80125DB4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126224` | `arg0` → `record`, `temp_s1` → `sub` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126288` | `arg0` → `record`, `arg1` → `unused_scene`, `arg2` → `unused_sub` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_801262EC` | `arg0` → `fx`, `arg1` → `scene_data`, `arg2` → `sub_data` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801264AC` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126514` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126780` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126830` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126890` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801268D8` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126914` | `arg0` → `fx`, `temp_a0` → `phase_byte`, `temp_v1` → `phase`, `temp_v0` → `countdown` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126AF0` | `arg0` → `fx`, `temp_a0` → `phase_byte`, `temp_v1` → `phase`, `temp_v0` → `countdown` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126CCC` | `arg0` → `fx`, `temp_a0` → `phase_byte`, `temp_v1` → `phase`, `temp_v0` → `countdown` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126EA8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801270D4` | `arg0` → `fx`, `temp_v1` → `phase`, `temp_v0` → `countdown` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801272A4` | `arg0` → `record`, `temp_v1` → `owner`, `var_v0` → `flags` | Proposal only; existing gated device has a plain matching alternative: local `flags`: u8 -> u32; existing required device lacks its own codegen comment: reread `record->f00` x2 cached in a new local of the field's own type |
| `func_801273A0` | `arg0` → `record`, `sp10` → `scale` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012742C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012748C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012751C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801277C4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80127814` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80127850` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012788C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801278C0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801279E8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80127A68` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80127AA8` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126328` | `arg1` → `scene_data`, `arg2` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801263A8` | `arg1` → `scene_data`, `arg2` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |

### title_sequence.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80104238` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801042B0` | `arg0` → `record`, `temp_v1_2` → `effect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80104378` | `arg0` → `record`, `temp_s0` → `child_motion` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80104630` | `arg0` → `record`, `temp_s0` → `child_motion` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80104740` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801047D0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801048F8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80104A80` | `arg0` → `record`, `temp_s0` → `child_motion`, `sp18` → `tile_pos`, `temp_v1` → `left_tile`, `temp_v1_2` → `right_tile` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80104BAC` | `arg0` → `controller` | Applied; typed record, value flow and calls in this body establish these local roles. |

### terminal_messages.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_8012B97C` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012BB54` | `arg0` → `fx`, `sp10` → `rect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012BBEC` | `arg0` → `fx`, `sp10` → `rect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012BD4C` | `arg0` → `fx`, `sp10` → `rect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012BEC4` | `arg0` → `fx`, `sp10` → `rect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012C03C` | `arg0` → `fx`, `sp10` → `rect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012C1B4` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012C228` | `arg0` → `record`, `temp_v1` → `phase`, `var_s1` → `finished` | Proposal only; existing gated device has a plain matching alternative: local `phase`: u8 -> u32; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8012C2EC` | `arg0` → `object` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012B97C` | New short human comment | Body conditions, stores and calls only; all existing comments preserved. |
| `func_8012BBEC` | New short human comment | Body conditions, stores and calls only; all existing comments preserved. |
| `func_8012BD4C` | New short human comment | Body conditions, stores and calls only; all existing comments preserved. |
| `func_8012BEC4` | New short human comment | Body conditions, stores and calls only; all existing comments preserved. |
| `func_8012C03C` | New short human comment | Body conditions, stores and calls only; all existing comments preserved. |

### foe_part_pose.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80123C00` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |

### text.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_801014A4` | `arg0` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80103448` | `arg0` → `controller` | Applied; typed record, value flow and calls in this body establish these local roles. |

### finale_scene.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80106278` | New short human comment | Body conditions, stores and calls only; all existing comments preserved. |
| `func_80106F38` | New short human comment | Body conditions, stores and calls only; all existing comments preserved. |

## m7-names38 r1

Naming pass on st1a, lane6 from `47bd4b967`, with no master merge. farmhits, lane3, lane4, decomp and swfix do not
touch st1a, so no function was skipped for another lane.

- **Comments:** every MATCHING and FUNCTIONAL function already had a human comment, so step 1 added none.
- **Names:** none given. No function, global or field role in st1a was certain enough beyond what master already names.
- **Parameters (358 renames in 10 files, largest first):** `ground_actors.c`, `boss_and_shots.c`, `foe_combat.c`,
  `near_actor_modes.c`, `actor_chaser.c`, `effects.c`, `quad_actors_shutters.c`, `title_sequence.c`, `terminal_messages.c`,
  `foe_part_pose.c`.
  - A `StgRec *` first parameter `arg0` -> `rec` (260), a `StgFx *` one -> `fx` (18).
  - Scene handlers: the dispatchers pass the scene record (`+0x4E0`, the `+0x48` group, or `Scene_work`) and a block
    pointer, so `arg1` -> `scene`, `arg2` -> `block`. When the parameter is `void *` and cast into a local, the
    parameter is `scene_h` / `block_h` and the local `scene` / `block`.
  - A few role-certain others: `sub`, `idx`, `init`, `pair`.
- **Left:** `temp_`/`var_`/`sp` locals in many functions (time box). `text.c` and `finale_scene.c` had no
  role-certain parameter names. In the `D_8013323C` handlers `func_80124BE4` .. `func_80125144` the parameter named
  `partner_h` / `partner` holds the `Scene_work` pointer; it was already readable and was left as it is.
- **Lints:** extentlint, formlint (all 264 functions in the range, local names masked), xdeclcheck, tablecheck and
  devicelint results are unchanged from BASE; no rename was reverted.
- **Code identity:** with comments stripped, the tokens of every file match BASE once each function's listed
  parameter swaps are mapped back, with no name capture. `make check` is byte-identical.

## m7-names51 r1

lane6 from `41a03dcfa` (no master merge). A naming pass on st1a, then st0e: readable locals and parameters for functions
that already had a human comment (no function in scope lacked one), with comment wording updated to the new names where it
named the old ones. Every change is a comment or a renamed local or parameter; the comment-stripped token streams of BASE and
the tip differ only by these identifier swaps (checked per file), and `make check` is byte-identical. Skipped:
`st1a/near_actor_modes.c`, `st1a/ground_actors.c`, `st0e/ruins_actors.c` (decomp lane) and `func_8010E2D4` (248 B frame family).

### st1a

| Function | Comment | Local/parameter substitutions |
| --- | --- | --- |
| `func_801144C8` (`actor_chaser.c`) | kept | `arg0` → `obj`; `arg1` → `sc` |
| `func_80114B70` (`actor_chaser.c`) | kept | `arg1` → `cur` |
| `func_80115828` (`actor_chaser.c`) | kept | `arg0` → `obj`; `arg1` → `sc` |
| `func_801165FC` (`actor_chaser.c`) | kept | `arg1` → `sc` |
| `func_80116780` (`actor_chaser.c`) | kept | `temp_v0` → `f6E_init` |
| `func_801170E0` (`actor_chaser.c`) | kept | `var_a0` → `is_match`; `temp_v0` → `kind` |
| `func_801176FC` (`actor_chaser.c`) | kept | `arg1` → `anim_id` |
| `func_80117910` (`actor_chaser.c`) | kept | `arg1` → `index` |
| `func_80117930` (`actor_chaser.c`) | kept | `arg0` → `record`; `arg1` → `index` |
| `func_80117D98` (`foe_combat.c`) | kept | `arg1` → `other` |
| `func_8011BD08` (`foe_combat.c`) | kept | `arg1` → `index` |
| `func_8011CAB4` (`boss_and_shots.c`) | kept | `temp_v0` → `obj`; `temp_v1` → `st` |
| `func_8011F208` (`boss_and_shots.c`) | kept | `temp_v0` → `obj` |
| `func_8011FABC` (`boss_and_shots.c`) | kept | `temp_a0` → `y`; `temp_a1` → `z`; `temp_v1` → `x` |
| `func_801220D0` (`boss_and_shots.c`) | kept | `temp_a0` → `z`; `temp_v0` → `x`; `temp_v1` → `y` |
| `func_801272A4` (`quad_actors_shutters.c`) | kept | `arg0` → `rec`; `var_v0` → `f00_val`; `temp_v1` → `src` |
| `func_80127EA4` (`effects.c`) | kept | `arg0` → `rec`; `temp_v0` → `f0E_val`; `var_v0` → `f00_val` |
| `func_8012806C` (`effects.c`) | kept | `temp_v0` → `new_rec`; `temp_v1` → `z` |
| `func_801280DC` (`effects.c`) | kept | `temp_v0` → `new_rec`; `temp_v1` → `z` |
| `func_801281F8` (`effects.c`) | kept | `arg0` → `rec`; `sp10` → `scale` |
| `func_801283CC` (`effects.c`) | kept | `temp_v1` → `timer` |
| `func_80129648` (`effects.c`) | kept | `temp_v0` → `left` |
| `func_80129670` (`effects.c`) | kept | `arg0` → `fx`; `temp_v0` → `step` |
| `func_8012A730` (`effects.c`) | kept | `arg0` → `fx` |
| `func_8012A984` (`effects.c`) | kept | `arg0` → `fx` |
| `func_8012B284` (`effects.c`) | kept | `arg0` → `rec`; `temp_v1` → `kind` |
| `func_8012B440` (`effects.c`) | kept | `arg0` → `pos_x`; `arg1` → `pos_y`; `arg2` → `f0C_init`; `arg3` → `vertical_step`; `arg4` → `f2C_init`; `arg5` → `f30_init` |
| `Stg_anim_palette_step` (`effects.c`) | kept | `sp10` → `unused_frame` |
| `func_8012C228` (`terminal_messages.c`) | kept | `var_s1` → `result`; `temp_v1` → `cur_state` |

### st0e

| Function | Comment | Local/parameter substitutions |
| --- | --- | --- |
| `func_80100870` (`text.c`) | kept | `temp_v1` → `step` |
| `func_80100AB8` (`text.c`) | kept | `arg0` → `unused` (master's name kept on the master merge; this pass had `rec`) |
| `func_80100B38` (`text.c`) | kept (stale `arg0` → `h`) | none (the parameter was already `h`) |
| `func_80100D88` (`text.c`) | kept | `temp_s1` → `sub` (master's name kept on the master merge; this pass had `tab`) |
| `func_80100E00` (`text.c`) | kept (names updated) | `temp_s1` → `tab` |
| `func_80101090` (`text.c`) | kept (names updated) | `arg0` → `owner` (master's name kept on the master merge; this pass had `rec_addr`); `arg1` → `tab`; `arg2` → `idx` (master's name kept on the master merge; this pass had `index`) |
| `func_801010D8` (`text.c`) | kept (names updated) | `arg0` → `obj` (master's name kept on the master merge; this pass had `rec`); `arg1` → `blk` (master's name kept on the master merge; this pass had `pair`) |
| `func_80101224` (`text.c`) | kept (names updated) | `arg0` → `rec`; `temp_v0` → `w1C` (master's name kept on the master merge; this pass had `f1C_val`); `temp_v1` → `w20` (master's name kept on the master merge; this pass had `f20_val`); `temp_a0` → `w24` (master's name kept on the master merge; this pass had `f24_val`); `temp_a1` → `w28` (master's name kept on the master merge; this pass had `f28_val`) |
| `func_801012F0` (`text.c`) | kept | `sp18` → `tmp` |
| `func_80109C8C` (`switches_and_objects.c`) | kept | `temp_s0` → `mtx` (master's name kept on the master merge; this pass had `m`) |
| `func_80109D74` (`switches_and_objects.c`) | kept | `arg0` → `fx` |
| `func_8010B1A0` (`switches_and_objects.c`) | kept | `arg0` → `unused` (master's name kept on the master merge; this pass had `fx`) |
| `func_8010B1A8` (`switches_and_objects.c`) | kept | `arg0` → `rec` |
| `func_8010B468` (`switches_and_objects.c`) | kept | `temp_v0` → `val` (master's name kept on the master merge; this pass had `f34_val`) |
| `func_8010B49C` (`switches_and_objects.c`) | kept | `arg0` → `unused` (master's name kept on the master merge; this pass had `rec`) |
| `func_8010B4C4` (`switches_and_objects.c`) | kept | `arg0` → `unused` (master's name kept on the master merge; this pass had `fx`) |
| `func_8010B554` (`switches_and_objects.c`) | kept | `arg0` → `obj` |
| `func_8010B6C8` (`switches_and_objects.c`) | kept | `arg0` → `unused` (master's name kept on the master merge; this pass had `rec`) |
| `func_8010BC64` (`switches_and_objects.c`) | kept | `arg0` → `fx` |
| `func_8010BE04` (`switches_and_objects.c`) | kept | `arg0` → `p` (master's name kept on the master merge; this pass had `obj`) |
| `func_8010BF78` (`switches_and_objects.c`) | kept | `arg0` → `rec` |
| `func_8010C1C0` (`switches_and_objects.c`) | kept | `sp10` → `rot` |
| `func_8010C6B4` (`switches_and_objects.c`) | kept (names updated) | `var_s1` → `n` (master's name kept on the master merge; this pass had `set_count`); `var_s6` → `table` (master's name kept on the master merge; this pass had `table_val`); `var_a0` → `first` (master's name kept on the master merge; this pass had `gate_flag`); `var_s2` → `set1` (master's name kept on the master merge; this pass had `set_flag1`); `var_s3` → `set2` (master's name kept on the master merge; this pass had `set_flag2`); `temp_s4` → `flagno` (master's name kept on the master merge; this pass had `flag_nums`); `var_s5` → `set3` (master's name kept on the master merge; this pass had `set_flag3`); `var_a0_2` → `last` (master's name kept on the master merge; this pass had `last_flag`) |
| `func_8010CC24` (`switches_and_objects.c`) | kept | `arg1` → `table` |
| `func_8010D7EC` (`switches_and_objects.c`) | kept (names updated) | `arg0` → `rec`; `temp_v1` → `zw` (master's name kept on the master merge; this pass had `z_word`); `temp_v0` → `out` |
| `func_8010D8E4` (`switches_and_objects.c`) | kept | `temp_v0` → `sum_2a` |
| `func_8010E880` (`switches_and_objects.c`) | kept | `arg0` → `p` (master's name kept on the master merge; this pass had `bytes`) |
| `func_8010EA14` (`switches_and_objects.c`) | kept | `temp_s1` → `st` (master's name kept on the master merge; this pass had `cur_state`) |
| `func_8010EB78` (`switches_and_objects.c`) | kept | `temp_s1` → `st` (master's name kept on the master merge; this pass had `cur_state`) |
| `func_8010ECB0` (`switches_and_objects.c`) | kept (names updated) | `arg0` → `obj`; `arg1` → `ent` (master's name kept on the master merge; this pass had `entry`) |

Master merge (m7-lane6merge1 r1): master named most of these st0e locals in its own naming pass at the same time. Where both
sides named the same local, master's name was kept and the row above says so; this pass's names survive only for `tab`
(`func_80100E00`) and `sum_2a` (`func_8010D8E4`), and its updated comments for `func_80100B38`, `func_80100E00` and `func_8010D7EC`.

### Names

None given: no function, global or field in these files had a role certain enough for an honest name in this pass.

## m7-retry23d r1

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `src/ovl/st1a/actor_chaser.c` | `func_80117910`, `func_80117930` (new), `func_80117AB4`, `func_80114DD8`, `func_80115A90` (shortened); `func_80113E04`, `func_80114A7C` (unchanged) (all now MATCHING) | `func_80117910` (`rec` to `owner`, `index` to `script`), `func_80117930` (`record` to `owner`, `index` to `script`) | none: the owner's object kind is not known, and the callers sit in another lane's file (`foe_combat.c`) |
| `src/ovl/st1a/near_actor_modes.c` | `func_8010C3CC` (shortened); `func_8010C1C8`, `Stg_near_actor_init` (unchanged) (all now MATCHING) | none (`rec`, `record`, `sub`, `actor`) | none: the object kinds are not known |
| `src/ovl/st17/spark_groups.c` | `func_80102B28` (shortened; now MATCHING) | `func_80102B28` (`sc` to `scene`, `a` to `anim`) | none: the object kind is not known |

## m7-retry26d r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_8010C36C` | `st17/point_actors_shots.c` | shortened | `m` to `rot_matrix`, `v` to `rotated`, `obj` to `linked` | none (object kind unknown); view `St17SceneLink` (file-local) |
| `func_8010C6DC` | `st17/point_actors_shots.c` | kept | `k` to `level` | none (object kind unknown) |
| `func_8010C994` | `st17/point_actors_shots.c` | shortened | `h` to `block` | none (object kind unknown) |
| `func_801115A0` | `st1a/ground_actors.c` | shortened | none | none (object kind unknown) |
| `func_80112DF0` | `st1a/ground_actors.c` | shortened | none | none (object kind unknown) |
| `func_80111F40` | `st1a/ground_actors.c` | rewritten (sibling `func_80117910`'s) | `rec` to `owner`, `arg1` to `script` | none (siblings unnamed) |
| `func_80111F60` | `st1a/ground_actors.c` | rewritten (sibling `func_80117930`'s) | `rec` to `owner`, `arg1` to `script` | none (siblings unnamed) |

## m7-retry27a r1

No new function names: the object kinds are not identified.

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_8011C620` | `st1a/foe_combat.c` | shortened to 4 lines | `s` to `sub` | the file-local view `St1aRecTail` (fields `sub`, `flags`, `row`) |
| `func_8011F3E0` | `st1a/boss_and_shots.c` | shortened to 3 lines | `h` to `header` | none |

## m7-rul111g r1 st1a

`func_80101AC0` keeps its address name because the owning stage object is unidentified.
The existing behavior comment stays, with one sentence explaining the retained name.
`rec`, `effect`, and `linked_record` already name their roles; no body, global, or field rename is needed.

## m7-remb3 r1

Separate naming passes retain offset function names where object roles remain unknown.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_801131DC` | `st1a/ground_actors` | short summary added; prior long comment kept | `r1` to `scene_record`, `v` to `scene_event` | offset name kept; unknown object and scene events |
| `Stg_reset_linked_records` (was `func_80100D84`) | `st1e/ending_scene` | prior FUNCTIONAL proposal replaced by three-line summary | existing `rec`, `child`, `child_address`, `translation` and x/y/z kept | adopts existing proposed function name; actor roles remain unknown |

## m7-formfix1 r1

Applied the local and parameter names deferred by m7-names54 r1 after clearing its form findings.

### st0e

| Overlay | Function | Identifiers |
|---|---|---|
| st0e | `func_80101BAC` | `temp_v0` → `remaining` |
| st0e | `func_80102064` | `arg0` → `rec`, `temp_v0` → `saved_x`, `temp_v1` → `saved_y_or_colour`, `temp_a1` → `saved_z`, `temp_a2` → `saved_word` |
| st0e | `func_8010254C` | `arg0` → `rec`, `temp_s1` → `colour_bytes`, `temp_s2` → `actor_tail` |

### st1a

| Overlay | Function | Identifiers |
|---|---|---|
| st1a | `func_8010BE58` | `arg1` → `mode` |
| st1a | `func_8010C254` | `arg1` → `words`, `var_a1` → `next_value` |
| st1a | `func_8010C8A0` | `temp_v0` → `countdown`, `temp_v0_2` → `remaining`, `var_a0` → `next_mode` |
| st1a | `func_8010D5B4` | `arg0` → `dst`, `arg1` → `angle`, `arg2` → `pz`, `arg3` → `py`, `arg4` → `px`, `var_a0` → `rot`, `var_s1` → `vx`, `var_s2` → `vz` |
| st1a | `func_8010DC90` | `arg0` → `rec`, `temp_s0` → `actor_pos`, `temp_v0` → `heading_result` |
| st1a | `func_8010E13C` | `var_a1` → `play_sound`, `temp_v0` → `remaining`, `temp_v1` → `anim_frame`, `temp_v2` → `previous_state`, `temp_v3` → `kind_byte` |
| st1a | `func_8010E21C` | `var_a0` → `play_sound`, `var_s1` → `advance_state`, `temp_v0` → `remaining`, `temp_v1` → `anim_frame`, `temp_v2` → `previous_state`, `temp_v3` → `kind_byte`, `temp_s2` → `tail` |
| st1a | `func_8010E390` | `temp_v0` → `remaining` |
| st1a | `func_8010ED2C` | `temp_v0` → `turn_step` |
| st1a | `func_8010EDBC` | `temp_v0` → `turn_step`, `temp_v0_2` → `signed_step`, `temp_v1` → `anim_frame` |
| st1a | `func_8010EE8C` | `temp_v0` → `spawned` |
| st1a | `func_8010EFFC` | `temp_v0` → `step_result` |
| st1a | `func_8010F0D8` | `temp_v0` → `remaining` |
| st1a | `func_8010F5C8` | `temp_v0` → `step_result` |
| st1a | `func_80110CF4` | `temp_v1` → `choice_bits` |
| st1a | `func_801120E4` | `temp_v1` → `fixed_y` |
| st1a | `func_801130D0` → `Stg_text_advance_cursor` | `arg1` → `cursor` |

## m7-ubmisc1 r1
- st1a `func_80103CB8` (MATCHING): locals were already role names (`frame` the scratchpad frame counter, `slot` the owner point
  picked, `effect` the allocated effect, `source_address` the owner f24 read before the allocator call); unchanged, `slot` gets its
  NEEDED comment. The function keeps its `func_` name: the staged transition's owner and stage role are not established.
- st05 `func_8012BD2C`, `func_8012BF74`, `func_8012C6A0` (MATCHING): locals `pick` (the message window's low byte, the cursor into
  the row; was `k`), `entry` (the row entry that becomes f0F, and in func_8012BF74 the signed entry index; were `e` / `idx`) and
  `count` (the entry's count of the D_800C1B94 group; was `n`). New type `St05TrialRec` (the timed-trial kind: `u32 timer` at +0x48).
  The functions keep their `func_` names: the trial (which minigame, what the count measures) is not established.

## m7-mainform2 r1

Lane1's m7-mainname4 r1 identified the camera position and angle setters from the triples consumed by the camera motion worker. The setters at 0x8001E7E4 and 0x8001E810 match with unsigned fixed-point shifts.

Lane1's m7-mainname6 r1 identified the 16-byte quadrant base angle table at 0x800891F0. The linked heading calculation selects a 32-bit base angle from the signs of the X and Z deltas, then adjusts it by the calculated angle. The table's consumer matches after defining its signed fixed-point arithmetic. The heading function name remains a proposal because its st1a caller is under a lane1 claim.

Lane1's m7-mainname4 r1 identified takeoff rows 0x04, 0x0D, 0x0F and 0x11 by the linked handler table and actor flag stores. Row 0x04 requests entry 2, and the other three request entry 0. The distinct handler addresses, including the equal bodies in rows 0x0D and 0x0F, match with a word mask shared by the two visibility-flag stores.

## m7-stgname3 r1
Scope (moved here from `docs/naming.md` by m7-stgname3fix r1, whose rows stay in the names table): the near-actor module's remaining
state handlers (modes 4..8, the waits) and the stage copies of families whose shell or main copies already have names (2026-11-21).
Same-unit copies get one name each, by the state table that holds them.
- The near-actor module's mode 4 and mode 5 (`Stg_near_mode4_run`, `Stg_near_mode5_run`): their state tables hold the three
  "turn to face the player" families that m7-names4 kept as `func_` (two identical copies per overlay); each copy takes the name of the
  table that holds it (`Stg_near_mode4_face_*`, `Stg_near_mode5_face_*`), found per overlay from the table each dispatcher reads.
  Existing comments kept, one purpose line added, the "which object it drives is not read" wording replaced.
- Modes 6, 7 and 8 and the shared waits: each state of `Stg_near_mode6_run` / `_mode7_run` / `_mode8_run` named by its slot in the
  table (`Stg_near_mode6_begin`, `_behind_wait`, `_behind_end`; `Stg_near_mode7_request_post`, `_face_track`, `_play_wait`,
  `_face_end`; `Stg_near_mode8_face_*`), and the 40-byte countdowns by the table slot each copy fills (`Stg_near_mode1_wait`,
  `Stg_near_mode2_wait`, `Stg_wander_wait`, `Stg_idle_anim_wait`). Mode 7's state 0 (`func_8010757C` in st0d and its copies) stays
  `func_`: its functest file clashes with farmhits (reverted, see the r1 report).
- Mixed-scope families: the stage copies take the name their shell copy already carries (`Stg_dispatch_and_queue_contact`,
  `Stg_fill_position_effect_19`, `Stg_update_aimed_shot`, `Stg_shot_fx_spawn`, ...); the main copies are left to their owner.
- Dispatchers (the 60-byte "run the handler at f08" family): only the copies whose table head is named get a name, `<table>_run`
  (`Stg_anim_run`, `Stg_near_actor_run`, `Stg_award_a_run`, ...); the others stay `func_` until their table is read.
- The animation-record module: `Stg_anim_run` (dispatcher), `Stg_anim_update` (slot 1) and `Stg_anim_advance` (its list step), the
  names m7-solsw88/solsw91 proposed for st02 and st1e. st1a's dispatcher and st1a's `Stg_effect_rows_init` / `_step` stay `func_`:
  lane4 rewrites that file's section (branchclash; the effect-rows commit reverted).

## m7-stgsingle2 r1

Named 177 single-copy stage functions covering 42,188 PS1 bytes: st1e 34 (4,876 B),
st1d 8 (1,628 B), st1c 7 (2,152 B), st1b 34 (5,952 B), and st1a 94 (27,580 B).
The sources for each name and the 65 proposals are in the names table.
The stage table and caller evidence distinguish Main Gate actor cues, terminal handlers,
Flutter room effects, and the City Hall and ending events. Left 860 cross-overlay
family entries to lane6. Three Flutter declarations conflicted with lane6 and their
renames were reverted. The next pass starts with 56 remaining census singles in
st1a and rechecks current claims before moving down to st19.

Restored the main quadrant and takeoff comments first. Updated the renamed PC fixture
registrations and the symbol references in route comments and milestone evidence. The
two Main Gate press headers now record inherited card provenance.

## m7-stgapply3 r1

Ruling 23 (live claims only): the reviewed m7-stgpair* proposals for stage families of 2 or 3 copies. **No rename stands: every `docs/naming.md` row stays `(proposed)`.**
The pool after the family guard (relocation-masked hash of each full ELF extent against every function above 16 B; 3 families with more members than the proposal names were left out) was 182 families. 123 of them sit in files of lane1's running m7-stgapply1 r1 claim (21:30). Of the other 59: 1 reaches that claim through a caller edit, 3 conflict in branchclash (st03 `leash_objects.c` with farmhits, st17 `text_80109334.c` with lane4), 4 bring an inherited devicelint or extentlint finding, 15 an inherited formlint finding, and 4 a formlint finding in a caller. The remaining 32 families (82 functions, 12,428 B) were renamed with make check byte-identical per commit, then reverted in this task: the claim rows of lane6's m7-stgapply4 r1 (22:27) and lane4's m7-stgapply2 r1 (22:34), both running, name their files, and both were committed before the first rename (22:53); under the file-level reading of claims then in use, that blocked them. Orchestrator answer 2026-11-23 01:58: a claim row that lists functions by file claims only those functions (section level), with `tools/branchclash.py` as the guard. So a follow-up task may rename any of these 32 families again, every copy in one commit, when no live claim row lists its functions, branchclash is clean against every open lane branch and the range is lint-clean (no need to wait for stgapply2 or stgapply4 to land):
The pool after the family guard (relocation-masked hash of each full ELF extent against every function above 16 B; 3 families with more members than the proposal names were left out) was 182 families. 123 of them sit in files of lane1's running m7-stgapply1 r1 claim (21:30). Of the other 59: 1 reaches that claim through a caller edit, 3 conflict in branchclash (st03 `text_8010E198.c` with farmhits, st17 `orbit_actor.c` with lane4), 4 bring an inherited devicelint or extentlint finding, 15 an inherited formlint finding, and 4 a formlint finding in a caller. The remaining 32 families (82 functions, 12,428 B) were renamed with make check byte-identical per commit, then reverted in this task: the claim rows of lane6's m7-stgapply4 r1 (22:27) and lane4's m7-stgapply2 r1 (22:34), both running, name their files, and both were committed before the first rename (22:53); under the file-level reading of claims then in use, that blocked them. Orchestrator answer 2026-11-23 01:58: a claim row that lists functions by file claims only those functions (section level), with `tools/branchclash.py` as the guard. So a follow-up task may rename any of these 32 families again, every copy in one commit, when no live claim row lists its functions, branchclash is clean against every open lane branch and the range is lint-clean (no need to wait for stgapply2 or stgapply4 to land):
- `Stg_hold_marker_init` (688 B x 3; m7-stgpair6 r1): st0c `func_8010B838`, st10 `func_8010DC1C`, st11 `func_80108A08`
- `Stg_actor_dash_until_blocked` (312 B x 3; m7-stgpair9 r1): st09 `func_8010DFF4`, st14 `func_8010C148`, st1a `func_8010E21C`
- `Stg_ground_obj_mode2_fire_shot` (260 B x 3; m7-stgpair9 r1): st09 `func_8010EC64`, st13 `func_8010F7B8`, st1a `func_8010EE8C`
- `Stg_actor_chase_until_dash_range` (228 B x 3; m7-stgpair10 r1): st09 `func_8010DDF4`, st14 `func_8010BF48`, st1a `func_8010E01C`
- `Stg_actor_dash_windup` (224 B x 3; m7-stgpair10 r1): st09 `func_8010DF14`, st14 `func_8010C068`, st1a `func_8010E13C`
- `Stg_ground_obj_mode2_aim_at_player` (208 B x 3; m7-stgpair10 r1): st09 `func_8010EB94`, st13 `func_8010F6E8`, st1a `func_8010EDBC`
- `Stg_fall_arc_then_check_life` (272 B x 2; m7-stgpair7 r1): st13 `func_80101974`, st1a `func_80117548`
- `Stg_actor_spark_attack_run` (240 B x 2; m7-stgpair10 r1): st13 `func_80101614`, st1a `func_801171E8`
- `Stg_actor_walk_step` (144 B x 3; m7-stgpair10 r1): st09 `func_8010DD00`, st14 `func_8010BE54`, st1a `func_8010DF28`
- `Stg_ground_obj_mode2_pick_turn_anim` (144 B x 3; m7-stgpair10 r1): st09 `func_8010EB04`, st13 `func_8010F658`, st1a `func_8010ED2C`
- `Stg_run_area_scene_handler` (196 B x 2; m7-stgpair10 r1): st05 `func_80106C08`, st1b `func_80100A6C`
- `Stg_actor_hit_hop_land` (116 B x 3; m7-stgpair10 r1): st09 `func_8010E2C8`, st14 `func_8010C41C`, st1a `func_8010E4F0`
- `Stg_actor_queue_hit_test` (152 B x 2; m7-stgpair10 r1): st13 `func_80100FA4`, st1a `func_80116B78`
- `Stg_actor_turn_to_heading` (100 B x 3; m7-stgpair10 r1): st09 `func_8010DD90`, st14 `func_8010BEE4`, st1a `func_8010DFB8`
- `Stg_block_pair_cycle_init` (148 B x 2; m7-stgpair8 r1): st05 `func_80127190`, st09 `func_801170EC`
- `Stg_actor_idle_until_hit` (136 B x 2; m7-stgpair8 r1): st13 `func_80101174`, st1a `func_80116D48`
- `Stg_actor_charge_until_anim_end` (136 B x 2; m7-stgpair10 r1): st13 `func_8010185C`, st1a `func_80117430`
- `Stg_actor_start_charge` (136 B x 2; m7-stgpair10 r1): st13 `func_80101C94`, st1a `func_80117868`
- `Stg_block_pair_cycle_step` (124 B x 2; m7-stgpair8 r1): st05 `func_80127224`, st09 `func_80117180`
- `Stg_flag_1FF_set_with_flag_238_spawn` (120 B x 2; m7-stgpair8 r1): st03 `func_80101838`, st13 `func_801008A8`
- `Stg_child_actor_run` (76 B x 3; m7-stgpair10 r1): st00 `func_801101F8`, st09 `func_801143B4`, st1a `func_80123154`
- `Stg_actor_idle_wait` (76 B x 3; m7-stgpair10 r1): st09 `func_8010DCB4`, st14 `func_8010BE08`, st1a `func_8010DEDC`
- `Stg_actor_chase_lead_in` (108 B x 2; m7-stgpair10 r1): st13 `func_8010127C`, st1a `func_80116E50`
- `Stg_actor_dash_recover_wait` (60 B x 3; m7-stgpair10 r1): st09 `func_8010E12C`, st14 `func_8010C280`, st1a `func_8010E354`
- `Stg_ground_obj_mode2_start` (60 B x 3; m7-stgpair10 r1): st09 `func_8010EAC8`, st13 `func_8010F61C`, st1a `func_8010ECF0`
- `Stg_actor_try_start_chase` (56 B x 3; m7-stgpair10 r1): st09 `func_8010DC7C`, st14 `func_8010BDD0`, st1a `func_8010DEA4`
- `Stg_actor_start_back_off` (48 B x 3; m7-stgpair10 r1): st09 `func_8010E430`, st14 `func_8010C584`, st1a `func_8010E658`
- `Stg_apply_scene_area_locks` (68 B x 2; m7-stgpair10 r1): st13 `func_801004D8`, st14 `func_801003B0`
- `Stg_actor_hop_wall_stop` (36 B x 3; m7-stgpair10 r1): st09 `func_8010E33C`, st14 `func_8010C490`, st1a `func_8010E564`
- `Stg_spark_emitter_release_when_idle` (48 B x 2; m7-stgpair10 r1): st13 `func_80101F30`, st1a `func_8011FC74`
- `Stg_actor_move_forward_fast` (40 B x 2; m7-stgpair10 r1): st15 `func_80101B64`, st1e `func_80101B84`
- `Stg_actor_enter_idle` (24 B x 3; m7-stgpair10 r1): st09 `func_8010E3B8`, st14 `func_8010C50C`, st1a `func_8010E5E0`

## m7-stgapply2 r1

Ruling 23 (user 2026-11-22 21:15, live claims only): reviewed single-copy proposal rows of st10-st1f applied as renames by
lane4. `docs/naming.md` is over its hygiene cap at BASE (2,105,290 B > 2 MiB since master merge 824a018a67), so its proposal
rows could not be edited: this table records each applied name, with the proposal's pass and its `docs/naming.md` line at BASE.

| Symbol | Name | Kind | Proposal (pass, row) |
|---|---|---|---|
| `st10 0x801011B8` | `St10_step_yass_scene_controller` | func | m7-stgsingle26 r1 (docs/naming.md:7264) |
| `st10 0x801010C8` | `Stg_init_yass_scene_controller` | func | m7-stgsingle3 r1 (docs/naming.md:4835) |
| `st10 0x80100ADC` | `St10_flag_1FF_set_with_flag_21B_spawn` | func | m7-stgsingle26 r1 (docs/naming.md:7263) |
| `st13 0x801009C8` | `St13_step_flag_23A_23B_phase_and_spawn_records` | func | m7-stgsingle24 r1 (docs/naming.md:7170) |
| `st13 0x80114F98` | `St13_finish_boss_when_trio_is_defeated` | func | m7-stgsingle3 r1 (docs/naming.md:4819) |
| `st14 0x80105578` | `St14_step_growing_fading_effect` | func | m7-stgsingle3 r1 (docs/naming.md:4795) |
| `st14 0x801053F0` | `St14_init_growing_fading_effect` | func | m7-stgsingle3 r1 (docs/naming.md:4796) |
| `st14 0x8010C9CC` | `Stg_step_lake_group_actor_fall` | func | m7-stgsingle3 r1 (docs/naming.md:4802) |
| `st14 0x80100EF0` | `St14_step_scene_callback_until_input` | func | m7-stgsingle26 r1 (docs/naming.md:7268) |
| `st14 0x801006DC` | `St14_test_player_in_cell_box` | func | m7-stgsingle26 r1 (docs/naming.md:7267) |
| `st15 0x80101524` | `St15_init_object_vertex_schedules_10_13` | func | m7-stgsingle26 r1 (docs/naming.md:7287) |
| `st15 0x801002B8` | `St15_set_stage15_entry_request` | func | m7-stgsingle24 r1 (docs/naming.md:7240) |
| `st16 0x801006A8` | `Stg_step_first_flight_scene_transition` | func | m7-stgsingle3 r1 (docs/naming.md:4772) |
| `st16 0x801005E4` | `St16_start_camera_script_and_spawn_3_records` | func | m7-stgsingle26 r1 (docs/naming.md:7288) |
| `st17 0x80108BD4` | `St17_step_multi_phase_scene_actor` | func | m7-stgsingle3 r1 (docs/naming.md:4734) |
| `st17 0x8010C36C` | `St17_init_stage_actor_and_link` | func | m7-stgsingle3 r1 (docs/naming.md:4735) |
| `st17 0x80104900` | `St17_spawn_air_battle_part_effect_pair` | func | m7-stgsingle26 r1 (docs/naming.md:7294) |
| `st17 0x8010B7A4` | `St17_step_cursor_effect_group` | func | m7-stgsingle3 r1 (docs/naming.md:4749) |
| `st17 0x80109D18` | `St17_group_0B_init_scene_variant_actor` | func | m7-stgsingle24 r1 (docs/naming.md:7181) |
| `st17 0x80100D2C` | `St17_apply_row_hit_to_stage_health` | func | m7-stgsingle15 r1 (docs/naming.md:6673) |
| `st17 0x8010F600` | `St17_transform_18_model_points` | func | m7-stgsingle26 r1 (docs/naming.md:7301) |
| `st17 0x8010F23C` | `St17_init_and_step_model_negative_z` | func | m7-stgsingle26 r1 (docs/naming.md:7299) |
| `st17 0x80114F00` | `St17_show_message_10_then_play_sound_182` | func | m7-stgsingle24 r1 (docs/naming.md:7185) |
| `st17 0x8010C880` | `St17_step_point_actor_state_and_clip` | func | m7-stgsingle26 r1 (docs/naming.md:7296) |
| `st17 0x8010EBC0` | `St17_set_point_brightness` | func | m7-stgsingle26 r1 (docs/naming.md:7297) |
| `st17 0x8010483C` | `St17_apply_hit_damage_and_flash` | func | m7-stgsingle26 r1 (docs/naming.md:7293) |
| `st17 0x8010F35C` | `St17_step_state_and_transform_points` | func | m7-stgsingle26 r1 (docs/naming.md:7300) |
| `st17 0x80100E5C` | `St17_register_row_hit_points` | func | m7-stgsingle15 r1 (docs/naming.md:6674) |
| `st17 0x80104B34` | `St17_queue_textured_quad_at_point` | func | m7-stgsingle26 r1 (docs/naming.md:7295) |
| `st17 0x80101990` | `St17_spawn_flyby_fx_set_18` | func | m7-stgsingle24 r1 (docs/naming.md:7202) |
| `st17 0x80103014` | `St17_init_timed_model_animation` | func | m7-stgsingle26 r1 (docs/naming.md:7291) |
| `st17 0x80111A7C` | `St17_run_kind_07_drift_state` | func | m7-stgsingle24 r1 (docs/naming.md:7251) |
| `st17 0x8010C6A0` | `St17_group_12_dispatch_f03_variant` | func | m7-stgsingle24 r1 (docs/naming.md:7252) |
| `st18 0x801010FC` | `Stg_step_slot5_actor_and_brightness` | func | m7-stgsingle3 r1 (docs/naming.md:4697) |
| `st18 0x80100318` | `Stg_step_rising_type_0E_effect` | func | m7-stgsingle3 r1 (docs/naming.md:4698) |
| `st18 0x801005E8` | `St18_emit_type_0E_child_every_5_ticks` | func | m7-stgsingle22 r1 (docs/naming.md:7060) |
| `st18 0x801019CC` | `St18_init_object_and_set_y_neg_190` | func | m7-stgsingle26 r1 (docs/naming.md:7310) |
| `st18 0x801005D0` | `St18_begin_type_0E_emission` | func | m7-stgsingle22 r1 (docs/naming.md:7059) |
| `st19 0x801103DC` | `St19_start_cd_scene` | func | m7-stgsingle17 r1 (docs/naming.md:6860) |
| `st19 0x80111634` | `St19_step_phase_04_stage_request` | func | m7-stgsingle3 r1 (docs/naming.md:4684) |
| `st19 0x80112BD8` | `St19_setup_actor_cue_table` | func | m7-stgsingle3 r1 (docs/naming.md:4693) |
| `st19 0x80114DAC` | `St19_init_group_actor_script_cursors` | func | m7-stgsingle15 r1 (docs/naming.md:6675) |
| `st19 0x80111A78` | `St19_phase_05_cue_02_spawn_pair_and_end_selector` | func | m7-stgsingle22 r1 (docs/naming.md:7069) |
| `st19 0x80110F44` | `St19_phase_00_cue_0C_set_saved_x_and_restart_actor` | func | m7-stgsingle22 r1 (docs/naming.md:7064) |
| `st19 0x801119DC` | `St19_phase_05_cue_01_spawn_pair_and_restart_actors` | func | m7-stgsingle22 r1 (docs/naming.md:7068) |
| `st19 0x80110D14` | `St19_phase_00_cue_07_restart_actor_and_select_scripts_0A_to_0C` | func | m7-stgsingle22 r1 (docs/naming.md:7062) |
| `st19 0x801113C4` | `St19_step_phase_01_clear_actor_bits_and_request_stage` | func | m7-stgsingle22 r1 (docs/naming.md:7058) |
| `st19 0x80111D50` | `St19_spawn_kind_41_actor` | func | m7-stgsingle26 r1 (docs/naming.md:7325) |
| `st19 0x80113E90` | `St19_group_09_place_and_step_clip_06_negative_x` | func | m7-stgsingle26 r1 (docs/naming.md:7332) |
| `st19 0x80111024` | `St19_phase_00_cue_0E_set_saved_z_and_spawn_actor` | func | m7-stgsingle22 r1 (docs/naming.md:7057) |
| `st19 0x801110B4` | `St19_phase_00_cue_0F_set_saved_xz_and_restart_actor` | func | m7-stgsingle22 r1 (docs/naming.md:7065) |
| `st19 0x8011119C` | `St19_phase_00_cue_11_select_player_scripts` | func | m7-stgsingle22 r1 (docs/naming.md:7067) |
| `st19 0x80113350` | `St19_step_actor_clip_05_script_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7329) |
| `st19 0x801133E0` | `St19_select_actor_script_by_stage_id` | func | m7-stgsingle24 r1 (docs/naming.md:7207) |
| `st19 0x80113F24` | `St19_group_09_step_left_from_x_4B0` | func | m7-stgsingle24 r1 (docs/naming.md:7208) |
| `st19 0x801123F8` | `St19_actor_cue_02_select_scripts` | func | m7-stgsingle24 r1 (docs/naming.md:7212) |
| `st19 0x80110040` | `St19_step_kind_03_emitter_or_particle` | func | m7-stgsingle24 r1 (docs/naming.md:7213) |
| `st19 0x80112544` | `St19_actor_cue_05_select_scripts` | func | m7-stgsingle24 r1 (docs/naming.md:7214) |
| `st19 0x801134E4` | `St19_step_actor_script_11_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7330) |
| `st19 0x80111144` | `St19_phase_00_cue_10_restart_actor_modes_0B_and_0C` | func | m7-stgsingle22 r1 (docs/naming.md:7066) |
| `st19 0x80110DF0` | `St19_phase_00_cue_09_set_saved_x_and_select_script_0E` | func | m7-stgsingle22 r1 (docs/naming.md:7063) |
| `st19 0x80112A88` | `St19_actor_cue_0F_set_linked_actor_states` | func | m7-stgsingle24 r1 (docs/naming.md:7225) |
| `st19 0x80110CCC` | `St19_phase_00_cue_06_select_player_script_0A` | func | m7-stgsingle22 r1 (docs/naming.md:7061) |
| `st19 0x801129C8` | `St19_actor_cue_0B_set_linked_actor_states` | func | m7-stgsingle24 r1 (docs/naming.md:7231) |
| `st19 0x8010FFB0` | `St19_table_model_wait_scene_key_then_step_2` | func | m7-stgsingle26 r1 (docs/naming.md:7322) |
| `st19 0x8010FFF8` | `St19_table_model_release_at_scene_key` | func | m7-stgsingle26 r1 (docs/naming.md:7323) |
| `st19 0x80110C88` | `St19_phase_00_cue_05_set_saved_y_and_restart_actor` | func | m7-stgsingle22 r1 (docs/naming.md:7053) |
| `st19 0x80110DAC` | `St19_phase_00_cue_08_set_saved_x_and_restart_actor` | func | m7-stgsingle22 r1 (docs/naming.md:7054) |
| `st19 0x80110F00` | `St19_phase_00_cue_0B_set_saved_x_and_restart_actor` | func | m7-stgsingle22 r1 (docs/naming.md:7055) |
| `st19 0x80110FE0` | `St19_phase_00_cue_0D_set_saved_x_and_restart_actor` | func | m7-stgsingle22 r1 (docs/naming.md:7056) |
| `st19 0x80112738` | `St19_actor_cue_08_set_linked_actor_state` | func | m7-stgsingle24 r1 (docs/naming.md:7232) |
| `st19 0x8011122C` | `St19_phase_00_cue_12_set_linked_actor_state_0D` | func | m7-stgsingle26 r1 (docs/naming.md:7324) |
| `st19 0x80112ADC` | `St19_actor_cue_10_set_linked_actor_state` | func | m7-stgsingle24 r1 (docs/naming.md:7235) |
| `st19 0x80112A38` | `St19_actor_cue_0D_set_linked_actor_state` | func | m7-stgsingle24 r1 (docs/naming.md:7236) |
| `st19 0x80112A10` | `St19_actor_cue_0C_set_linked_actor_state` | func | m7-stgsingle24 r1 (docs/naming.md:7237) |
| `st19 0x80112A60` | `St19_actor_cue_0E_set_linked_actor_state_09` | func | m7-stgsingle26 r1 (docs/naming.md:7327) |
| `st1a 0x8012751C` | `MainGate_shade_tile_companion` | func | m7-stgsingle2 r1 (docs/naming.md:1370) |
| `st1a 0x80106018` | `MainGate_cue_14_replace_scene_actor` | func | m7-stgsingle2 r1 (docs/naming.md:1379) |
| `st1a 0x801031C8` | `MainGate_arena_cue_0E_release_actors_and_reset_view` | func | m7-stgsingle2 r1 (docs/naming.md:1358) |
| `st1a 0x8012AD08` | `MainGate_step_particle_emitter` | func | m7-stgsingle2 r1 (docs/naming.md:1387) |
| `st1a 0x8012ABE0` | `MainGate_step_fading_particle` | func | m7-stgsingle2 r1 (docs/naming.md:1326) |
| `st1a 0x80114CB8` | `MainGate_step_kind_09_actor` | func | m7-stgsingle26 r1 (docs/naming.md:7336) |
| `st1a 0x80115970` | `MainGate_step_kind_0B_actor` | func | m7-stgsingle26 r1 (docs/naming.md:7337) |
| `st1a 0x80117C8C` | `MainGate_step_kind_13_scene_02_anims_12_13` | func | m7-stgsingle26 r1 (docs/naming.md:7340) |
| `st1a 0x80124E50` | `MainGate_shrink_quad_scale_y_on_cue_06_0E` | func | m7-stgsingle24 r1 (docs/naming.md:7189) |
| `st1a 0x80124F4C` | `MainGate_shrink_quad_scale_y_on_cue_06_0A` | func | m7-stgsingle24 r1 (docs/naming.md:7190) |
| `st1a 0x80125048` | `MainGate_shrink_quad_scale_y_on_cue_05_08` | func | m7-stgsingle24 r1 (docs/naming.md:7191) |
| `st1a 0x8011803C` | `MainGate_step_kind_13_scene_10_anim_15` | func | m7-stgsingle26 r1 (docs/naming.md:7344) |
| `st1a 0x80118138` | `MainGate_step_kind_13_scene_indexed_mode` | func | m7-stgsingle26 r1 (docs/naming.md:7345) |
| `st1a 0x80125144` | `MainGate_step_quad_actor_6_scale_y_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7368) |
| `st1a 0x80125240` | `MainGate_step_quad_actor_7_scale_y_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7369) |
| `st1a 0x8012533C` | `MainGate_step_quad_actor_8_scale_y_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7370) |
| `st1a 0x80117F2C` | `MainGate_step_kind_13_scene_0E_track_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7343) |
| `st1a 0x80113E04` | `MainGate_begin_actor_anim_1A_tracks` | func | m7-stgsingle2 r1 (docs/naming.md:1333) |
| `st1a 0x80124CBC` | `MainGate_turn_quad_angle_y_on_cues_06_0D` | func | m7-stgsingle24 r1 (docs/naming.md:7188) |
| `st1a 0x80124BE4` | `MainGate_step_quad_actor_angle_y_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7367) |
| `st1a 0x80127F3C` | `MainGate_set_effect_variant_matrix` | func | m7-stgsingle2 r1 (docs/naming.md:1325) |
| `st1a 0x8011BD08` | `Stg_foe_take_kind_30_effect` | func | m7-stgsingle26 r1 (docs/naming.md:7350) |
| `st1a 0x80102F20` | `MainGate_arena_cue_09_step_linked_effect` | func | m7-stgsingle2 r1 (docs/naming.md:1312) |
| `st1a 0x801182DC` | `MainGate_step_kind_13_variant_1_scene_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7347) |
| `st1a 0x80117BCC` | `MainGate_step_kind_13_scene_01_anim_11` | func | m7-stgsingle26 r1 (docs/naming.md:7339) |
| `st1a 0x80124D94` | `MainGate_step_timed_red_quad_and_ramp` | func | m7-stgsingle2 r1 (docs/naming.md:1274) |
| `st1a 0x80102FEC` | `MainGate_arena_cue_0A_step_linked_effect` | func | m7-stgsingle2 r1 (docs/naming.md:1313) |
| `st1a 0x80125438` | `MainGate_apply_actor_scale_and_rotation` | func | m7-stgsingle2 r1 (docs/naming.md:1275) |
| `st1a 0x8012814C` | `MainGate_init_effect_matrix` | func | m7-stgsingle2 r1 (docs/naming.md:1273) |
| `st1a 0x801272F8` | `MainGate_wait_finale_cue_21_countdown` | func | m7-stgsingle2 r1 (docs/naming.md:1277) |
| `st1a 0x8012642C` | `MainGate_apply_effect_yaw` | func | m7-stgsingle2 r1 (docs/naming.md:1276) |
| `st1a 0x80129A60` | `MainGate_init_camera_offset_sprite` | func | m7-stgsingle26 r1 (docs/naming.md:7382) |
| `st1a 0x8012806C` | `MainGate_spawn_kind_37_variant_1_partner` | func | m7-stgsingle26 r1 (docs/naming.md:7379) |
| `st1a 0x801280DC` | `MainGate_spawn_kind_37_variant_3_partner` | func | m7-stgsingle26 r1 (docs/naming.md:7380) |
| `st1a 0x80118270` | `St1a_init_actor_owner_states` | func | m7-swfixst1a r1 (docs/naming.md:4485) |
| `st1a 0x80103B34` | `MainGate_set_stage1A_entry_request_at` | func | m7-stgsingle26 r1 (docs/naming.md:7333) |
| `st1a 0x80129D64` | `MainGate_init_owner_orbit_sprite` | func | m7-stgsingle26 r1 (docs/naming.md:7383) |
| `st1a 0x801183A4` | `MainGate_step_kind_13_variant_1` | func | m7-stgsingle26 r1 (docs/naming.md:7348) |
| `st1a 0x80126830` | `MainGate_init_kind_36_variant_5` | func | m7-stgsingle26 r1 (docs/naming.md:7372) |
| `st1a 0x8011C5C4` | `MainGate_step_kind_16_actor` | func | m7-stgsingle26 r1 (docs/naming.md:7351) |
| `st1a 0x801255CC` | `MainGate_spawn_kind_1C_effect` | func | m7-stgsingle26 r1 (docs/naming.md:7371) |
| `st1a 0x8012673C` | `MainGate_init_kind_36_variant_3_and_companion` | func | m7-stgsingle24 r1 (docs/naming.md:7247) |
| `st1a 0x8012838C` | `MainGate_run_kind_3B_vertical_phase` | func | m7-stgsingle26 r1 (docs/naming.md:7381) |
| `st1a 0x80118234` | `MainGate_step_kind_13_variant_0` | func | m7-stgsingle26 r1 (docs/naming.md:7346) |
| `st1a 0x80118404` | `MainGate_step_kind_13_actor` | func | m7-stgsingle26 r1 (docs/naming.md:7349) |
| `st1a 0x80127850` | `MainGate_init_kind_37_variant_0` | func | m7-stgsingle26 r1 (docs/naming.md:7374) |
| `st1a 0x8012788C` | `MainGate_init_kind_37_variant_1` | func | m7-stgsingle26 r1 (docs/naming.md:7375) |
| `st1a 0x80127EE8` | `MainGate_step_kind_37_variant_2_advance_angle` | func | m7-stgsingle26 r1 (docs/naming.md:7377) |
| `st1a 0x80127F00` | `MainGate_step_kind_37_variant_3_copy_link_angle` | func | m7-stgsingle26 r1 (docs/naming.md:7378) |
| `st1b 0x80106810` | `Flutter_step_facing_dialogue` | func | m7-stgsingle2 r1 (docs/naming.md:1453) |
| `st1b 0x801022D4` | `Flutter_step_ending_departure` | func | m7-stgsingle2 r1 (docs/naming.md:1452) |
| `st1b 0x80106498` | `St1b_start_animation_1B` | func | m7-stgsingle24 r1 (docs/naming.md:7243) |
| `st1b 0x80106400` | `Stg_start_animation_1D` | func | m7-stgsingle26 r1 (docs/naming.md:7385) |
| `st1d 0x80112D3C` | `Subcity_step_key_count` | func | m7-stgsingle2 r1 (docs/naming.md:1469) |
| `st1d 0x8010E5AC` | `Stg_actor_approach_chase_alt` | func | m7-stgsingle26 r1 (docs/naming.md:7403) |
| `st1d 0x8010E838` | `Stg_actor_update_fade_alt` | func | m7-stgsingle26 r1 (docs/naming.md:7406) |
| `st1d 0x8010CF78` | `Stg_object_with_children_step` | func | m7-stgsingle26 r1 (docs/naming.md:7398) |
| `st1d 0x8010E710` | `St1d_actor_move_on_or_turn_at_wall` | func | m7-stgsingle26 r1 (docs/naming.md:7404) |
| `st1d 0x8010253C` | `Stg_link_wait_step` | func | m7-solsw126 r1 (docs/naming.md:5464) |
| `st1d 0x8010E4E4` | `St1d_actor_turn_to_player_then_run` | func | m7-stgsingle26 r1 (docs/naming.md:7402) |
| `st1d 0x8010AD08` | `Stg_linked_part_run` | func | m7-stgsingle26 r1 (docs/naming.md:7394) |
| `st1d 0x8010DD58` | `St1d_wait_actor_f80_or_area_2` | func | m7-stgsingle24 r1 (docs/naming.md:7195) |
| `st1d 0x801027AC` | `St1d_path_start_anim_by_link_byte` | func | m7-stgsingle26 r1 (docs/naming.md:7388) |
| `st1d 0x80102E10` | `St1d_path_step_arc` | func | m7-stgsingle24 r1 (docs/naming.md:7196) |
| `st1d 0x801004C4` | `Subcity_area_0_enable_slot_0_until_flag_616` | func | m7-stgsingle24 r1 (docs/naming.md:7217) |
| `st1d 0x80100554` | `Subcity_area_1_enable_slot_0_until_flag_617` | func | m7-stgsingle24 r1 (docs/naming.md:7218) |
| `st1d 0x801005E4` | `Subcity_area_2_enable_slot_0_until_flag_618` | func | m7-stgsingle26 r1 (docs/naming.md:7386) |
| `st1d 0x801029F4` | `St1d_path_step_90_frames_then_anim_4` | func | m7-stgsingle26 r1 (docs/naming.md:7389) |
| `st1d 0x80102A84` | `St1d_path_wait_fa7_then_reset` | func | m7-stgsingle26 r1 (docs/naming.md:7390) |
| `st1d 0x8010CD64` | `Stg_object_with_children_run` | func | m7-stgsingle26 r1 (docs/naming.md:7397) |
| `st1d 0x8010F110` | `St1d_actor_hop_end_then_patrol` | func | m7-stgsingle26 r1 (docs/naming.md:7408) |
| `st1d 0x80102EC0` | `Stg_path_load_row_position` | func | m7-stgsingle26 r1 (docs/naming.md:7393) |
| `st1d 0x8010B6F8` | `Subcity_start_actor_clip_5_unless_f0E_bit_2` | func | m7-stgsingle26 r1 (docs/naming.md:7395) |
| `st1d 0x80102B08` | `St1d_path_wait_fa7_then_anim_2` | func | m7-stgsingle26 r1 (docs/naming.md:7391) |
| `st1d 0x8010F02C` | `St1d_actor_hop_launch_on_fa6` | func | m7-stgsingle26 r1 (docs/naming.md:7407) |
| `st1d 0x8010E804` | `St1d_actor_count_f385_then_patrol` | func | m7-stgsingle26 r1 (docs/naming.md:7405) |
| `st1d 0x8010B75C` | `Subcity_wait_actor_fa7_then_mode_0` | func | m7-stgsingle26 r1 (docs/naming.md:7396) |
| `st1a 0x80117E8C` | `MainGate_step_kind_13_scene_05_track_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7342) |
| `st1a 0x80129AE0` | `MainGate_follow_owner_camera_offset_sprite` | func | m7-stgsingle24 r1 (docs/naming.md:7192) |
| `st1a 0x80129DCC` | `MainGate_step_owner_orbit_sprite` | func | m7-stgsingle26 r1 (docs/naming.md:7384) |
| `st1a 0x801273A0` | `MainGate_set_companion_scale_and_yaw` | func | m7-stgsingle2 r1 (docs/naming.md:1278) |

Skipped (each stays a `docs/naming.md` proposal): 123 rows in 8 files under decomp m7-ovlretry2 r1 (CHANGES review, not in
master at BASE); 52 multi-copy rows (lane3/lane6), 16 rows of 8 addresses with two proposals, 8 family members by full-extent hash,
st19 `func_80114BDC` (stgsingle19 review: family deferral); range lint findings at BASE: 37 with devicelint D16 or formlint in
the function itself, plus st17 `func_80104D78` `St17_run_part_velocity_script_1`, st17 `func_80104BBC` `St17_run_part_velocity_script_0` (formlint in their caller `func_80104498`) and st19 `func_80113548` `St19_step_actor_clip_07_script_cues` (FAKEMATCH, formlint);
st19 `func_80113930` `St19_step_actor_clip_01_slide_z` (an existing fakematch finding); branchclash: st1a `func_80100DFC` `MainGate_setup_area_1_intro` (wraps.c with farmhits),
st1d `func_8010D424` `Stg_actor_variant_step_alt` (wraps.c with lane3), st1a `func_8012748C` `MainGate_spawn_companion_kind_36` (st1a quad_actors_shutters.c with lane6).

## m7-stgapply2fix r1

Fix round of m7-stgapply2 r1 (review P2 #1, #2, #4), from BASE `4284f609b5` (its Step 0 master merge). Sixteen stgapply2
renames went back to `docs/naming.md` proposals because their rows (or a deferral row naming them) leave them to the family
lanes: st14 `func_80100784`, `func_8010098C`, `func_80100A54`; st15 `func_80100264`, `func_80100534`, `func_801007B8`; st17
`func_80106058`, `func_80106120`, `func_801062CC`, `func_801063D8`, `func_80109F28`, `func_80109FD4`, `func_8010BF20`
(the m7-stgsingle19fix r1 deferral rows); st17 `func_80100828` (listed in the st19 `0x80114BDC` deferral), st19
`func_8011251C` (listed in the st15 `0x80100534` deferral), st1d `func_8010E0F0` (its row waits for lane6's
`func_801094D4` family name). Their stgapply2 rows above are removed. Two st1a renames were reverted, claimed in their
defining files and reapplied (rows below). The 159 renames that stay are marked applied in `docs/naming.md`.

| Symbol | Name | Kind | Proposal (pass, row) |
|---|---|---|---|
| `st1a 0x80117950` | `MainGate_step_kind_13_script_pair` | func | m7-stgsingle26 r1 (docs/naming.md:8094 at BASE `4284f609b5`); defined in `src/ovl/st1a/actor_chaser.c` |
| `st1a 0x8011E9E8` | `St1a_pos_in_octagon_inner` | func | m7-stgsingle24 r1 (docs/naming.md:7419 at BASE `4284f609b5`); defined in `src/ovl/st1a/boss_and_shots.c` |

## m7-stgapply20 r1

Lane4, st10-st1f single-copy renames under ruling 23 (live claims only); BASE ce1a9ba891 (Step 0 master merge).
- **Applied (8 renames, 9,636 B):** st17 `func_8011696C` -> `St17_step_record_scroll` (248 B; the m7-stgapply11 r1 proposal),
  `func_80118578` -> `St17_step_timeline_unlock_and_spawn_records` (212 B; new); st1a `func_80113460` ->
  `MainGate_step_actor_variant_0_scene_cues` (2,468 B), `func_80113EE8` -> `MainGate_step_actor_variant_1_scene_cues` (1,424 B),
  `func_80114E90` -> `MainGate_step_kind_09_actor_scene_cues` (2,376 B), `func_80115B48` -> `MainGate_step_kind_0B_actor_scene_cues`
  (2,660 B), `func_80117AB4` -> `St1a_init_record_eighth_scale` (88 B); st14 `func_8010E800` -> `St14_init_phase_actor_play_clip_0`
  (160 B). The four st1a step slots get one short comment each in place of their two blocks.
- **Item 3:** st1a `func_801130A8`'s cursor is typed (`StgTextCur` view), its D16 word store is gone; the name stays a proposal.
- **Not applied:** st17 `func_80118BB4` (`St17_step_player_byte_script_pair`: inherited extentlint at BASE, the scalar
  `extern u32 D_80122B78` used by address and an untagged byte view at its line 2140); st14 `func_8010D374` (three proposal rows
  name it differently); st10 `func_80100C10`, st16 `func_80101804` (swfix m7-d16sweep5 r1 running, claims their files); st1d
  `func_8010F738` (the same function as st0e `func_80104BDC`, a family).

## m7-stgapply15 r1

Stage families of 2 or 3 copies, under ruling 23 (live claims only). Every rename is byte-identical (`make check`), and each family was renamed in one commit with all of its copies. The family guard (`tools/dupes.py` plus a full-extent `mask_function` hash over every ELF symbol above 16 B) confirmed exactly two members for each family.
- **New families named (item 1):** `MainGate_init_kind_09_actor` / `_0B_actor` (st1a), `St17_set_stage17_entry_request_saved_pose_a` / `_b`, `St0b_step_phase_and_animate_a` / `_b`, `Flutter_init_actor_model_a` / `_b` (st1b), `St15_init_actor_model_a` / `_b`, and `St05_step_route_walk_and_retreat_0` / `_2` (FAKEMATCH, identifiers only).
- **Pool proposals applied:** `Stg_slot_emitter_spread_step` (m7-stgpair7 r1) and `Stg_hover_bob_frame_update` (m7-stgpair8 r1), st0b and st0d.
- **Kept as proposals:**
  - `Stg_slot_emitter_spiral_step`: devicelint D7 early-address in its st0d copy at BASE.
  - `Stg_step_model_row_sequence_pair`: formlint, 2 NEEDED without a comment at BASE.
  - `Stg_step_model_row_script_pair_3F`: formlint, 8 PLAIN MATCHES in st1a at BASE.
  - The st05 `roamers_and_spawns` spawn pairs: inherited extentlint.
  - The texture handler set (item 3): st02 is under live m7-stgapply12.
- **Item 2:** `Stg_actor_hop_wall_stop` waits, because lane4's `wraps.c` edit (m7-stgapply14) is not on master.
- **Item 4:** no D16 row could be applied. Every candidate site is in a file of m7-d16sweep4's claim, or has D15 in a caller.

## m7-stgapply20fix r1

Fix round of review m7-stgapply20-r1 (lane4, 2026-11-23).
- **P2 (item 3):** reverted, the brief's default. st1a `func_801130A8` goes back to its BASE form (the cursor parameter, its
  declaration and the PC double as before m7-stgapply20 r1); its `docs/naming.md` row is back to the D16 classification (the
  word store over f04..f07 has no ruled form). `MainGate_start_cursor_script` stays a proposal. A typed `StgTextCur *`
  boundary needs its own task with a fixture driving the real helper (idx, cur, prev, str, neighbouring fields preserved).
- **P2 timing (P3):** moot, item 3 was not kept.
- **P3 (docs):** the st1a `0x80117AB4` row lists both callers of `St1a_init_record_eighth_scale`.

## m7-stgsingle28 r1

The initial two-function st1a naming commit cb61e98893 was reverted after lane3 advanced and branchclash found a conflict in `src/pc/functest/wraps.c` (lane3 1e73fb208b). The 80119114 rename stays deferred; the independent 80111C40 helper can be reapplied only after that revert.

Applied the m7-stgsingle26 r1 proposal `st17:func_80114DD0` -> `St17_select_entry_variant_and_dispatch` (244 B). The first call waits for the scene gate, maps entry values 1/2/3 to variant 0/1/2, then dispatches through `D_8011C630`; the existing comment and parameter remain readable. Baseline form/extent/device checks are clean.

Applied the m7-solsw90 r1 generic pool-allocation proposal `st18:func_80101D94` -> `Stg_spawn_type_0B` (80 B), including the main caller/declaration and PC hook/address comments. The slot type is explicit; no story meaning is inferred. C body forms are unchanged.

Reapplied only `st1a:func_80111C40` -> `St1a_step_model_row_script_pair_rows_04_06` (m7-stgprop1 r1, 328 B). This helper has no PC wrapper dependency; its declaration, caller and scoped symbol follow the name, with readable cursor locals and unchanged C forms. `80119114` remains a proposal because lane3 conflicts in wraps.c.

Census at merged BASE 18627b4c03: 32 single-copy default names, 8,452 B (24 MATCHING, 5 FUNCTIONAL, 3 FAKEMATCH), from whole-game full-extent masked hashes. Retained 3 MATCHING renames / 652 B: st17 244 B, st18 80 B, st1a 328 B. Deferred 29 / 7,800 B: 5 conflicting proposals, 14 unresolved faulted proposals, 4 inherited lint, 2 inherited history faults, 3 without an honest standalone name, 1 lane3 branch conflict. Census and dispositions accompany the m7-stgsingle28 r1 report. Released this task's claim; historical rows remain untouched except the explicitly requested devsweep7 P3 wording correction.

## m7-stgfam5plus5 r1: st1a

- `st1a:func_80107930` -> `St1a_defer_record_3C0_free_7930`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st1a:func_8010D448` -> `St1a_defer_record_3C0_free_D448`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st1a:func_8011057C` -> `St1a_defer_record_3C0_free_057C`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st1a:func_801178F0` -> `St1a_defer_class40_free_78F0`: sole direct callee `Pool_defer_class40_free` establishes the pool release; identifier-only rename and complete consumers.
- `st1a:func_80120E50` -> `St1a_defer_record_10C_free_0E50`: sole direct callee `func_800318D8` establishes the pool release; identifier-only rename and complete consumers.
- `st1a:func_8012367C` -> `St1a_defer_record_10C_free_367C`: sole direct callee `func_800318D8` establishes the pool release; identifier-only rename and complete consumers.
- `st1a:func_80127380` -> `St1a_defer_classE0_free_7380`: sole direct callee `Pool_defer_classE0_free` establishes the pool release; identifier-only rename and complete consumers.
- `st1a:func_80127F1C` -> `St1a_defer_classE0_free_7F1C`: sole direct callee `Pool_defer_classE0_free` establishes the pool release; identifier-only rename and complete consumers.
- `st1a:func_8012928C` -> `St1a_defer_record_48_free_928C`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.
- `st1a:func_801295A0` -> `St1a_defer_record_48_free_95A0`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.
- `st1a:func_801296F4` -> `St1a_defer_record_48_free_96F4`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.
- `st1a:func_80129A04` -> `St1a_defer_record_48_free_9A04`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.
- `st1a:func_8012A6D4` -> `St1a_defer_record_48_free_A6D4`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.
- `st1a:func_8012A964` -> `St1a_defer_record_48_free_A964`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.

## m7-stgunblock9 r1 closure

The full-extent census leaves no additional unnamed all-C two- or three-copy family beyond the reviewed pool. The 824 B st0e/st13/st14 family stays unchanged: st0e names Stg_fx_spawn_radial_burst, while the other two call overlay-local func_8010D9F8; a masked call match cannot prove their identities. The faulted radial-burst proposal is not applied. The 232 B st09/st13/st1a family remains unchanged: st1a has unproved historical callee renames at 5a59a5bfe57e, cb319e623082, 47a85245d424 and 8ee29da41f70. An own-function rename cannot supply their missing scoped proof. The 128 B st09/st14/st1a family remains unchanged: the st09 and st1a promotion bodies at d5b87519aead differ from their FUNCTIONAL predecessors. No acceptance keys or body forms changed.

The four 92 B st07/st15 track families were each retried as a whole, failed branchclash against lane6 in src/ovl/st07/attract_demo.c, and were reverted whole after a byte-identical make check. The Stg_restart_track names remain chosen proposals; neither overlay copy is left partly renamed.

The explicit st03/st06/main exclusions, st1a 80129B7C/80129E68 (different callees), singleton rows and families of four or more stay outside this pass. stgapply22's remaining two-copy kind-5 placement pair is already named St1a_fx_spawn_kind5_f3_2_at_pos and its _b twin on BASE. Applied families retain their original tiers, including the title pairs and scene shrink family already FUNCTIONAL on BASE. Historical claims remain unchanged; only this task's own row is added and released.

## m7-stgunblock10 r1 232

Stg_ground_obj_mode1_watch from m7-stgpair4fix r1. 232 B per copy, f08 table slot 1. Distance/f03 selects mode 6; signed low-byte hit verdict selects mode 5 or mode 2; sub flag 0x20 turns heading, negative fA7 advances mode. st1a retains exact original C as FUNCTIONAL; All three copies are FUNCTIONAL with exact C retained; st09/st13 old accepted history keys cannot accept the diagnostics after their own names change. Full ELF symbol-extent masked guard includes main and all overlays: exactly three copies. Original body forms and member tokens retained.

- `st09 func_8010E94C` -> `Stg_ground_obj_mode1_watch`.
- `st13 func_8010F4A0` -> `Stg_ground_obj_mode1_watch`.
- `st1a func_8010EB74` -> `Stg_ground_obj_mode1_watch`.

## m7-stgunblock10 r1 closure

Six complete families and the two explicitly authorized stale-tail singletons are named: 16 functions, 3,464 B. Five copies (952 B) retain exact C as FUNCTIONAL after history refusal; no production body repair or acceptance-key edit. The stgfam5plus3 dependency merged during this task and all four 92 B track families were retried whole. The full-extent remaining pool has only the explicitly excluded st1a 92 B pair with different callees; no eligible 2/3-copy family remains. Historical claim rows are unchanged; this task releases its own claim.

The first final PC check found the st1a shared-header declaration still at func_8010E470. The follow-up [sym] commit renames that declaration only, repeats the claim release, and retests the corrected tip. No game-C body changed.

## m7-stgsingle35 r1

- st04 `func_80106E84` -> `St04_step_anim_chain_10_11_17` (268 B), proposed by m7-stgsingle23 r1 and selected by m7-stgsingle33 r1. Source: linked body and its dispatch callers; animation IDs 0x10, 0x11 and 0x17 are explicit. Separate repair d41438a6f9 removes five plain casts and gives the f2/cnt halfword read its named pair macro. Focused fixture passes 345,600 sanitizer checks; wrong timer 0x15 mutant fails. This rename changes identifiers only; existing readable locals and short comment retained.

- st17 `func_80103E6C` -> `St17_step_part_spiral`; proposal m7-stgsingle17 r1, selected in m7-stgsingle33 r1. D_8011B044 row 1 advances the radius and angle, derives X/Y from sine/cosine and applies axial Z impulses; negative Y is up. The depth local is now s32 after a separate byte-identical repair. Linked comparison and byte-identical check recorded in the m7-stgsingle35 r1 report; focused synthetic assembly oracle passes and rejects its behavior mutant.

- st02 `func_80101154` -> `St02_step_flight_reset_and_effect_ramp`; proposal m7-stgsingle9 r1, selected in m7-stgsingle33 r1. D_8010738C row 22 resets the linked actor at frame zero, ramps the two effect counters from frame 0x73 and emits effect 7 on every eighth scratchpad tick. Two redundant casts were removed in a separate byte-identical repair. Linked comparison and byte-identical check recorded in the m7-stgsingle35 r1 report; focused synthetic assembly oracle passes and rejects its behavior mutant.

- st04 `func_80106F90` -> `St04_step_quarter_turn_hit_check`; proposal m7-stgsingle23 r1, selected in m7-stgsingle33 r1. D_8010CA4C handler turns by a quarter turn, moves through func_8002FEA4, records the hit result from func_8004B414, then undoes the turn and sets completion mask 0x0001. Plain casts and the paired read were repaired separately with defined field access. Linked comparison and byte-identical check recorded in the m7-stgsingle35 r1 report; focused synthetic assembly oracle passes and rejects its behavior mutant.

- st0e `func_8010BFB4` -> `Stg_init_flagged_model_effect`; proposal m7-stgsingle3 r1, selected in m7-stgsingle33 r1. Initializes the model colours, vertex cache and tile state used by Stg_step_flagged_model_effect; flag 0x62D restores cached colours. Original C retained as FUNCTIONAL: the computed +0xC store spans four fields (D16), and attempted typed views changed code generation. Demotion is authorized by m7-stgsingle35 r1. Linked comparison and byte-identical check recorded in the m7-stgsingle35 r1 report; focused synthetic assembly oracle passes and rejects its behavior mutant.
### m7-stgfam5plus6 r1: dispatch

Individual census/table proposals, applied after exact-section ruling-23 and BASE lint checks. All C bodies retain their tiers and forms. Table entries below are the behaviour evidence.

| Unit and address | Name | Source and behaviour |
| --- | --- | --- |
| `st00 0x801116DC` | `St00_dispatch_watch` | Table `D_8011C88C` (8011C88C): `Stg_watch_init`, `Stg_watch_update`, `Stg_watch_spawn_list`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st00 0x80116B7C` | `St00_dispatch_particle` | Table `D_8011CD54` (8011CD54): `Stg_particle_start`, `Stg_particle_fade_step`, `St00_defer_record_48_free_6B5C`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st00 0x80118AE0` | `St00_dispatch_sprite_fx` | Table `D_8011CE60` (8011CE60): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st00 0x80118FB8` | `St00_dispatch_palette_animation` | Table `D_8011CE74` (8011CE74): `St00_init_palette_anim`, `St00_palette_anim_step`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st00 0x80119398` | `St00_dispatch_animation_script_switch` | Table `D_8011CF48` (8011CF48): `Stg_anim_start_b`, `St00_step_animation_script_switch`, `Stg_anim_update_b`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st00 0x80119800` | `St00_dispatch_animation` | Table `D_8011D21C` (8011D21C): `Stg_anim_start`, `Stg_anim_update`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st01 0x801008C0` | `St01_dispatch_title_picture` | Table `D_80101094` (80101094): `Stg_title_picture_init`, `Stg_title_picture_scroll`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st02 0x80104264` | `St02_dispatch_particle` | Table `D_80107AB8` (80107AB8): `Stg_particle_start`, `Stg_particle_fade_step`, `St02_defer_record_48_free_4244`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st03 0x8010A594` | `St03_dispatch_forest_script_actor` | Table `D_80117060` (80117060): `Stg_init_forest_script_actor`, `St03_forest_script_actor_run`, `St03_defer_record_3C0_free_A8D4`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st03 0x8010B930` | `St03_dispatch_north_forest_scene_actor` | Table `D_801170B8` (801170B8): `Stg_init_fixed_position_object`, `St03_trigger_north_forest_scene`, `Stg_step_forest_actor_footsteps`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st03 0x8010C66C` | `St03_dispatch_slow_walk_actor` | Table `D_801170E0` (801170E0): `St03_init_slow_walk_actor`, `St03_slow_walk_actor_frame_update`, `St03_defer_record_3C0_free_C934`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st03 0x8010D0F4` | `St03_dispatch_fast_walk_actor` | Table `D_80117104` (80117104): `St03_init_fast_walk_actor`, `St03_fast_walk_actor_frame_update`, `St03_defer_record_3C0_free_D3C4`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st03 0x8010D968` | `St03_dispatch_fixed_point_walk_actor` | Table `D_80117140` (80117140): `St03_init_fixed_point_walk_actor`, `St03_fixed_point_walk_actor_frame_update`, `St03_defer_record_3C0_free_DC34`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st03 0x8010FB38` | `St03_dispatch_particle` | Table `D_801171D8` (801171D8): `Stg_particle_start`, `Stg_particle_fade_step`, `St03_defer_record_48_free_FB18`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st03 0x80113D7C` | `St03_dispatch_five_tile_animation` | Table `D_8011CA5C` (8011CA5C): `Stg_five_tile_anim_init`, `Stg_five_tile_anim_step`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st03 0x801140BC` | `St03_dispatch_life_refill` | Table `D_8011CA64` (8011CA64): `Stg_set_mode_1`, `Stg_life_refill_wait_flag`, `Stg_life_refill_run`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st04 0x80104B6C` | `St04_dispatch_scene_mark_walker` | Table `D_8010C974` (8010C974): `St04_init_scene_mark_walker`, `St04_step_scene_mark_walker`, `St04_defer_record_3C0_free_4E08`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st04 0x80105474` | `St04_dispatch_watcher` | Table `D_8010C9AC` (8010C9AC): `Stg_watcher_init`, `Stg_watcher_frame_update`, `St04_defer_record_3C0_free_5794`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st04 0x80109FA0` | `St04_dispatch_held_player_message_music` | Table `D_80111D14` (80111D14): `Stg_set_mode_1`, `St04_read_request_selection`, `St04_step_held_player_message_music`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st04 0x8010A248` | `St04_dispatch_child_scene_messages` | Table `D_80111D20` (80111D20): `St04_spawn_scene_child_actor`, `St04_wait_child_in_scene_bounds`, `St04_step_held_player_messages_D2_D3`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st05 0x8010BBC0` | `St05_dispatch_offset_actor` | Table `D_80130AFC` (80130AFC): `St05_init_offset_actor`, `St05_offset_actor_frame_update`, `St05_defer_record_3C0_free_BE44`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st05 0x8010FE10` | `St05_dispatch_mode_object` | Table `D_80131320` (80131320): `St05_init_mode_object`, `St05_update_mode_object`, `St05_defer_record_3C0_free_00BC`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st05 0x801169F0` | `St05_dispatch_support_choice_actor` | Table `D_801317FC` (801317FC): `Stg_init_support_choice_actor`, `St05_update_support_choice_actor`, `St05_defer_record_3C0_free_6CD0`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st05 0x80117344` | `St05_dispatch_offset_actor_b` | Table `D_80131830` (80131830): `St05_init_offset_actor_b`, `St05_offset_actor_frame_update_b`, `St05_defer_record_3C0_free_75C8`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st05 0x80125600` | `St05_dispatch_player_following_actor` | Table `D_801322B8` (801322B8): `Stg_advance_record_state`, `St05_init_actor_at_player_position`, `St05_step_actor_follow_player_pose`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st05 0x801278D8` | `St05_dispatch_hit_kind_7_model` | Table `D_80137644` (80137644): `St05_init_scaled_model`, `St05_step_queue_hit_kind_7`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st05 0x8012B078` | `St05_dispatch_tossed_interaction_object` | Table `D_801378A0` (801378A0): `St05_init_turned_model_object`, `St05_step_object_toss_tumble_and_land`, `St05_wait_object_interaction_target`, `St05_step_player_request_45_then_free`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x8010BDEC` | `St06_dispatch_moving_interaction_actor_5130` | Table `D_80125130` (80125130): `St06_init_interaction_actor_pose`, `Stg_talker_wait_select_5130`, `Stg_move_forward_and_animate_a`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x8010BE28` | `St06_dispatch_facing_talker_513C` | Table `D_8012513C` (8012513C): `Stg_talker_init_keep_f09_513C`, `Stg_talker_wait_select_5130`, `Stg_talker_turn_to_player_request_513C`, `Stg_talker_wait_request_done_513C`, `Stg_talker_turn_back_release_513C`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x8010DA68` | `St06_dispatch_moving_interaction_actor_5198` | Table `D_80125198` (80125198): `St06_init_actor_pose_and_anim_f0E`, `Stg_talker_wait_select_5198`, `Stg_move_forward_and_animate_b`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x8010DAA4` | `St06_dispatch_facing_talker_51A4` | Table `D_801251A4` (801251A4): `Stg_talker_init_keep_f09_51A4`, `Stg_talker_wait_select_5198`, `Stg_talker_turn_to_player_request_51A4`, `Stg_talker_wait_request_done_51A4`, `Stg_talker_turn_back_release_51A4`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x8010E0E0` | `St06_dispatch_city_hall_contribution_dialogue` | Table `D_801251CC` (801251CC): `Stg_talker_init_keep_f09_51CC`, `Stg_talker_wait_select_51CC`, `St06_select_city_hall_contribution_dialogue`, `Stg_city_hall_step_contribution_dialogue`, `St06_end_city_hall_contribution_dialogue`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x80112C24` | `St06_dispatch_moving_talker_53D0` | Table `D_801253D0` (801253D0): `St06_talker_init_53D0`, `Stg_talker_wait_select_53D0`, `Stg_move_forward_and_animate_c`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x80112C60` | `St06_dispatch_facing_talker_53DC` | Table `D_801253DC` (801253DC): `Stg_talker_init_keep_f09_53DC`, `Stg_talker_wait_select_53D0`, `Stg_talker_turn_to_player_request_53DC`, `Stg_talker_wait_request_done_53DC`, `Stg_talker_turn_back_release_53DC`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x8011370C` | `St06_dispatch_moving_talk_npc` | Table `D_80125418` (80125418): `St06_init_moving_talk_npc`, `Stg_talker_wait_select_5418`, `Stg_move_forward_and_animate_d`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x80113748` | `St06_dispatch_facing_talk_npc` | Table `D_80125424` (80125424): `St06_init_facing_talk_npc`, `Stg_talker_wait_select_5418`, `St06_turn_to_player_then_post_request`, `Stg_talker_wait_request_done_5424`, `Stg_talker_turn_back_release_5424`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x8011494C` | `St06_dispatch_contact_approach` | Table `D_8012551C` (8012551C): `Stg_init_contact_approach`, `Stg_advance_record_state`, `St06_advance_mode_with_sound_FF`, `Stg_step_contact_approach`, `St06_wait_anim_then_start_path_return`, `Stg_step_saved_path_return`, `St06_free_contact_actor_and_key_off_12`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x80118CE4` | `St06_dispatch_model_byte_cycle` | Table `D_801258DC` (801258DC): `St06_init_identity_bank_actor`, `St06_step_model_byte_cycle`, `St06_defer_classE0_free_8E90`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x801194D8` | `St06_dispatch_city_hall_linked_slots` | Table `D_80125914` (80125914): `St06_init_city_hall_linked_slots`, `St06_place_city_hall_linked_slots`, `Stg_step_city_hall_linked_slots`, `St06_wait_music_10_then_set_flag_628`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x8011AD50` | `St06_dispatch_texture_u_scroll` | Table `D_80125A6C` (80125A6C): `St06_init_texture_u_scroll`, `St06_step_texture_u_scroll`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x8011AFD0` | `St06_dispatch_raid_progress_cues` | Table `D_80125A74` (80125A74): `St06_init_city_hall_map_slots`, `Stg_step_raid_progress_cues`, `St06_release_raid_progress_effects`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x8011F2B0` | `St06_dispatch_slot0_follower` | Table `D_8012B82C` (8012B82C): `Stg_follow_slot0_init`, `Stg_follow_slot0_step`, `Stg_follow_slot0_jitter_step`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st06 0x801208B0` | `St06_dispatch_child_scale_matrix` | Table `D_8012B910` (8012B910): `St06_init_child_scale_matrix`, `Stg_child_refresh_or_release`, `St06_defer_record_10C_free_0A0C`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st07 0x80102AB0` | `St07_dispatch_optional_animated_actor` | Table `D_801066C4` (801066C4): `Stg_init_animated_actor`, `Stg_step_optional_actor_animation`, `St07_defer_record_3C0_free_2A90`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st07 0x80102D48` | `St07_dispatch_animated_actor` | Table `D_801066D8` (801066D8): `Stg_init_animated_actor_b`, `Stg_step_actor_animation`, `St07_defer_class40_free_2D28`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st07 0x801030FC` | `St07_dispatch_animated_actor_b` | Table `D_801066E8` (801066E8): `Stg_init_animated_actor_c`, `Stg_step_actor_animation_b`, `St07_defer_class40_free_30DC`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st07 0x80103810` | `St07_dispatch_scheduled_actor` | Table `D_80106908` (80106908): `St07_init_scheduled_actor`, `Stg_step_scheduled_actor`, `St07_defer_class40_free_37F0`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st07 0x801043B4` | `St07_dispatch_scheduled_actor_alt` | Table `D_80106BFC` (80106BFC): `St07_init_scheduled_actor_alt`, `Stg_step_scheduled_actor_alt`, `St07_defer_class40_free_4394`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st08 0x80110BA0` | `St08_dispatch_timed_trial` | Table `D_80114394` (80114394): `Stg_step_trial_start`, `Stg_step_timed_trial`, `St08_step_trial_exit_request`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st08 0x801119F0` | `St08_dispatch_five_tile_animation` | Table `D_8011847C` (8011847C): `Stg_five_tile_anim_init`, `Stg_step_uptown_texture_frames`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st08 0x80111D24` | `St08_dispatch_two_tile_animation` | Table `D_80118508` (80118508): `Stg_two_tile_anim_init`, `Stg_tile_anim_step`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st09 0x80113A00` | `St09_dispatch_enemy_shot` | Table `D_8011E2BC` (8011E2BC): `Stg_enemy_shot_init`, `Stg_enemy_shot_fly_aimed`, `Stg_enemy_shot_fly_kind1`, `Stg_enemy_shot_fly_kind2`, `Stg_enemy_shot_release`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st09 0x80115D78` | `St09_dispatch_leaper` | Table `D_8011E314` (8011E314): `Stg_leaper_init`, `Stg_leaper_frame_update`, `St09_defer_record_10C_free_6BB8`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st09 0x80116BD8` | `St09_dispatch_sprite_fx` | Table `D_8011E398` (8011E398): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st09 0x8011720C` | `St09_dispatch_three_tile_trigger_offsets` | Table `D_8011E3BC` (8011E3BC): `St09_init_three_tile_offsets`, `St09_wait_player_on_trigger_tile`, `St09_step_three_tile_offsets`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st09 0x80117488` | `St09_dispatch_vram_strip_scroll` | Table `D_8011E41C` (8011E41C): `Stg_vram_strip_scroll_init`, `Stg_vram_strip_scroll`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st09 0x80117878` | `St09_dispatch_watch` | Table `D_8011E424` (8011E424): `Stg_watch_init`, `Stg_watch_update`, `Stg_watch_spawn_list`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0a 0x8011025C` | `St0a_dispatch_homing_orb` | Table `D_80116410` (80116410): `Stg_homing_orb_init`, `Stg_homing_orb_grow`, `Stg_homing_orb_fly`, `Stg_homing_orb_fade`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0a 0x801127C0` | `St0a_dispatch_enemy_shot` | Table `D_80116544` (80116544): `Stg_enemy_shot_init`, `Stg_enemy_shot_fly_aimed`, `Stg_enemy_shot_fly_kind1`, `Stg_enemy_shot_fly_kind2`, `Stg_enemy_shot_release`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0a 0x80113D54` | `St0a_dispatch_sprite_fx` | Table `D_80116580` (80116580): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0b 0x8010CC58` | `St0b_dispatch_lake_multipart_companion` | Table `D_8011B42C` (8011B42C): `St0b_init_lake_multipart_companion`, `St0b_step_lake_multipart_companion`, `St0b_defer_record_3C0_free_CEA0`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0b 0x8010FA3C` | `St0b_dispatch_homing_orb` | Table `D_8011B658` (8011B658): `Stg_homing_orb_init`, `Stg_homing_orb_grow`, `Stg_homing_orb_fly`, `Stg_homing_orb_fade`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0b 0x801116E0` | `St0b_dispatch_slot0_follower` | Table `D_8011B76C` (8011B76C): `Stg_follow_slot0_init`, `Stg_follow_slot0_step`, `Stg_follow_slot0_jitter_step`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0b 0x80114324` | `St0b_dispatch_sprite_fx` | Table `D_8011BCBC` (8011BCBC): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0b 0x801147FC` | `St0b_dispatch_matrix_effect` | Table `D_8011BD50` (8011BD50): `St0b_init_matrix_effect`, `St0b_step_fading_matrix_effect`, `St0b_defer_record_48_free_4B24`, `St0b_step_timed_matrix_spin`, `St0b_step_spinning_matrix_effect`, `St0b_step_grey_fade_out_effect`, `St0b_defer_record_48_free_4E3C`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0b 0x801154F4` | `St0b_dispatch_spiral_emitter` | Table `D_8011BE54` (8011BE54): `Stg_slot_emitter_init`, `Stg_slot_emitter_spiral_step`, `St0b_defer_record_48_free_5760`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0b 0x801159EC` | `St0b_dispatch_spread_emitter` | Table `D_8011BE60` (8011BE60): `Stg_slot_emitter_init`, `Stg_slot_emitter_spread_step`, `St0b_defer_record_48_free_5760`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0b 0x80115E60` | `St0b_dispatch_single_emitter` | Table `D_8011BE6C` (8011BE6C): `Stg_slot_emitter_init`, `Stg_slot_emitter_single_step`, `St0b_defer_record_48_free_5760`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0b 0x80116134` | `St0b_dispatch_phased_sprite_fx` | Table `D_8011BE94` (8011BE94): `St0b_start_phased_sprite_fx`, `St0b_age_phased_sprite_fx`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0b 0x801166EC` | `St0b_dispatch_lake_boat_encounter` | Table `D_8011C16C` (8011C16C): `Stg_setup_lake_boat_encounter`, `Stg_lake_step_run`, `St0b_defer_record_24_free_6A68`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0b 0x80117ED0` | `St0b_dispatch_vram_strips` | Table `D_8011C404` (8011C404): `St0b_init_vram_strip_scroll`, `Stg_scroll_vram_strips`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0c 0x8010B028` | `St0c_dispatch_sprite_fx` | Table `D_8010D808` (8010D808): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0d 0x80109BB0` | `St0d_dispatch_animation_preview` | Table `D_8010E4D4` (8010E4D4): `St0d_animation_preview_init`, `St0d_animation_preview_step`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0d 0x8010B010` | `St0d_dispatch_spiral_emitter` | Table `D_801124CC` (801124CC): `Stg_slot_emitter_init`, `Stg_slot_emitter_spiral_step`, `St0d_defer_record_48_free_B27C`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0d 0x8010B508` | `St0d_dispatch_spread_emitter` | Table `D_801124D8` (801124D8): `Stg_slot_emitter_init`, `Stg_slot_emitter_spread_step`, `St0d_defer_record_48_free_B27C`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0e 0x80105FF4` | `St0e_dispatch_leaper` | Table `D_801103FC` (801103FC): `Stg_leaper_init`, `Stg_leaper_frame_update`, `St0e_defer_record_10C_free_6E34`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0e 0x80107C58` | `St0e_dispatch_cardon_hit_reaction_markers` | Table `D_801104D4` (801104D4): `St0e_init_hurtable_marker_object`, `Stg_step_cardon_hit_reaction_and_markers`, `St0e_defer_record_3C0_free_8084`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0e 0x801085D4` | `St0e_dispatch_cardon_burst_actor` | Table `D_80110508` (80110508): `St0e_init_cardon_burst_actor`, `Stg_step_cardon_burst_actor`, `St0e_defer_record_10C_free_8C94`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0e 0x80109058` | `St0e_dispatch_watch` | Table `D_80110538` (80110538): `Stg_watch_init`, `Stg_watch_update`, `Stg_watch_spawn_list`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0e 0x80109AE8` | `St0e_dispatch_spinning_object` | Table `D_801105D4` (801105D4): `Stg_spin_object_init`, `Stg_spin_object_turn_step`, `Stg_spin_object_release`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0e 0x80109DB0` | `St0e_dispatch_entry_object` | Table `D_80110624` (80110624): `Stg_init_entry_object`, `Stg_entry_object_step`, `St0e_defer_classE0_free_A284`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0e 0x8010AC74` | `St0e_dispatch_burst_object` | Table `D_80110648` (80110648): `Stg_burst_object_init`, `Stg_dispatch_held_burst_phase`, `St0e_defer_classE0_free_AD84`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0e 0x8010B164` | `St0e_dispatch_burst_object_b` | Table `D_80110648` (80110648): `Stg_burst_object_init`, `Stg_dispatch_held_burst_phase`, `St0e_defer_classE0_free_AD84`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0e 0x8010BCA0` | `St0e_dispatch_eighth_scale_actor` | Table `D_801106B0` (801106B0): `St0e_init_eighth_scale_actor`, `St0e_step_eighth_scale_actor`, `St0e_defer_classE0_free_BE04`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0e 0x8010DE08` | `St0e_dispatch_sparks` | Table `D_80110C10` (80110C10): `Stg_fx_sparks_init`, `Stg_fx_sparks_update`, `St0e_defer_record_48_free_E2B4`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0e 0x8010E3CC` | `St0e_dispatch_vram_strip_scroll` | Table `D_80110C58` (80110C58): `Stg_vram_strip_scroll_init`, `Stg_vram_strip_scroll`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0e 0x8010E7BC` | `St0e_dispatch_zone_prompt` | Table `D_80110C60` (80110C60): `St0e_init_prompt_zone_trigger`, `St0e_dispatch_zone_prompt_phase`, `St0e_defer_record_24_free_E880`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st10 0x80104D48` | `St10_dispatch_watcher` | Table `D_8011465C` (8011465C): `Stg_watcher_init`, `Stg_watcher_frame_update`, `St10_defer_record_3C0_free_5068`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st10 0x8010EB28` | `St10_dispatch_sprite_fx` | Table `D_80114A80` (80114A80): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st11 0x80107EBC` | `St11_dispatch_sprite_fx` | Table `D_8010E138` (8010E138): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st11 0x80109050` | `St11_dispatch_vram_strip_scroll` | Table `D_8010E26C` (8010E26C): `Stg_vram_strip_scroll_init`, `Stg_vram_strip_scroll`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st13 0x80100B70` | `St13_dispatch_actor_chaser` | Table `D_80117500` (80117500): `Stg_actor_chaser_init`, `Stg_actor_chaser_frame_update`, `St13_defer_class40_free_1D1C`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st13 0x80101D3C` | `St13_dispatch_spark_emitter` | Table `D_80117540` (80117540): `Stg_spark_emitter_init`, `Stg_spark_emitter_spawn_step`, `Stg_spark_emitter_release_when_idle`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st13 0x80102E04` | `St13_dispatch_enemy_shot` | Table `D_80117590` (80117590): `Stg_enemy_shot_init`, `Stg_enemy_shot_fly_aimed`, `Stg_enemy_shot_fly_kind1`, `Stg_enemy_shot_fly_kind2`, `Stg_enemy_shot_release`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st13 0x801037B8` | `St13_dispatch_leaper` | Table `D_801175AC` (801175AC): `Stg_leaper_init`, `Stg_leaper_frame_update`, `St13_defer_record_10C_free_45F8`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st13 0x80104618` | `St13_dispatch_sprite_fx` | Table `D_80117630` (80117630): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st13 0x80104B2C` | `St13_dispatch_wandering_spark` | Table `D_80117664` (80117664): `Stg_fx_spark_init`, `Stg_spark_wander_step`, `Stg_spark_release_from_emitter`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st13 0x80104F54` | `St13_dispatch_watch` | Table `D_80117670` (80117670): `Stg_watch_init`, `Stg_watch_update`, `Stg_watch_spawn_list`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st13 0x80105A20` | `St13_dispatch_entry_object` | Table `D_80117740` (80117740): `Stg_init_entry_object`, `Stg_entry_object_step`, `St13_defer_classE0_free_5EF4`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st13 0x801068E4` | `St13_dispatch_burst_object` | Table `D_80117764` (80117764): `Stg_burst_object_init`, `Stg_dispatch_held_burst_phase`, `St13_defer_classE0_free_69F4`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st13 0x80106DD4` | `St13_dispatch_burst_object_b` | Table `D_80117764` (80117764): `Stg_burst_object_init`, `Stg_dispatch_held_burst_phase`, `St13_defer_classE0_free_69F4`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st13 0x80107DA0` | `St13_dispatch_player_area_trigger_states` | Table `D_80117838` (80117838): `St13_find_player_area_trigger`, `St13_dispatch_player_area_trigger`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st13 0x80114620` | `St13_dispatch_five_tile_animation` | Table `D_80118C34` (80118C34): `Stg_five_tile_anim_init`, `Stg_five_tile_anim_step`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st13 0x80114960` | `St13_dispatch_life_refill` | Table `D_80118C3C` (80118C3C): `Stg_set_mode_1`, `Stg_life_refill_wait_flag`, `Stg_life_refill_run`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st13 0x80114B8C` | `St13_dispatch_boss_trio_controller` | Table `D_80118C48` (80118C48): `St13_spawn_boss_actor_trio`, `St13_dispatch_boss_trio_controller_phase`, `St13_defer_record_24_free_50D4`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st14 0x80101198` | `St14_dispatch_watch` | Table `D_80115414` (80115414): `Stg_watch_init`, `Stg_watch_update`, `Stg_watch_spawn_list`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st14 0x80101C28` | `St14_dispatch_spinning_object` | Table `D_801154B0` (801154B0): `Stg_spin_object_init`, `Stg_spin_object_turn_step`, `Stg_spin_object_release`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st14 0x80101EF0` | `St14_dispatch_entry_object` | Table `D_80115500` (80115500): `Stg_init_entry_object`, `Stg_entry_object_step`, `St14_defer_classE0_free_23C4`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st14 0x80102DB4` | `St14_dispatch_burst_object` | Table `D_80115524` (80115524): `Stg_burst_object_init`, `Stg_dispatch_held_burst_phase`, `St14_defer_classE0_free_2EC4`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st14 0x801032A4` | `St14_dispatch_burst_object_b` | Table `D_80115524` (80115524): `Stg_burst_object_init`, `Stg_dispatch_held_burst_phase`, `St14_defer_classE0_free_2EC4`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st14 0x80104EDC` | `St14_dispatch_sprite_fx` | Table `D_801159E0` (801159E0): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st14 0x801053B4` | `St14_dispatch_growing_fading_effect` | Table `D_80115A58` (80115A58): `St14_init_growing_fading_effect`, `St14_step_growing_fading_effect`, `St14_defer_record_48_free_583C`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st14 0x8010585C` | `St14_dispatch_sparks` | Table `D_80115A74` (80115A74): `Stg_fx_sparks_init`, `Stg_fx_sparks_update`, `St14_defer_record_48_free_5D08`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st14 0x8010E9DC` | `St14_dispatch_boss_combat` | Table `D_80115DB0` (80115DB0): `St14_boss_init_combat`, `St14_boss_step_combat`, `St14_boss_finish_and_set_flag_50`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st14 0x80110934` | `St14_dispatch_enemy_shot` | Table `D_80115E74` (80115E74): `Stg_enemy_shot_init`, `Stg_enemy_shot_fly_aimed`, `Stg_enemy_shot_fly_kind1`, `Stg_enemy_shot_fly_kind2`, `Stg_enemy_shot_release`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st14 0x80111FB8` | `St14_dispatch_expanding_fading_effect` | Table `D_80115ED8` (80115ED8): `St14_init_expanding_effect`, `St14_step_expanding_fading_effect`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st14 0x80112810` | `St14_dispatch_vram_strip_scroll` | Table `D_801161EC` (801161EC): `Stg_vram_strip_scroll_init`, `Stg_vram_strip_scroll`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st14 0x80112C00` | `St14_dispatch_lake_message` | Table `D_801161F4` (801161F4): `St14_init_zone_mask_from_flags`, `St14_dispatch_lake_message_phase`, `St14_defer_record_24_free_2DAC`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st17 0x8010534C` | `St17_dispatch_particle` | Table `D_8011B0AC` (8011B0AC): `Stg_particle_start`, `Stg_particle_fade_step`, `St17_defer_record_48_free_532C`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st17 0x8010A4F4` | `St17_dispatch_group_orbit_actor` | Table `D_8011BCD4` (8011BCD4): `St17_init_group_orbit_actor`, `St17_step_orbit_actor`, `St17_step_cursor_effect_group_and_anim`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st17 0x80110C7C` | `St17_dispatch_homing_orb` | Table `D_8011C128` (8011C128): `Stg_homing_orb_init`, `Stg_homing_orb_grow`, `Stg_homing_orb_fly`, `Stg_homing_orb_fade`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st17 0x80113858` | `St17_dispatch_screen_flash` | Table `D_8011C290` (8011C290): `St17_init_type_1A_screen_flash`, `St17_wait_for_screen_flash`, `St17_step_screen_flash`, `St17_step_screen_flash_frames`, `St17_screen_flash_countdown_free`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st17 0x80113BE0` | `St17_dispatch_timed_sphere_effect` | Table `D_8011C2B0` (8011C2B0): `St17_init_timed_sphere_effect`, `St17_activate_delayed_random_effect`, `St17_step_sphere_effect_expansion`, `St17_step_sphere_effect_release`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st17 0x80114D94` | `St17_dispatch_entry_variant` | Table `D_8011C620` (8011C620): `St17_select_entry_variant_and_dispatch`, `Stg_dispatch_subtype_c`, `St17_show_message_10_then_play_sound_182`, `St17_defer_record_24_free_5014`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st19 0x8010A0BC` | `St19_dispatch_homing_orb` | Table `D_80118094` (80118094): `Stg_homing_orb_init`, `Stg_homing_orb_grow`, `Stg_homing_orb_fly`, `Stg_homing_orb_fade`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st19 0x8010F5EC` | `St19_dispatch_sprite_fx` | Table `D_80118348` (80118348): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st19 0x8010FB00` | `St19_dispatch_timed_sparks` | Table `D_80118488` (80118488): `St19_init_spark_phase_table`, `St19_sparks_wait_scene_byte`, `St19_step_timed_sparks`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st19 0x8010FE88` | `St19_dispatch_scene_key_model` | Table `D_80118494` (80118494): `St19_init_table_model`, `St19_table_model_wait_scene_key_then_step_2`, `St19_table_model_release_at_scene_key`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x80116744` | `St1a_dispatch_actor_chaser` | Table `D_80132AD4` (80132AD4): `Stg_actor_chaser_init`, `Stg_actor_chaser_frame_update`, `St1a_defer_class40_free_78F0`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x8011FA80` | `St1a_dispatch_spark_emitter` | Table `D_80133084` (80133084): `Stg_spark_emitter_init`, `Stg_spark_emitter_spawn_step`, `Stg_spark_emitter_release_when_idle`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x8011FCA4` | `St1a_dispatch_enemy_shot` | Table `D_80133090` (80133090): `Stg_enemy_shot_init`, `Stg_enemy_shot_fly_aimed`, `Stg_enemy_shot_fly_kind1`, `Stg_enemy_shot_fly_kind2`, `Stg_enemy_shot_release`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x80120FEC` | `St1a_dispatch_owner_aimed_mover` | Table `D_801330DC` (801330DC): `MainGate_init_owner_aimed_mover`, `MainGate_step_owner_aimed_mover`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x8012192C` | `St1a_dispatch_velocity_trail` | Table `D_8013310C` (8013310C): `Stg_init_scaled_motion`, `Stg_step_scaled_motion`, `St1a_step_spinning_fade`, `MainGate_step_velocity_trail_until_probe`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x8012222C` | `St1a_dispatch_carried_shot_effect` | Table `D_80133134` (80133134): `St1a_init_carrier_attachment`, `St1a_step_carried_shot`, `Stg_advance_record_state`, `Stg_advance_record_state_b`, `Stg_advance_record_state_c`, `Stg_homing_trail_step`, `St1a_spawn_heading_effects_and_fade`, `St1a_step_flash_fade_out`, `St1a_step_kind_FE_count_up`, `Stg_colour_fade_step`, `Stg_colour_fade_step_alt`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x80124024` | `St1a_dispatch_watch` | Table `D_801331A8` (801331A8): `Stg_watch_init`, `Stg_watch_update`, `Stg_watch_spawn_list`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x801284A4` | `St1a_dispatch_sprite_fx` | Table `D_80138CC8` (80138CC8): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x801289B8` | `St1a_dispatch_wandering_spark` | Table `D_80138CFC` (80138CFC): `Stg_fx_spark_init`, `Stg_spark_wander_step`, `Stg_spark_release_from_emitter`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x80128DE0` | `St1a_dispatch_sparks` | Table `D_80138D18` (80138D18): `Stg_fx_sparks_init`, `Stg_fx_sparks_update`, `St1a_defer_record_48_free_928C`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x801293E0` | `St1a_dispatch_offset_sprite` | Table `D_80138D88` (80138D88): `MainGate_init_offset_sprite`, `MainGate_step_offset_sprite_frames`, `St1a_defer_record_48_free_95A0`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x801295C0` | `St1a_dispatch_timed_panel_effect` | Table `D_80138D94` (80138D94): `MainGate_init_timed_panel_effect`, `MainGate_wait_for_panel_motion`, `MainGate_step_panel_row_motion`, `St1a_defer_record_48_free_96F4`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x80129810` | `St1a_dispatch_owner_sprite` | Table `D_80138DA4` (80138DA4): `MainGate_init_owner_sprite`, `MainGate_loop_owner_sprite_frames`, `St1a_defer_record_48_free_9A04`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x8012A0DC` | `St1a_dispatch_indexed_near_effect` | Table `D_80138EE8` (80138EE8): `MainGate_init_indexed_near_effect`, `MainGate_step_indexed_near_effect`, `St1a_defer_record_48_free_A6D4`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x8012A6F4` | `St1a_dispatch_effect_texture_frame` | Table `D_80138F3C` (80138F3C): `MainGate_init_effect_texture_frame`, `MainGate_advance_effect_texture_frame`, `St1a_defer_record_48_free_A964`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x8012B4FC` | `St1a_dispatch_animation` | Table `D_801396BC` (801396BC): `Stg_anim_start`, `Stg_anim_update`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x8012B8E4` | `St1a_dispatch_subtype_i` | Table `D_801396C4` (801396C4): `Stg_dispatch_subtype_i`, `St1a_defer_record_24_free_B95C`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1b 0x8010BE80` | `St1b_dispatch_five_tile_animation` | Table `D_80113E48` (80113E48): `Stg_five_tile_anim_init`, `Stg_five_tile_anim_step`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1b 0x8010C1C0` | `St1b_dispatch_life_refill` | Table `D_80113E50` (80113E50): `Stg_set_mode_1`, `Stg_life_refill_wait_flag`, `Stg_life_refill_run`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1d 0x8010FEBC` | `St1d_dispatch_enemy_shot` | Table `D_80114F08` (80114F08): `Stg_enemy_shot_init`, `Stg_enemy_shot_fly_aimed`, `Stg_enemy_shot_fly_kind1`, `Stg_enemy_shot_fly_kind2`, `Stg_enemy_shot_release`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1d 0x80110870` | `St1d_dispatch_watch` | Table `D_80114F24` (80114F24): `Stg_watch_init`, `Stg_watch_update`, `Stg_watch_spawn_list`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1d 0x80112258` | `St1d_dispatch_sprite_fx` | Table `D_801152A0` (801152A0): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1d 0x80112B18` | `St1d_dispatch_subtype` | Table `D_80115584` (80115584): `Stg_dispatch_subtype`, `St1d_defer_record_24_free_2B90`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1e 0x80102F68` | `St1e_dispatch_sprite_scroll` | Table `D_801058DC` (801058DC): `Stg_init_sprite_scroll`, `Stg_scroll_sprite_list`, `Stg_finish_sprite_scroll`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |

### m7-stgfam5plus6 r1: actor-loops

Individual census/table proposals, applied after exact-section ruling-23 and BASE lint checks. All C bodies retain their tiers and forms. Table entries below are the behaviour evidence.

| Unit and address | Name | Source and behaviour |
| --- | --- | --- |
| `st1b 0x801065AC` | `St1b_step_scene_cue_actor` | At f08 zero calls `Flutter_init_actor_model_a`; every frame calls `Flutter_step_scene_actor_cue` and `func_8002C8CC(record,0x32,0x2AB,0)`. Name describes the complete actor loop, not a new model semantic. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1b 0x80106DBC` | `St1b_step_animated_actor_model` | At f08 zero calls `Flutter_init_actor_model_b`; every frame calls `Stg_actor_run_step_and_animate_c` and `func_8002C8CC(record,0x32,0x2AB,0)`. Name describes the complete actor loop, not a new model semantic. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1b 0x80108D3C` | `St1b_step_vertex_cue_actor` | At f08 zero calls `Flutter_init_actor_vertex_cues`; every frame calls `Stg_step_scheduled_animation` and `func_8002C8CC(record,0x32,0x2AB,0)`. Name describes the complete actor loop, not a new model semantic. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1e 0x80102708` | `St1e_step_vertex_schedule_actor` | At f08 zero calls `Stg_init_vertex_schedules_a`; every frame calls `Stg_step_scheduled_animation` and `func_8002C8CC(record,0x32,0x2AB,0)`. Name describes the complete actor loop, not a new model semantic. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |

### m7-stgfam5plus6 r1: sprite-countdown

Individual census/table proposals, applied after exact-section ruling-23 and BASE lint checks. All C bodies retain their tiers and forms. Table entries below are the behaviour evidence.

| Unit and address | Name | Source and behaviour |
| --- | --- | --- |
| `st1a 0x80129B7C` | `MainGate_count_down_camera_offset_sprite` | Calls MainGate_place_camera_offset_sprite each frame, subtracts 2 from f0B and releases the sprite when zero. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x80129E68` | `MainGate_count_down_owner_orbit_sprite` | Calls Stg_place_owner_orbit_sprite each frame, subtracts 2 from f0B and releases the sprite when zero. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |

### m7-stgfam5plus6 r1: forward-wrapper

Individual census/table proposals, applied after exact-section ruling-23 and BASE lint checks. All C bodies retain their tiers and forms. Table entries below are the behaviour evidence.

| Unit and address | Name | Source and behaviour |
| --- | --- | --- |
| `st0e 0x801085B4` | `St0e_run_cardon_hit_reaction_markers` | One-call forwarding wrapper of the table-backed Cardon hit-reaction/marker dispatcher at 0x80107C58. The callee's named handlers establish its individual subject after item 3. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |

### m7-stgfam5plus6 r1: dispatch-followup

Individual census/table proposals, applied after exact-section ruling-23 and BASE lint checks. All C bodies retain their tiers and forms. Table entries below are the behaviour evidence.

| Unit and address | Name | Source and behaviour |
| --- | --- | --- |
| `st1a 0x80129A24` | `St1a_dispatch_camera_offset_sprite` | Table `D_80138DB0` (80138DB0): `MainGate_init_camera_offset_sprite`, `MainGate_follow_owner_camera_offset_sprite`, `MainGate_count_down_camera_offset_sprite`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1a 0x80129D28` | `St1a_dispatch_owner_orbit_sprite` | Table `D_80138DBC` (80138DBC): `MainGate_init_owner_orbit_sprite`, `MainGate_step_owner_orbit_sprite`, `MainGate_count_down_owner_orbit_sprite`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |

## m7-namepass2 r1

49 MATCHING definitions (400 linked bytes). See the [per-address evidence](../naming/st1a.md#m7-namepass2-r1).
Prior stage-family proposal addresses were checked against the merged symbol configuration.

## m7-namepass7 r1

- `Stg_step_near_actor_mode_07_idle` → `Stg_idle_chase_actor_7` at 0x8010E5D8. D_80131E5C[7] returns immediately. Its table shares [3] Stg_actor_chase_until_dash_range, [5] Stg_actor_back_off_facing_player with st09 D_8011E0B4.

## m7-namepass9 r1

- 101 st1a overlay globals named from their readers (round 3, data): the six scratchpad tables, the Stg_entry_setup and area data (the st14..st17 roles), the eleven near-actor family tables (the st03..st05 roles, namepass11), St1a_anim_scripts/St1a_anim_handlers (the st02..st17 role), and 76 st1a handler tables whose slots are named handlers (`St1a_<role>_states` for an f08 index, `_phases`/`_modes` for f09, `_subtypes`/`_kinds`/`_variants` for an f3/f03 index; the chase, wandering, squash and watch tables follow the namepass8 st14 spellings). Rows: [st1a](../naming/st1a.md#m7-namepass9-r1). No codegen change.
- `include/ovl/st1a_decls.h` takes the new names by hand (tools/rename.py lists it for review only). Not changed: the comment of `StgFnRec3` in `include/ovl/stgrec.h` still names `D_80132200` (now St1a_scripted_text_actor_states) by address; that header is under a live namepass8 claim, so it is a proposal for its owner.
- Not named: the script-pointer and sequence-pair lists (D_8012F74C, D_8012F794, D_8012FF0C, D_8012FF50, D_801314EC, D_8013154C, D_801320F0, D_80132100, D_80132164, D_801321B8, D_8013231C, D_8013258C .. D_80132D64 and the track lists D_80132B2C/D_80132BAC), the two-level D_80132370, D_8012CF28 (rows passed to Map_overlay_select_stage_row), D_8012E4CC, D_8012D62C, D_80131634 and D_801393A0: no reader names their entries.
- Each family data name of this task carries the unit prefix (`St1a_X`, where other overlays use or would use `Stg_X`): the PC build links all overlay data into one symbol set (tools/pc/gen_syms.py refuses a name at two addresses), so an overlay data name must be unique. The `Stg_` family data names of the parallel namepass8 (st14..st17) and namepass11 (st03..st05) tasks collide the same way (for the orchestrator).

## m7-namepass15 r1

One name stem per stage-shared role across st00..st1e (data `St<NN>_<stem>`). Rows: [docs/naming/st1a.md](../naming/st1a.md#m7-namepass15-r1).

- `St1a_wandering_actor_states` -> `St1a_actor_frame_handlers` (role `actor_frame_handlers`; identifier-only).
- `D_80131B14` -> `St1a_near_walk_speeds` (role `near_walk_speeds`; identifier-only).
- `D_80131BD0` -> `St1a_idle_wait_delays` (role `idle_wait_delays`; identifier-only).
- `St1a_interactive_actor_kinds` -> `St1a_actor_slot_handlers` (role `actor_slot_handlers`; identifier-only).
- `St1a_sprite_fx_states` -> `St1a_sprite_fx_handlers` (role `sprite_fx_handlers`; identifier-only).
- `D_8013975C` -> `St1a_watch_spawn_pairs` (role `watch_spawn_pairs`; identifier-only).
- `St1a_interactive_object_states` -> `St1a_interactive_object_handlers` (role `interactive_object_handlers`; identifier-only).
- `St1a_watch_states` -> `St1a_watch_handlers` (role `watch_handlers`; identifier-only).
- `St1a_enemy_shot_states` -> `St1a_enemy_shot_handlers` (role `enemy_shot_handlers`; identifier-only).
- `D_80131628` -> `St1a_turn_choice_weights` (role `turn_choice_weights`; identifier-only).
- `St1a_wandering_actor_modes` -> `St1a_actor_mode_handlers` (role `actor_mode_handlers`; identifier-only).
- `St1a_hoverer_states` -> `St1a_hoverer_handlers` (role `hoverer_handlers`; identifier-only).
- `St1a_hoverer_modes` -> `St1a_hoverer_mode_handlers` (role `hoverer_mode_handlers`; identifier-only).
- `St1a_spark_emitter_states` -> `St1a_spark_emitter_handlers` (role `spark_emitter_handlers`; identifier-only).
- `St1a_wandering_spark_states` -> `St1a_wandering_spark_handlers` (role `wandering_spark_handlers`; identifier-only).
- `D_80131F44` -> `St1a_gunner_burst_point_indices` (role `gunner_burst_point_indices`; identifier-only).
- `D_80131F54` -> `St1a_burst_heading_offsets` (role `burst_heading_offsets`; identifier-only).
- `St1a_gunner_phases` -> `St1a_gunner_mode_handlers` (role `gunner_mode_handlers`; identifier-only).
- `St1a_gunner_states` -> `St1a_gunner_handlers` (role `gunner_handlers`; identifier-only).

## m7-namepass21 r1

Identifier-only data names; types, access forms and codegen comments retained. Evidence: [name rows](../naming/st1a.md#m7-namepass21-r1).

- `D_8012E4CC` -> `St1a_entry_scratchpad50_words`: Entry-indexed word copied to scratchpad 0x50; no stronger interpretation claimed. Existing pointer forms are retained.
- `D_8012CF28` -> `St1a_entry_map_rows`: Entry-indexed word passed to Map_overlay_select_stage_row.

## m7-namepass27 r1

Group C round 3, data first (st12-st1e, support, SHL, LOGO): 85 identifier-only data names, all `make check` byte-identical.
Evidence per name (the selecting or reading function with file:line, and the word kinds of the linked image up to the next symbol):
`docs/naming/<unit>.md`, section `m7-namepass27 r1`, in st12 (5), st13 (5), st16 (6), st17 (25), st19 (12), st1a (32).
- Script tables named after their selector (the function that stores entry [index] as a cursor's script address):
  `St<NN>_first_script_cursor_scripts[_b..]` / `_second_..` (`Stg_start_first/second_script_cursor[_b..]`, st16, st17, st19, st1a),
  `St17_text_pair_first/second_scripts[_b, _c]` (`St17_text_pair_select_*`), `St<NN>_sequence_pair_first/second_scripts[_suffix]`
  (`Stg_sequence_pair_select_*`, st17, st1a), `St1a_script_track_0/1_scripts_a/_b` (`St1a_start_script_track_*`),
  `St<NN>_script_pair_first/second_scripts` and `St<NN>_halfword_script_pair_scripts` (`Stg_select_script_pair`,
  `Stg_select_halfword_script_pair`, st17, st19). The suffix is the selector's. Every word of each table is an address in its overlay.
  Earlier skips of these lists (m7-namepass9 r1 for st1a, the st19 naming pass: "no reader names their entries") are answered: the
  names give each table's role from its selector, not its entries, as namepass19 did for `St00_sequence_a_scripts`.
- st1a `St1a_choose_next_state`'s five-byte banks: `St1a_next_state_weights_a`/`_b`/`_b_alt`, `St1a_next_state_live_weights`,
  `St1a_next_state_codes` (structural names: the f6E/fB0 condition is not named).
- `Stg_wander_pick`'s five 16-byte rows in st12, st13, st19, st1a, on the namepass20 stems (`wander_action_choices`,
  `wander_kind_2A_action_choices`, `wander_fast_walk_choices`, `wander_kind_2A_fast_walk_choices`, `wander_delays`).
- No function renamed; no cross-group family touched (data names are per overlay). Support, SHL and LOGO: no data named this round.

## m7-fablepass11 r1 (2026-12-05): `St1a_choose_next_state` MATCHING (F224)

- Name, parameter and locals kept (`choice`, `weights`, `weightSum`, `prefixWeight`, `weightIndex`, `stateIndex`): they already
  say what the code does. The f6E/fB0 pair stays unnamed (life against its half is the reading, not attested), so the bank
  names stay structural (`_a`, `_b`, `_b_alt`).
- The comment now says why `choice->flags &= ~0x40` is written in both arms of the life choice ([M15]).
- The five data rows' "The function is FUNCTIONAL" notes brought up to date.
## m7-namepass43 r1

Leftover `D_` data of st1a and st00, identifier-only, byte-identical; evidence per name (reader with file:line):
[st1a rows](../naming/st1a.md#m7-namepass43-r1), [st00 rows](../naming/st00.md#m7-namepass43-r1). st1a: 101 names, st00: 56 (48 + a second round of 8).
- st1a scene data, named after the function that installs it (the pattern of `St17_scene_03_*` and `St00_title_*`): camera scripts stored in
  `D_800BC7F0` → `St1a_<scene>_camera_commands`, cue tables stored as the controller's cue table → `St1a_<scene>_scene_cues`
  (`_after_load_cues` once `Cd_is_reading()`), `Scene_spawn_record` rows → `St1a_<scene>[_cue_NN]_spawn_record[s]`, for the
  area-1 intro, the arena intro, the title sequence and the finale.
- st1a bss: the scene's tile and saved IDX halfword, the arena and title flag bytes (masks as read; no meaning claimed), the screen fade
  counter, and the two sequence-pair cursor blocks (0x80139700, 0x80139714) on the field layout of `St17_sequence_pair_*_2B88`.
- Family copies (identical-asm `Stg_*` functions already named in other overlays) take the other overlays' stems: the near-actor, hop,
  take-hit, watch, spawn-pass, interactive-object, actor4e0, launched-shape, sprite-fx, anim-palette, kind-handler and entry-setup tables.
- Not named (st1a): `D_80131B84` (`Stg_near_actor_init` +0x10; unnamed in all 18 copies), `D_8013974C`/`50`/`54`/`58` (`Stg_watch_update`'s
  previous copies of four unnamed main words), `D_8012D624`/`D_8012D62C`/`D_8012D640` and `D_80122B88`/`D_80122B94` (named only in comments; no C
  reader). Every `D_` used in `foe_combat.c`, `boss_and_shots.c`, `effects.c` was skipped (fablepass11/12 claim those files).
- Not named (st00): the +0x78 words of `St00_matrix_actor_setup`, `Stg_two_child_actor_init`, `Stg_actor4e0_init`, `Stg_child_actor_init`
  (comments call one a state handler row; no family name), the ruin object's +0x10 words (class E0, the reach-box reader is proven for
  class 0x20 only), `Stg_dispatch_state*` tables, `Stg_child_actor_step` and `Stg_shootable_object_*` words, the
  title, effect and sprite-sequence data, `D_8011CF2C` (the word script 1 switches to): no reader names their role yet.

## m7-astramax2 r1

`St1a_step_spinning_fade` at `0x80121ED4` is slot 2 of `St1a_velocity_trail_states` at `0x8013310C`. The promotion keeps the identifier applied by m7-stgfn1. The full-width `nextYaw` holds `f09 + 1` until the store to the yaw byte `f09`, which supplies the angle to `RotMatrixY`. The signed halfword `nextSize` takes `f6E - 0x200` before the value is clamped to 0 through 0x1000 and passed as the Y scale. For kind zero the draw depth at +0xAE falls by 0x80. The fade reloads the size after `ScaleMatrix` and packs the resulting shade into the color at +0xB4.

## m7-trynow1 r1

`Stg_actor_init` (`ground_actors.c`, slot 0 of `St1a_chase_actor_states`) is MATCHING. Its name stands (the st09/st14 twins share it). The
naming pass adds two file-local types. `StgHitLanes` is a halfword and two bytes on a word boundary: the hit lanes at 0x368
(`f368`/`f36A`/`f36B`, read as one word by `Stg_take_hit_stun_threshold`) and the heading lanes at 0x36C (`f36C`/`f36E`/`f36F`).
`StgActorInitView` is the function's view of the record to 0x370: `chase_result` at 0x358 (`StgChase348.hit`, stored by
`Stg_actor_update`) and `ground_flags` at 0x35C (built by `Stg_ground_check_flags`). Locals: `view`, `cleared`, `descriptor` (the type
record), `life` (its byte +8), `type_flags`, `scale`. Not added to `docs/naming/st1a.md`: swfix's live m7-subrec98 row claims that file.

## m7-gname11 r1

Named 37 st1a globals used by the texture frame, spark, owner sprite, indexed effect, orbit and scaled fade routines.
The ground probe uses the st13 stem. The two texture variants retain separate names for each field of their six-byte frames.
In st00, named 11 globals for the ruin model pulse and shootable object effects. The saved model bytes keep their separate
halfword-spaced addresses. See the four batches in [st00](../naming/st00.md) and [st1a](../naming/st1a.md) for each use.

## m7-frenb1 r1 (row P1)

Field rename batch 1, row P1 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 5 member(s) of `TitleCtl` renamed with the NAMEABLE map only (sites from a scoped `tools/rename.py field --dry-run` per type copy at 56f6c227be). Retype (plan 2 row P1, decided YES): TitleCtl, StgHdlRec, StgStepHdl and StgOwnerRec become typedefs of SceneRec, now in include/scenerec.h; SceneRec's f24/f28[15] become u32 slots[16] (Scene_slot_actors); TitleCtl obj/f28/f2C/obj2/f34..f50/f60 and StgHdlRec link30 are slots[N], TitleCtl cb is fA4, StgHdlRec countdown is f0C, StgStepHdl f04 is state, StgOwnerRec f7/f8/f9 are f07/f08/f09; st17's byte write to SceneRec's old word f04 (byte 3) is f07. Member renames forced by the merge, not counted as renames. No PS1 byte changes.

## m7-frenb1 r1 (row 1a)

Field rename batch 1, row 1a of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 89 member(s) of `MainGateOpeningCtl`, `MainGateTitleActor`, `St1aCarriedShot`, `Stg1aActorTail`, `StgAnimCursorBlock`, `StgBobSub`, `StgChaseShot`, `StgChaseSub`, `StgFoeFlags`, `StgFoeInit`, `StgFxA118`, `StgHalSub`, `StgHitTail`, `StgHopSub`, `StgMsgIn`, `StgRecFade`, `StgRecSlots`, `StgSub440C`, `StgTail440B`, `StgTail440C`, `StgTmr` renamed with the NAMEABLE map only (sites from a scoped `tools/rename.py field --dry-run` per type copy at 56f6c227be). No PS1 byte changes.

## m7-frenb3 r1 (row 13)

Field rename batch 3, row 13 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 32 member(s) of `StgFxSpark`, `StgFxSparkInit`, `StgFxSparkTail` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/st1a.md`). No PS1 byte changes.

## m7-frenb3 r1 (row R4)

Field rename batch 3, row R4 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 10 member(s) of `StgScriptCur` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/st1a.md`). No PS1 byte changes.

## m7-frenb3 r1 (row R4F+)

Field rename batch 3, row R4F+ of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 19 member(s) of `SeqPair`, `StgInit` (StgInitA/B are its typedef aliases) renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/st1a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row h1D)

Field rename batch 4, row h1D of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `StgActTail` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hMG)

Field rename batch 4, row hMG of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 22 member(s) of `StgEffObj`, `StgFoeSub`, `StgSub440`, `StgSubBC` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row X)

Field rename batch 4, row X of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 6 member(s) of `StgHitSub` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSTG)

Field rename batch 4, row hSTG of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `StgBox318`, `StgMove` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hFX)

Field rename batch 4, row hFX of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 4 member(s) of `StgFx` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hTAIL)

Field rename batch 4, row hTAIL of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `StgSubTail` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R5)

Field rename batch 4, row R5 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `StgBurst`, `StgBurstSub`, `StgRec386` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row G)

Field rename batch 4, row G of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 4 member(s) of `StgGrp348` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R2)

Field rename batch 4, row R2 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 7 member(s) of `StgChoiceTail`, `StgSub348`, `StgSubBox` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSR)

Field rename batch 4, row hSR of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 5 member(s) of `SceneRec` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1a.md`). No PS1 byte changes.

## m7-filenames3 r1 (file names, 1.0.1)

Address-named source files of st1a renamed (user 2026-12-20, `docs/naming.md` "File names"; `tools/rename.py file`, path-only):

| Old | New | Why |
|---|---|---|
| `src/ovl/st1a/text_80103CB8.c` | `src/ovl/st1a/title_sequence.c` | the title sequence (MainGate_title_cue_*, MainGate_begin_title_sequence) |
| `src/ovl/st1a/text_80105278.c` | `src/ovl/st1a/finale_scene.c` | the finale scene and its cues (MainGate_setup_finale_scene, MainGate_cue_*) |
| `src/ovl/st1a/text_80107D68.c` | `src/ovl/st1a/near_actor_modes.c` | the actor attacks and the near actor's behaviour modes (Stg_near_mode*_*) |
| `src/ovl/st1a/text_8010C530.c` | `src/ovl/st1a/ground_actors.c` | the kind 02-04 actors, the interactive object, the dashing actor and the ground object |
| `src/ovl/st1a/text_80113460.c` | `src/ovl/st1a/actor_chaser.c` | timed scene actors and the actor chaser (Stg_actor_chaser_*) |
| `src/ovl/st1a/text_80117BCC.c` | `src/ovl/st1a/foe_combat.c` | the kind 13 actor and the foe combat actor (Stg_foe_*) |
| `src/ovl/st1a/text_8011C870.c` | `src/ovl/st1a/boss_and_shots.c` | the kind 16 boss steps (Stg_boss_*), sprite drop, spark emitter, enemy shot and hoverer |
| `src/ovl/st1a/text_80123C00.c` | `src/ovl/st1a/foe_part_pose.c` | three functions: the foe part re-attach, the scaled actor pose, the watch dispatcher |
| `src/ovl/st1a/text_80124060.c` | `src/ovl/st1a/quad_actors_shutters.c` | the watch, the quad actors, squash/regrow tiles, the kind 31/36 effects and the key shutters |
| `src/ovl/st1a/text_80127AE4.c` | `src/ovl/st1a/effects.c` | sparks, the kind 37/3B actors, sprite effects, the wandering spark, offset sprite and panel effects |
| `src/ovl/st1a/text_8012B97C.c` | `src/ovl/st1a/terminal_messages.c` | the south terminal and the box messages (MainGate_step_box_message_*) |

## m7-textnames1 r1 (file name, 2.0)

The first source file of st1a renamed (`docs/naming.md` "File names"; `tools/rename.py file`, path-only). A bare `text.c` in an older row of this
file or of `docs/naming/st1a.md` is this file:

| Old | New | Why |
|---|---|---|
| `src/ovl/st1a/text.c` | `src/ovl/st1a/main_gate_scenes.c` | the Main Gate's opening and arena cues |
