# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| lane8 | m7-namepass37 r1 (mml-m7-namepass37-r1), overlay data names and their reader evidence. `docs/claims.md` (own row), `config/symbols.us.ovl.st07.txt`, `config/symbols.us.ovl.st0e.txt`, `config/symbols.us.ovl.st14.txt`, `config/symbols.us.ovl.st1d.txt`, `docs/naming/st07.md`, `docs/naming/st0e.md`, `docs/naming/st14.md`, `docs/naming/st1d.md`, `docs/naming-log/st14.md`, `src/ovl/st07/text.c`, `include/ovl/st0e_decls.h`, `src/ovl/st0e/text.c`, `src/ovl/st0e/text_8010148C.c`, `src/ovl/st0e/text_80109094.c`, `src/ovl/st14/text.c`, `src/ovl/st14/text_801011D4.c`, `src/ovl/st14/text_80106850.c`, `src/ovl/st14/text_80108290.c`, `src/ovl/st14/text_8010CB98.c`, `include/ovl/st1d_decls.h`, `src/ovl/st1d/text.c`, `src/ovl/st1d/text_801033E4.c`, `src/ovl/st1d/text_80105FB0.c`, `src/ovl/st1d/text_8010A570.c`, `src/ovl/st1d/text_8010F180.c`, `src/ovl/st1d/text_801108AC.c`, `src/ovl/st1d/text_80112BB0.c`, `src/pc/functest/st07_St07_init_scheduled_actor_alt.c`, `src/pc/functest/st0e_St0e_step_spawned_child_actor.c`, `src/pc/functest/st0e_Stg_actor_variant_init.c`, `src/pc/functest/st0e_Stg_fx_sparks_init.c`, `src/pc/functest/st0e_Stg_fx_spawn_arc_burst.c`, `src/pc/functest/st0e_Stg_fx_spawn_radial_burst.c`, `src/pc/functest/st14_St14_boss_update_near_slots.c`, `src/pc/functest/st14_Stg_actor_hops_forward.c`, `src/pc/functest/st14_Stg_actor_init.c`, `src/pc/functest/st14_Stg_actor_variant_init.c`, `src/pc/functest/st14_Stg_init_script_pair_cursor.c`, `src/pc/functest/st1d_Stg_actor_take_hit.c`, `src/pc/functest/st1d_Stg_actor_variant_init.c`, `src/pc/functest/st1d_Stg_actor_variant_init_alt.c`, `src/pc/functest/st1d_Stg_init_actor_record.c`, `src/pc/functest/stg_spawn_pass.c`, `src/pc/functest/takehit328.h`. Additional matching spellings for unit and provenance checks only include `config/lint_baseline/extentlint.ovl.st07.yaml`, `config/lint_baseline/extentlint.ovl.st14.yaml`, `src/ovl/st00/text.c`, `src/ovl/st00/text_801010C4.c`, `src/ovl/st00/text_80102C9C.c`, `src/ovl/st00/text_801053B8.c`, `src/ovl/st00/text_80106B10.c`, `src/ovl/st00/text_8010A9C8.c`, `src/ovl/st00/text_80111718.c`, `src/ovl/st00/text_80118B1C.c`, `src/ovl/st02/text.c`, `src/ovl/st02/text_80103D8C.c`, `src/ovl/st03/text.c`, `src/ovl/st0a/text.c`, `src/ovl/st0a/text_80103168.c`, `src/ovl/st0a/text_801077D4.c`, `src/ovl/st0a/text_80108794.c`, `src/ovl/st0a/text_8010F1F0.c`, `src/ovl/st0a/text_80113D90.c`, `src/ovl/st0a/text_80114268.c`, `src/pc/functest/st06_St06_setup_city_hall_intro.c`, `src/pc/functest/st0a_Stg_woods_boss_step_circle.c`, `tests/test_families.py`, `tools/families.py`. | LIVE |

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
