# Naming log: st1e

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name st1e most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-stgapply22fix r1
Fix round of m7-stgapply22 r1 (review m7-stgapply22-r1).
- `Stg_track_actor_frame_update` (st1b 80109B84, st1e 80102DE0) reverted to the m7-stgpair10 r1 proposal (both copies back to
  `func_`, local `kind`): the st1e copy's range had a formlint PLAIN MATCHES finding at m7-stgapply22 r1's BASE `79bb74938b` (the
  `u8` local). Its byte-identical `u32` fix (230fd4e90a) stays, so a later round may reapply the pair.

## m7-stgfam5plus5 r1: st1e

- `st1e:func_80101EA4` -> `St1e_defer_record_3C0_free_1EA4`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.

## m7-namepass2 r1

1 MATCHING definition (8 linked bytes). See the [per-address evidence](../naming/st1e.md#m7-namepass2-r1).

## m7-namepass10 r1

55 overlay data names. [Addresses, readers and linked slots](../naming/st1e.md#m7-namepass10-r1). func_80103D34 is empty and the linked st1e image has no aligned pointer to it.

Field proposal for the st15/st18 vertex-schedule family and its st1b/st1e copies: SceneEnt.f0 and f2 are the two trigger keys and f4 is the script index. Stg_trigger_slot5_vertex_scripts and Stg_trigger_slot6_vertex_scripts compare the keys and index the vertex-script tables. The naming rules call for PC suite coverage of field changes; the orchestrator owns that suite.

## m7-namepass15 r1

One name stem per stage-shared role across st00..st1e (data `St<NN>_<stem>`). Rows: [docs/naming/st1e.md](../naming/st1e.md#m7-namepass15-r1).

- `Ending_texture_kind_handlers` -> `St1e_texture_handlers` (role `texture_handlers`; identifier-only).
- `Ending_texture_node_keys` -> `St1e_texture_node_keys` (role `texture_node_keys`; identifier-only).
- `Ending_texture_frame_cells` -> `St1e_texture_frame_cells` (role `texture_frame_cells`; identifier-only).
- `Ending_texture_pair7_cells` -> `St1e_texture_pair7_cells` (role `texture_pair7_cells`; identifier-only).
- `Ending_anim_palette_fades` -> `St1e_anim_palette_fades` (role `anim_palette_fades`; identifier-only).
- `Ending_anim_scripts` -> `St1e_anim_scripts` (role `anim_scripts`; identifier-only).
- `Ending_anim_handlers` -> `St1e_anim_handlers` (role `anim_handlers`; identifier-only).
- `D_8010440C` -> `St1e_area_handler_rows` (role `area_handler_rows`; identifier-only).
- `Ending_anim_palette_bases` -> `St1e_anim_palette_bases` (role `anim_palette_bases`; identifier-only).
- `Stg_scroll_sprite_data` -> `St1e_scroll_sprite_data` (role `bare_stg`; identifier-only).

## m7-namepass21 r1

Identifier-only data names; types, access forms and codegen comments retained. Evidence: [name rows](../naming/st1e.md#m7-namepass21-r1).

- `D_8010426C` -> `St1e_entry_scratchpad50_words`: Entry-indexed word copied to scratchpad 0x50; no stronger interpretation claimed. Existing pointer forms are retained.

## m7-frenb1 r1 (row P1)

Field rename batch 1, row P1 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 13 member(s) of `TitleCtl` renamed with the NAMEABLE map only (sites from a scoped `tools/rename.py field --dry-run` per type copy at 56f6c227be). Retype (plan 2 row P1, decided YES): TitleCtl, StgHdlRec, StgStepHdl and StgOwnerRec become typedefs of SceneRec, now in include/scenerec.h; SceneRec's f24/f28[15] become u32 slots[16] (Scene_slot_actors); TitleCtl obj/f28/f2C/obj2/f34..f50/f60 and StgHdlRec link30 are slots[N], TitleCtl cb is fA4, StgHdlRec countdown is f0C, StgStepHdl f04 is state, StgOwnerRec f7/f8/f9 are f07/f08/f09; st17's byte write to SceneRec's old word f04 (byte 3) is f07. Member renames forced by the merge, not counted as renames. No PS1 byte changes.

## m7-frenb4 r1 (row hFX)

Field rename batch 4, row hFX of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 7 member(s) of `StgFx`, `StgFxNode` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1e.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R5)

Field rename batch 4, row R5 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `SceneEnt` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1e.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSR)

Field rename batch 4, row hSR of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 5 member(s) of `SceneRec` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1e.md`). No PS1 byte changes.

## m7-filenames3 r1 (file names, 1.0.1)

Address-named source files of st1e renamed (user 2026-12-20, `docs/naming.md` "File names"; `tools/rename.py file`, path-only):

| Old | New | Why |
|---|---|---|
| `src/ovl/st1e/text_80102AFC.c` | `src/ovl/st1e/sprite_scroll_textures.c` | ending actor animations, the sprite scroll (Stg_*sprite_scroll*) and the texture cycles |

## m7-textnames1 r1 (file name, 2.0)

The first source file of st1e renamed (`docs/naming.md` "File names"; `tools/rename.py file`, path-only). A bare `text.c` in an older row of this
file or of `docs/naming/st1e.md` is this file:

| Old | New | Why |
|---|---|---|
| `src/ovl/st1e/text.c` | `src/ovl/st1e/ending_scene.c` | the ending's cues, actors and effects |
