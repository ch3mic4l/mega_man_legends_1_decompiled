# m7-promo2 r1: FUNCTIONAL -> MATCHING promotions, the census's nearest rows (lane4)

BASE `edc6cf08b9` (the Step 0 master merge). Master moved since m7-promo1's census (lane1 stgapply61, lane6 stgapply63, swfix
stgfamsw1 + uniondup2, decomp mainname27 merged), so the census was re-run: `make expected`, then `tools/functriage.py --measure -j 8`
at BASE: 334 FUNCTIONAL functions, 31 MATCH as written (14 with no devicelint finding), 303 not.

Pool (the brief): m7-promo1's 41 "not reached" rows less the seven it ruled out (`Stack_restore_scratchpad`, `Stack_restore_high`,
`Stack_switch_scratchpad`, `Stack_switch_high`, `Memory_range_clear`, shl_0d `Shl_append_beam_segments`, `Model_draw_jointed_unflagged`),
then its 80 `branch-changed` rows re-tested per file (`git diff master <b> -- FILE` non-empty and `git log --no-merges master..<b> -- FILE`
non-empty, for decomp, lane3, lane6, swfix and farmhits (lane1's branch)). 114 rows; 47 are in files no branch changes now. Every pool
row is still FUNCTIONAL at BASE.

Scratch figures are `tools/diff.py --nonmatching` (the census); a scratch "N lines" can be relocation noise only (jump targets):
st1a `Stg_init_actor_record`'s 5 scratch lines are all `j`/branch targets, and the body MATCHes in place.

## Rows

Measured tries (a form written and measured) first, then triage (read, not edited). Figures are in-place `tools/diff.py` lines.

| function | disposition | figure before -> after | note |
|---|---|---|---|
| st1d `St1d_init_actor_and_child` | MATCHING (512 B) | MATCH only through the refused `*(s8 *)&h->f0E = -1` cast store (a plain u8 store: 11 lines) -> MATCH, plain C | `h->f0D = -1; h->f0E = h->f0D;` (a field copy) MATCHes; `h->f0E = h->f0D = -1` and `h->f0E = 0xFF` stay 11 lines, `h->f0D = h->f0E = -1` 13 lines. Retyping `StgRec.f0E` as `s8` breaks five other overlays (ST04, ST04B, ST05, ST08, ST0D), so it is not used. The raw pad stores became `St1dFx3E0` fields (`f422`, `f42A`, `f42E` by the stored-lane ruling; `f42C`, `f58`..`f5C`, `eff18`..`eff30.word` existing), `+0x73` is `h->f73`. Functest PASS (1,200 checks). |
| st1a `St1a_step_table_object` | MATCHING (504 B) | scratch 11 lines; in place MATCH with hand cast word stores -> MATCH, plain C | `STG_SET_HALF_PAIR(f64, f66, 0, 0)` for both +0x64 words, `STG_SET_BYTE_QUAD(f74..f77)` for +0x74, `STG_SET_SCALEZ_COLOUR(obj, 0x200, 0x4210)` for the refused +0x15C cast (D14), `&obj->f03` for `rec + 3`; then the two redundant `(u8)`/`(s8)` casts (formlint). Functest PASS (3,205 checks). |
| st1a `Stg_enemy_hit_step` | FAKEMATCH(ps1-split, D7) (384 B) | scratch 4 lines; in place MATCH with hand word casts -> MATCH | The +0x368 hit word (u16 `f368`, u8 `f36A`, u8 `f36B`) has no split macro: new `PS1_GET_HALF_BYTE_BYTE_WORD` in `include/ps1ops.h` (registered; the read twin of `PS1_SET_HALF_BYTE_BYTE_WORD`; R1, "one macro per access shape"). The f354 x/y word through `PS1_GET_HALF_PAIR_WORD` (read) and `STG_SET_HALF_PAIR_WORD` (store), the +0x348 group through the existing `StgSubTail` view (`fC`) held across the calls (D7), `&rec->f370`. Functest PASS (175,500 checks). The st09 and st13 copies (identical asm) are in files swfix changes: left FUNCTIONAL. |
| st1a `Stg_init_actor_record` | FUNCTIONAL | scratch 5 lines (relocations only); in place MATCH -> MATCH in place with allowed macros, two forms left | With `STG_SET_SCALEZ_COLOUR(actor, 0x200, 0)`, `STG_SET_HALF_PAIR` for the +0x350 and +0x354 words, `&actor->f0F` and `actor->f73` it MATCHes in place. Left: (1) the one-use `tmr` view of +0x1D8: `actor->f1D8 = 0` gives 21 lines (344 B); `s16 *timer = &actor->f1D8` set after `func_8002F9C4` 16 lines (348 B); only a pointer set before the call matches, but the asm forms the address after the call (into saved s1), so D7 R2 does not cover it (question 1); (2) the group pointer `rec + 0x348` (held in s2 across three calls) needs a typed view of this kind's +0x348 area (+0x18 chase block, +0x60 word, +0x64/+0x66 halfwords, StgRec `pad396`) that overlaps StgRec's own f350/f354, which the function also stores. Not committed. |
| st1d `Subcity_request_area_reentry` | FUNCTIONAL | in place MATCH (byte-offset table reads, refused) -> typed row 24 lines (308 B), u16 table index 45 lines (308 B) | A `{u16 f0, f2, f4, f6; u8 f8, f9}` row type for D_80115258 (stride 10): cc1 moves the `D_800C356C = 1` and `Stage_request_stage = 0x1D` stores below the loads (24 lines, the retry20c figure). Indexing a `u16 D_80115258[]` by `entry * 5 + k`: 45 lines. Not committed. |
| main `Map_draw_queued_tiles` | FUNCTIONAL | in place 2 lines -> `PS1_RESIDUE(v.pad)` 22 lines (388 B); a `memmap.h` address for D_80139F04 32 lines (392 B) | The two lines: the `v.pad = 0` store the original leaves out, and `addu at, idx, at` (a numeric address's expansion) for the D_80139F04 read. Without the pad store cc1 hoists `&v` into s2; with `MEMMAP_PTR(0x80139F04)` it loads the constant into a register. On the PC, D_80139F04 is an absolute ps1ram symbol (`build/pc/syms.ld`), so the memmap form would be equivalent there. Not committed. |
| st1d `Stg_spawn_pass_nodes` | FUNCTIONAL | in place (cgen1h form) build fails (`STG_SET_HALF_PAIR` with the computed `cell`) -> `STG_SET_HALF_PAIR_WORD(o->f44, o->f46, cell)` 5 lines (1 real); farm permuter: see below | The computed-pair macro now exists, which clears cgen1h's blocker. Left: group 1's `i = 1` is not in the delay slot of the `head` compare (cc1 puts it at the branch target). `i = 1;` before the `if`: 8 lines (i becomes a known constant); `(i = 1, ...)` inside the condition: 6 lines. Farm permuter `vyy9eszb` (8 cores, 1,500 s, 119,822 iterations) on the 5-line form: best score 290, no hit. Not committed. |
| st0b `Stg_update_multi_part_actor` | FUNCTIONAL | scratch 6 lines -> in place 4 lines (score 30), not edited | Two independent lines: the order of the `li 0x4210` / `li 8` pair and the register of one `lbu`. ovlretry2's farm run `smyjt63d` reached the same score 30 with a parked 0x4210 constant: no hit. |
| main `Moji_start_slot_message` | FUNCTIONAL | scratch 23 lines -> in place 11 lines (score 63); a parked `u32 cd_busy = 0x40000` local 25 lines (480 B) | One swap: the asm keeps `slot` in s3 and the hoisted 0x40000 in s2, cc1 the other way round (m7-swfix23). permsweep1 best 30. Not committed. |
| st0b `St0b_step_cued_jitter` | FUNCTIONAL | MATCH as written (not edited) | `StgRec.f24` is already `u32`; the `*(u32 *)((u8 *)rec + 0x24)` read only drops cc1's in-struct alias flag so the load stays below the `D_800BC7D4` store: the alias-class cast (Small Q4, ps1split1). |
| st09 `Stg_init_actor_with_children` | FUNCTIONAL | MATCH as written (not edited) | The word copy of the table row's +8 into the extra record's +0xC: the table-word copy macro is refused (user 2026-11-10). |
| st17 `Stg_select_script_pair` | FUNCTIONAL | scratch 3 lines, in place MATCH (not edited) | The carry temp across the byte stores (D15, refused 11-02) and the byte-offset table reads that keep cc1 from hoisting both loads (alias heuristic). |
| st09 `Stg_slot_hit_reaction` | FUNCTIONAL | 1 line (not edited) | The early `SVECTOR *to_origin = &origin` is a pointer to an in-scope local (solsw33 ruling, D7); the +0xA halfword store over state/f0B and the +0x35C word reads too. |
| main `Memory_range_is_clear` | FUNCTIONAL | 3 lines (not edited) | m7-mainretry7's box and three farm runs (refused hits): register choice. |
| st0a `Stg_woods_boss_step_circle` | FUNCTIONAL | 4 lines (not edited) | The coordinate word `w3` as the callee's unused pointer argument (unprototyped-args / narrow-param, R3). |
| st0a `Stg_launch_from_third_point` | FUNCTIONAL | 6 lines (not edited) | ovlretry1: four F1 variants 9-16 lines, farm `rrz67tm8` (30 min) nothing better. |
| main `Map_wall_resolve_diagonal` | FUNCTIONAL | in place 4 lines (not edited) | permsweep1 `otecfou2` score 0 only with `dx++; dx--;` (D2, refused). |
| main `Moji_sub_0A_frame_flash` | FUNCTIONAL | in place 3 lines, build fails (not edited) | The OT link allocation order; permsweep1 best 235. |
| st17 `St17_cursor_effect_start` | FUNCTIONAL | 9 lines (not edited) | The callee's sixth argument unset at the site (ovlretry1). |
| main `Stage_effect_pickup_test`, main `StgFx_spray` | skipped, `branch-changed` | in place MATCH and 4 lines | `src/main/game_80043F34.c` gained decomp commit `1feb0301eb` after the census (m7-mainname28 r1, running). |

The other 26 rows with no branch change are 10-28 lines in place (functriage `--inplace`; `Map_walk_models_mode23` fails to build in place): not reached in the time box. Every pool row is listed in `docs/hard/hard-m7-framesib4.md` ("m7-promo2 r1").

## Item 3 (lane4's names)

- The four takeoff copies of main `Scene_run_takeoff_handler` (decomp m7-mainname27 r1 merged): st00 `func_8010190C` -> `Stg_run_row_handler`
  and st05 `func_801068F4` -> `Stg_run_row_handler_d` applied (`cf720cb082`, 64 B each). st06 `func_80108170` and st0c `func_80101968`
  were reverted (`35b2216f90`): branchclash CONFLICT with lane6 m7-stgapply64 r1 (st06 `text_80107B94.c`, st0c `text.c`, the st0c
  functest, `wraps.h`). They stay proposals.
- main `func_800318D8` -> `Pool_defer_class60_free` (lane1 `d55130c7f7` in master): skipped. The probe commit `00bf85caba` gave a
  branchclash CONFLICT with decomp (st0a `text_8010F1F0.c`, st1d `text_8010F180.c`; m7-mainname28 r1 running) and was reverted (`8460043fa5`).
- main `func_80032488`: skipped, branchclash not clean (lane3 and farmhits change its caller files).
