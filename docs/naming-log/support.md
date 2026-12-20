# Naming log: support

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name support most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-solsw36 r1

No MATCHING promotion survived this retry pass, so no naming pass is due. The
two SUPPORT trials were restored. Function, global, field and local names and
all existing comments remain unchanged; no names-table row was added.

## m7-solsw129 r1

`support func_801D8704` is MATCHING using the existing `SupCmd` layout. The naming pass adds a short comment identifying the second SUPPORT model initializer and its timer, and names the pointer argument `record` and the typed local `cmd`; `fix_x`, `fix_y` and `fix_z` already describe their roles. The existing long behavior comment is retained. The model identity and the shared timer's wider meaning are not established, so no global or field is renamed.

`Support_model_b_init` remains a proposed row in `docs/naming.md`: a rename would change `src/pc/functest/support_func_801D8704.c`, outside the assigned source pool. The existing equivalence fixture remains registered and unchanged for the orchestrator's final tests. No other pool function was promoted or renamed.

## m7-namepass4 r1

| Address | Name | Evidence |
|---|---|---|
| `support 0x801D86BC` | `Support_model_a_idle` (was `func_801D86BC`) | Behaviour: Support_model_a_handlers selects this empty callback in slot 2, after the init and animate entries. |
| `support 0x801D881C` | `Support_model_b_idle` (was `func_801D881C`) | Behaviour: Support_model_b_handlers selects this empty callback in slot 2, after the init and animate entries. |

## m7-namepass12 r1
- `Support_open_step` uses `Support_player_start_by_stage`. The signed stage byte indexes the entry passed to Support_set_player_start. Support_roll_car_leave uses the same lookup at line 1964.

## m7-namepass16 r1

PlTail: initially named the homing radius/render level, homing launch-speed level and SHL09 attachment level from their table consumers and the buster level rebuilder. The two homing-only names are reverted by m7-namepass16fix1 r1 below. Keep the signed types, table indices, offsets and body forms. The attachment level still has the existing unresolved range ruling; naming it does not promote the FUNCTIONAL updater. Other stat bytes remain placeholders where their consumers do not establish a role.

SupCmd: name the dispatch step, both XYZ positions, their signed 16.16 copies and XYZ rotations. The two initializers independently initialize the same mover layout; Support_draw_models hands both records to Model_draw_jointed. Keep each scalar declaration, offset comment, layout size and offset assertion value. The native draw fixture changes only the member tokens in its offset assertions. The two model words at +0x158/+0x15C remain unnamed: their constants alone do not establish a role.

PL_WORK: name its existing MATRIX member and saved buster part order array. The SHL09 attachment builder copies the MATRIX before MulMatrix2; the buster sorts and slot swap establish the list role independently of the save-image copy. Raw accesses in the sort retain their current forms; the typed save consumer changes only the member token. Maximum life remains held because fB0 also names unrelated stage-record members: the shared-header proof requires a complete bijection in each preprocessed unit, and this task does not own those stage members.

SUPPORT current view: name its focus XYZ, orbit distance, yaw and pitch from Support_draw_view and Scene_view_draw; the opening initializer and interpolation independently use those six roles. Keep the state-block view, four-word copy, raw offsets and existing comments apart from renamed identifier tokens. The six fixture files retain every model, assertion and test branch.

SUPPORT start view: name the six saved focus/orbit values used as the starting endpoint by Support_interpolate_view. Keep the overlapping four-word Support_move_copy macro, every raw state-block access and the interpolation expression unchanged.

SUPPORT target view: name the six focus/orbit target values loaded by Support_start_view_move and set directly by the talk/weapon handlers. The interpolation weights and signed arithmetic remain unchanged. D_801DC212 also drives signed list scrolling, so it keeps its placeholder rather than acquiring a camera-only name.

SUPPORT view rows: name the six halfword column labels read by Support_start_view_move. Keep the separate u8-array declarations and row * 0xC addressing: no record, alias, extent or layout change is needed.

LOGO: name the CD wait frame counter, first-sector resynchronization flag, fade image/sprite/draw-mode resources and launch-scene image/sprite/draw-mode resources from their setup and draw consumers. Keep all arrays, packet forms, sizes, interior labels and byte stores. The fade setup remains FUNCTIONAL under its existing word-store ruling. Historical hard-report and pc-ordering mentions remain historical; current source and fixture comments use the new identifiers.

Held after the ordered header/SHL survey: GameWork/SceneRec and TitleCtl/TitleScn need a complete proof across their reused stage views; no stage record declaration was changed. Other remaining non-stage candidates are padding, clear-only fields or unresolved roles. SHL globals passed as f78/f88 metadata and helper arguments need downstream meaning/ownership evidence; nearby vector-looking comments alone are insufficient. No speculative SHL name was applied.

## m7-namepass16fix1 r1

Restore `PlTail.f4FC` and `PlTail.f4FE` in the shared header, offset assertions, `Projectile_init_homing` and `Buster_levels_rebuild`. These are player-wide Buster levels, not homing-only properties. The rebuild, jev_link raw-grid record and Moji D1 text reader support that wider role; `buster_attack_level` / `buster_range_level` remain held until their exact column mapping is independently proved. Types, offsets, assertions, expressions and FAKEMATCH devices are unchanged. No symbol, prototype, PC entry or fixture spells either withdrawn member identifier.

Correct `Support_model_a_init` to describe both XYZ positions and their 16.16 copies. Expand the `buster_part_order` evidence with all four raw-symbol users; keep the existing identifier, hold `owned_buster_parts` and the raw-symbol/field link for a later coordinated pass. Record `attachment_level` as bank 8 of the per-weapon 8-byte level grid.

## m7-supname1 r1

The weapon-list builder copies forty eight-byte templates, reads the lookup key at offset six of each template and maps the equipped slot to its initial cursor position. The change-weapon cursor and enhancement choices select text by list position. The player-start reader uses four halfword columns for the two position and rotation copies. The linked symbols preserve every interior label and existing declaration.

The view interpolator and weapon cursor share a signed frame count. The weapon menus advance the panel’s X coordinate and the list’s X and Z scale. The enhancement cursor chooses among five columns, records the accepted price and uses a first-frame flag for its text. `Support_wait_text_set_result` copies the pending signed byte into the screen result. The item-development menu waits 60 frames and uses the return value from `Support_develop_items` to select its message.

## m7-namepass46 r1

Nineteen leftover SUPPORT data names, identifier-only: the weapon panel's y offset, the list's y scale, the selected weapon model's scale and rotation vectors (state block +0x78, +0x88), the weapon-id table by list position and its biased alias (index 13..25), the (u, v) pairs of the selected weapon's label quad, and the two model command records' step words and position halfwords (SUPPORT_CMD_A/B +8, +0x14..0x18). [Address rows](../naming/support.md#m7-namepass46-r1). Kept: `D_801EE000`, `D_801EE004`, `D_801EE800`, `D_801EE804` (packed header bytes `Model_draw_jointed` reads as several flags, no single role); `D_801DC220`, `D_801DC23C` (comment mentions only, no symbol). Historical docs (`docs/hard/`, `docs/pc-card-t9.md`) keep the old spellings.

## m7-frenb1 r1 (row hMISC)

Field rename batch 1, row hMISC of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `SupCmd` renamed with the NAMEABLE map only (sites from a scoped `tools/rename.py field --dry-run` per type copy at 56f6c227be). No PS1 byte changes.

## m7-frenb3 r1 (row S)

Field rename batch 3, row S of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `SupScreen` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/support.md`). No PS1 byte changes.
