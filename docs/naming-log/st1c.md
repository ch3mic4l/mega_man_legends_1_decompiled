# Naming log: st1c

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name st1c most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-censusnear4 r1

- st1c `func_80102E3C` names its parameter `actor` and local `motion`. It is state 0 of `D_80104478`. State 2 releases the actor to the 0x3C0-byte pool. The kind's identity is unresolved, so the function keeps its machine name.

## m7-stgfam5plus5 r1: st1c

- `st1c:func_8010343C` -> `St1c_defer_record_3C0_free_343C`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.

## m7-namepass10 r1

41 overlay data names. [Addresses, readers and linked slots](../naming/st1c.md#m7-namepass10-r1). func_80102CB0 selects the standing animation. Its caller Stg_turn_step still has a removable & 0xFF at src/ovl/st1c/museum.c:752 (one PLAIN MATCHES in six variants).
## m7-namepass2 r1

- st1c `func_80102CB0` (the standing-animation helper) kept its address name: renaming it would bring the existing form finding in its caller `Stg_turn_step` into range (carried from the m7-namepass7 r1 review, item 1).

## m7-namepass15 r1

One name stem per stage-shared role across st00..st1e (data `St<NN>_<stem>`). Rows: [docs/naming/st1c.md](../naming/st1c.md#m7-namepass15-r1).

- `Museum_near_walk_speeds` -> `St1c_near_walk_speeds` (role `near_walk_speeds`; identifier-only).
- `Museum_idle_wait_delays` -> `St1c_idle_wait_delays` (role `idle_wait_delays`; identifier-only).
- `Museum_idle_state_handlers` -> `St1c_idle_state_handlers` (role `idle_state_handlers`; identifier-only).
- `Museum_near_actor_handlers` -> `St1c_near_actor_handlers` (role `near_actor_handlers`; identifier-only).
- `Museum_near_mode1_state_handlers` -> `St1c_near_mode1_state_handlers` (role `near_mode1_state_handlers`; identifier-only).
- `Museum_near_mode2_state_handlers` -> `St1c_near_mode2_state_handlers` (role `near_mode2_state_handlers`; identifier-only).
- `D_8010440C` -> `St1c_near_mode4_step_handlers` (role `near_mode4_step_handlers`; identifier-only).
- `Museum_near_mode5_step_handlers` -> `St1c_near_mode5_step_handlers` (role `near_mode5_step_handlers`; identifier-only).
- `Museum_near_mode6_step_handlers` -> `St1c_near_mode6_step_handlers` (role `near_mode6_step_handlers`; identifier-only).
- `Museum_near_mode7_step_handlers` -> `St1c_near_mode7_step_handlers` (role `near_mode7_step_handlers`; identifier-only).
- `Museum_near_mode8_step_handlers` -> `St1c_near_mode8_step_handlers` (role `near_mode8_step_handlers`; identifier-only).
- `D_801043A0` -> `St1c_wander_state_handlers` (role `wander_state_handlers`; identifier-only).
- `Museum_near_actor_mode_handlers` -> `St1c_near_actor_mode_handlers` (role `near_actor_mode_handlers`; identifier-only).

## m7-namepass21 r1

Identifier-only data names; types, access forms and codegen comments retained. Evidence: [name rows](../naming/st1c.md#m7-namepass21-r1).

- `D_80103940` -> `St1c_entry_scratchpad50_words`: Entry-indexed word copied to scratchpad 0x50; no stronger interpretation claimed. Existing pointer forms are retained.

## m7-frenb3 r1 (row S)

Field rename batch 3, row S of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 1 member(s) of `St1cMotionRec` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/st1c.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hTAIL)

Field rename batch 4, row hTAIL of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `StgSubTail` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1c.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R2)

Field rename batch 4, row R2 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 6 member(s) of `StgSub348`, `StgSubBox` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1c.md`). No PS1 byte changes.

## m7-filenames3 r1 (file names, 1.0.1)

Address-named source files of st1c renamed (user 2026-12-20, `docs/naming.md` "File names"; `tools/rename.py file`, path-only):

| Old | New | Why |
|---|---|---|
| `src/ovl/st1c/text.c` | `src/ovl/st1c/museum.c` | the whole st1c overlay: the Kattelox Art Museum (stages.md: st1c = museum) |
