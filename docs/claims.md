# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| lane7 | m7-lane8carry2 r1 (mml-m7-lane8carry2-r1): `docs/claims.md` (own row), `config/lint_baseline/fakematch.ovl.st06.yaml` (Stg_near_mode2_pick only), `tests/test_lint_baseline.py` (census revision pin and regression) | released; local test: lane tip (orchestrator) |
| lane7 | m7-fablepass12 r1 (mml-m7-fablepass12-r1): `docs/claims.md` (own row), `docs/hard/hard-m7-fablepass12.md`, `src/main/game_8003450C.c` (Nearobj_collide_pairs only), `src/ovl/st19/text_8010F628.c` (St19_sparks_step_draw only), `src/ovl/st1a/text_8011C870.c` (Stg_init_scaled_motion and Stg_step_scaled_motion only), `src/ovl/st1a/text_80127AE4.c` (Stg_place_owner_orbit_sprite only), `src/ovl/st06/text_80103438.c` (St06_step_intro only), `src/ovl/st05/text_8012B314.c` (St05_test_gate_crossed only), `src/main/game_800358F0.c` (Actor_pools_update_distances only), `src/pc/functest/Nearobj_collide_pairs.c`, `src/pc/functest/st19_St19_sparks_step_draw.c`, `src/pc/functest/st1a_Stg_init_scaled_motion.c`, `src/pc/functest/st1a_Stg_step_scaled_motion.c`, `src/pc/functest/st1a_Stg_place_owner_orbit_sprite.c`, `src/pc/functest/st06_St06_step_intro.c`, `src/pc/functest/st05_St05_test_gate_crossed.c`, `src/pc/functest/Actor_pools_update_distances.c` | live |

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
