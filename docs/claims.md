# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| lane3 | m7-subrec3 r1 (mml-m7-subrec3-r1): `docs/claims.md` (own row), `docs/claims-archive.md` (claimslint --archive only), `src/ovl/st1d/text_8010A570.c`, `src/ovl/st1d/text_80105FB0.c`, `src/ovl/st1d/text.c` (MATCHING bodies only; not the fableswarm1 functions), `include/ovl/st1d_decls.h` (new types only, if two of these files share one), `docs/naming/st1d.md` (one section for new types/fields) | released 2026-12-05: PS1-layout tags text_8010A570.c 259 -> 138, text_80105FB0.c 247 -> 163, text.c 224 -> 55; new types St1dGrpC4, St1dTail348, St1dSnd64 (st1d_decls.h), St1dChan64 (file-local); local test: lane tip (orchestrator) |
| lane3 | m7-pcresplit1 r1 (mml-m7-pcresplit1-r1): `docs/claims.md` (own row), `configure.py` (`validate_file_overrides` error text: stale-split cause and fix command; no PS1 build change), `tests/test_compilers_config.py` (new stale-split cases), `docs/commands.md` (`make pc` row) | released 2026-12-06: stale-split hint in `validate_file_overrides` (prints the cause and the configure command, never re-splits), 5 new pytest cases; local test: lane tip (orchestrator) |
| fableswarm1 | m7-fableswarm1 r1 (one-off Fable medium promotion swarm of 8, user 2026-12-05 20:4x; orchestrator integrates on branch `fableswarm1`): `src/main/game_800485E4.c` (Map_part_collide, Stage_trigger_test, Moji_run_windows, Moji_cmd_CE_name_entry, Contact_test_object), `src/main/game_800203A8.c` (Model_draw_entry_mode1, Mesh_draw_textured, Tile_draw_subdivided, Tile_draw, Mesh_draw_sequential_colours, Tile_split_quad, Model_split_quad, Model_split_quad_copy), `src/ovl/st00/text_80111718.c`, `src/ovl/st09/text_801178B4.c`, `src/ovl/st13/text_80104F90.c`, `src/ovl/st14/text_801011D4.c`, `src/ovl/st1a/text_80124060.c`, `src/ovl/st1d/text_801108AC.c` (Stg_watch_update), their functests under `src/pc/functest/`, the main `docs/naming/main-*.md` files + the overlays' `docs/naming/<unit>.md` (naming-pass rows of these functions only), `docs/hard/hard-m7-fableswarm1.md` (new) | live |
| opusswarm2 | m7-opusswarm2 r1 (one-off Opus promotion swarm, user 2026-12-05 15:4x; orchestrator integrates on branch `opusswarm2`): `src/main/game_8005ECE0.c` (Start_strip_digits_draw, Start_pair_digits_draw), `src/main/game_8001DDE4.c` (Camera_build_eye), `src/main/game_8003450C.c` (Nearobj_collide_pairs, Nearobj_pick_screen_centre, Nearobj_pair_collide), `src/main/game_800358F0.c` (Actor_pools_update_distances), `src/main/game_8002E3D0.c` (Model_block_draw), `src/ovl/st17/text_8010C36C.c` (St17_draw_sphere_quads), `src/ovl/st14/text_8010CB98.c` (St14_step_walk_and_turn), `src/main/game_80043F34.c` (StgFx_step_effect, Stage_fade_step), `src/ovl/st19/text.c` (St19_step_aim_release_child), `src/main/game_80037534.c` (Stage_idx_apply_choices), `src/main/game_8002D004.c` (Effect_draw_queued_sprites), `src/main/game_80064060.c` (Fx_grid_draw), `src/ovl/support/text.c` (Support_draw_weapon_list); those functions' functests under `src/pc/functest/`; `docs/hard/hard-m7-opusswarm2.md` (new); naming rows of promoted functions in `docs/naming/` and `docs/naming-log/` | live 2026-12-05 |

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
