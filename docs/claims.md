# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| lane6 | m7-opusform8fix1 r1 (mml-m7-opusform8fix1-r1): `docs/claims.md` (own row), `docs/claims-archive.md` (claimslint --archive after the Step 0 merge only), `docs/hard/hard-m7-opusform8.md` (F133 section only; docs only, no code) | released: F133 byte-form control (MJS 261205-130521-8e6439) disclosed in docs/hard/hard-m7-opusform8.md as a scope deviation, apart from the indexed forms; docs only, both bodies FUNCTIONAL; local test: lane tip (orchestrator) |
| decomp | m7-toolcarry9 r1 (mml-m7-toolcarry9-r1, 2026-12-05): `docs/claims.md` (own row), `docs/claims-archive.md` (claimslint --archive after the master merge only), `tools/reportlint.py` (`--unchecked-evidence`, lint_text omitted set), `tools/mjs/reportlint_entry.py`, `tests/test_reportlint_inputs.py`, `tests/test_reportlint_job.py` (only if its fixtures need the flag), `docs/commands.md` (reportlint row only) | released 2026-12-05: `--unchecked-evidence` landed `5f67c7e7f7` (reportlint, reportlint_entry, test_reportlint_inputs, commands.md row); `tests/test_reportlint_job.py` not edited (it does not exist); local test: lane tip (orchestrator) |
| opusswarm2 | m7-opusswarm2 r1 (one-off Opus promotion swarm, user 2026-12-05 15:4x; orchestrator integrates on branch `opusswarm2`): `src/main/game_8005ECE0.c` (Start_strip_digits_draw, Start_pair_digits_draw), `src/main/game_8001DDE4.c` (Camera_build_eye), `src/main/game_8003450C.c` (Nearobj_collide_pairs, Nearobj_pick_screen_centre, Nearobj_pair_collide), `src/main/game_800358F0.c` (Actor_pools_update_distances), `src/main/game_8002E3D0.c` (Model_block_draw), `src/ovl/st17/text_8010C36C.c` (St17_draw_sphere_quads), `src/ovl/st14/text_8010CB98.c` (St14_step_walk_and_turn), `src/main/game_80043F34.c` (StgFx_step_effect, Stage_fade_step), `src/ovl/st19/text.c` (St19_step_aim_release_child), `src/main/game_80037534.c` (Stage_idx_apply_choices), `src/main/game_8002D004.c` (Effect_draw_queued_sprites), `src/main/game_80064060.c` (Fx_grid_draw), `src/ovl/support/text.c` (Support_draw_weapon_list); those functions' functests under `src/pc/functest/`; `docs/hard/hard-m7-opusswarm2.md` (new); naming rows of promoted functions in `docs/naming/` and `docs/naming-log/` | live 2026-12-05 |
| farmhits | m7-pitchtail1fix1 r1 (mml-m7-pitchtail1fix1-r1, 2026-12-05, BASE `620cf5659d`): `src/ovl/st0a/text_80108794.c`, `src/ovl/st0c/text_80105868.c`, `src/ovl/st10/text_8010558C.c` (Stg_track_player_pitch back to FUNCTIONAL), `docs/hard/hard-m7-pitchtail1.md`, `docs/naming/st0a.md`, `docs/naming-log/st0a.md`, `docs/claims.md` (own row) | released (Stg_track_player_pitch st0a/st0c/st10 back to FUNCTIONAL; pc-san-test in MJS, see the report) |
| farmhits | m7-reldecor1 r1 (mml-m7-reldecor1-r1, 2026-12-05, BASE `61f8a9678a`): `docs/claims.md` (own row), `docs/claims-archive.md` (claimslint --archive), `tools/mjs/Containerfile` (libdecor-0-dev), `tools/pc/build_sdl3.py` (libdecor required on desktop builds), `tools/pc/dist.py` (the dlopen-note guard), `tests/test_pc_dist.py` (the synthetic ELF carries the note), `tests/test_pc_libdecor.py` (new: dist guard + build_sdl3 summary check), `docs/release-audit-1.0.md`, `docs/pc-port.md` (SDL3 section), `docs/commands.md` (dist row) | released (local test: lane tip (orchestrator); dist proof waits on the MJS image) |

## Coordination point: `game_80037534.c`

`func_8003B140` (the root) and `func_8003BC44` are C already (FUNCTIONAL, decomp lane). Their three asm callees
`func_8003BD0C`, `func_8003BDC0` and `func_8003B420` were reserved for the card task T7 r2 (lane 3) because the save-data
packer `func_80065064` calls `func_8003B140` and so reaches them. Done 2026-10-07 (m7-card-t7 r2): all three are C in
`src/main/game_80037534.c`, MATCHING (byte-identical by `make check`), so the decomp lane has nothing left there. Nothing in
`game_80037534.c` is claimed any more.

## Coordination point: M11 Windows shared files (2026-12-01)

The user lifted the M11 hold on 2026-12-01; several Windows tasks run at once on different lanes, all on top of m7-winspike1
(farmhits `73a9832057`). Three files are shared by every M11 task and are not claimed exclusively by any of them:
`tools/pc/win/configure_win.py`, `tools/pc/win/run_remote.py` and `docs/pc-windows.md`. Each M11 task lists them in its own claim row
with the note `shared M11`, and edits them additively: a new program, test or option goes in as its own block next to the existing
ones; no reformatting, renaming or moving of code another task may be editing. Only m7-wincfg1 restructures `configure_win.py` (its
standalone configure); the program table keeps its shape so the others' blocks merge. In `docs/pc-windows.md` each task updates its
own rows of the dependency table and the task list, nothing else. Each task uses its own folder on the Windows PC, under `C:\MML1` (user 2026-12-01: `--dir C:\MML1\mml-<task>`; nothing new at the top of C:).
