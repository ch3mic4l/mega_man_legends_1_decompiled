# m7-ovlpromo1 r1

FUNCTIONAL -> MATCHING promotions of the overlay (`src/ovl/**`) FUNCTIONAL rows over 60 lines in place (lane6, 2026-11-25).
BASE `f5c80fe4a8` (the Step 0 master merge). The brief says to log every row in `docs/hard/hard-m7-framesib4.md`, a copy of an older
brief's file name: this task's rows are here, as its Work item 2 says.

## Census

`tools/functriage.py --measure -j 8` at BASE (after `make expected`): 331 FUNCTIONAL, 30 MATCH as written (13 with no devicelint
finding); 186 overlay rows; in place over the 159 overlay rows not MATCH as written: 14 MATCH, 145 not (6 of them by name only).
Pool: the overlay rows over 60 differing lines in place, 49 rows in 26 files, smallest figure first.

Skipped as `branch-changed` (the brief's test: a non-empty `git diff master <b>` **and** a `git log --no-merges master..<b>`
commit, for decomp, farmhits, lane3, lane4, swfix): every pool row in st00 `ruin_objects.c`, st04 `gate_tour_actors.c`, st05
`leashed_route_actors.c` and `stage_objects.c`, st06 `flyers_and_routes.c`, st08 `text.c`, st09 `tile_triggers_and_shootables.c`, st0a `shots_and_particles.c`,
st0b `effects_and_shots.c` and `lake_encounter.c`, st0d `near_actors_and_awards.c`, st13 `objects_and_actors.c`, st19 `sparks_and_particles.c`, st1a
`quad_actors_shutters.c`, st1d `key_door.c` (decomp; also farmhits for st05, lane3 for st13). st00 `Stg_scaling_object_init` is out
by the brief (user: stays FUNCTIONAL). The three Stg_fx_spark_line files (st0e `switches_and_objects.c`, st14 `stage_objects.c`, st1a
`effects.c`) were free when tested. Rename-only commits then reached them: lane3 `c88681b775` (07:01, st1a) and decomp
`c8fa152d90` (07:18, all three). The promotion `1f1b7f4a63` (07:10) merges cleanly with both branches (`git merge-tree`;
`branchclash: OK`). Their other rows (Stg_fx_sparks_update, Stg_watch_update) were then skipped as branch-changed.

Figures are `tools/diff.py --nonmatching` differing lines (score) at the census body unless stated; sizes are original PS1 sizes.

## Promoted

| Function | Bytes | Before -> after | Commit | Form |
|---|---:|---|---|---|
| st0e, st14, st1a `Stg_fx_spark_line` (family) | 3 x 248 | FUNCTIONAL 64 lines -> MATCHING, diff.py MATCH x3 | `1f1b7f4a63` | The two endpoints are `StgSparkPt` (`include/ovl/stgsparkline.h`: a u32 x/y word, s16 z, pad) passed by value. The callee writes the `StgSparkLine` slot (LINE_G2) through typed members. The callers (still FUNCTIONAL) build each StgSparkPt from their SVECTOR. Functests updated and passing. |

## Matched, not committed (branch-changed during the task)

| Function | Bytes | Figure before -> after | Form |
|---|---:|---|---|
| st0e, st14, st1a `Stg_fx_sparks_update` (family) with their `Stg_fx_spark_line` | 3 x 864 + 3 x 248 | 70 / 92 / 92 lines -> diff.py MATCH x3 (callers and callees), measured in the lane after the farm hit | The farm permuter `w9zdgj84` (from the 35-line hand form, best score 20) found the last gap: the brightness ternary goes into a local first, `s16 bright = f6 >= 24 ? 16 : f6 - 8; Stg_fx_spark_line(p0, p1, bright);`. The callee takes `(SVECTOR end, SVECTOR start, u8 bright)` and copies each x/y pair with `PS1_GET_HALF_PAIR_WORD(start.vx, start.vy)` (FAKEMATCH ps1-split, R1/R2 of 2026-11-19), replacing the MATCHING StgSparkPt callee of `1f1b7f4a63`. The caller body is the census form with split locals: `radial0`/`height0`/`radial1`/`height1`, `yaw <<= 7` after the first pair, the `unused[2]` pad gone. Not committed: after `1f1b7f4a63` (07:10) decomp's rename-only `c8fa152d90` (07:18) changed the three files, so the brief's test now marks them `branch-changed`. Its hunks are far from these functions (st14: lines 31-1836, the functions at 2492+). The diff against `1f1b7f4a63` is kept as `.team/m7-ovlpromo1-r1-sparks.patch` in the lane6 worktree (gitignored; source only). Still to do before a commit: the FAKEMATCH marker on the callee, the functests' SVECTOR arguments, the callers' inherited `(u8 *)effect + 0x28` entry view (a per-kind view first, `docs/record-kinds.md` form 2) and the full FAKEMATCH checks. A follow-up after decomp's merge, or a ruling that a rename-only change far from the function doesn't count. Trading the MATCHING callee for FAKEMATCH(ps1-split) is the orchestrator's call. |

## Stay FUNCTIONAL (tried this task)

| Function | Bytes | Figure before -> after | Reason |
|---|---:|---|---|
| st17 `Stg_ring_rows_emit_fade` | 764 | 83 lines -> 35 lines (score 335), not applied | Typed body: `s32 base` and `u32 elapsed` first, the else arm's two products split into block locals, `packet[4]` stored right after `packet[2]`, colour word `B \| 0x2e000000 \| G \| R` (all 24 term orders measured: 35 to 56 lines). The rest is register choice only: the target keeps the row offset `i * 8` in s1 and loads the u16 angle straight into s0, while cc1 gives s0 to the offset and loads the angle into t0. It also copies the loaded `start` (`lh v0; move a2,v0`, 4 B more) where cc1 loads it into a2 once. Measured without gain: 12 declaration and assignment orders (35-74), `s16`/`u16`/`s32` angle (35), the compare through `D_8011C138[i].start` or a copy (35), the angle read hoisted (35 / 1335). Farm permuter from the 56-line form: `wa41cs8r`, best score 535 (no hit; the hand form above scores 335). Keeps `s32 unused[2]` (frame-pad sibling). |
| st19 `Stg_ring_rows_emit_fade` | 764 | 103 lines -> 35 lines (score 335), not applied | Same asm as st17: the st17 form with `D_801180A4` gives the same figure. st0a and st0b hold the same function in decomp-changed files. |
| st1a `Stg_homing_trail_step` | 832 | 91 lines (score 3830) -> 17 lines (score 369), not applied | Typed changes: the two SVECTOR locals not zero-initialised (the asm copies no rodata), declared `turned, normal, delta` (sp+0x18/0x20/0x28 as in the asm), `(obj->fC4 & 0xFF000000) != 0` (lw/and, not lbu), the target re-read through `PS1_P(StgPos, obj->fB8)` for each component, the speed clamp as `if (nextSpeed >= D_80133130) f6E = D_80133130; else f6E = nextSpeed;`, each saved-position halfword stored right after its pos field. Left: the asm's steer path jumps straight past the `age < 60` test (both clamp arms `j` to the update), so `age` dies before the calls and stays in v1. cc1 tests again, keeps `age` in s2 and saves s2 (frame 0x50 kept, ra/s2 slots differ). Measured without gain: `u8`/`s32` age (21/17), `age = ++obj->state` (17), the 60 test through `obj->state` (18), the test inverted (33). Farm permuter from the 17-line form: `waq0qtrv`, best score 135, not applied: it stores the next speed into `age`, so the 60 test reads the speed (changes behaviour). A MATCHING commit also needs per-kind views for the hand casts (the history words at +0x1C..+0x34, the direction SVECTOR at +0xCC, the spawned trail's StgPos at +0xAC; `docs/record-kinds.md` form 2). |
| st17 `St17_draw_sphere_quads` | 496 | 62 lines -> 40 lines | Best with a zero local `uv_or` OR'ed into the UV words. Left: the prologue's save order and the order of the packet stores. |
| st1e `Stg_scroll_sprite_list` | 512 | 62 lines -> 0 lines, refused | Byte-identical only with the unguarded `line_in_row = Stg_scroll_sprite_data.list[row - 1][3]; row--;`, which at `row == 0` reads `list[-1]`, a bound underrun inside the St1eSpriteData object (it lands on `sprites[194].tpage`; refused class bound-overrun, ruling R3 of 2026-11-19). Not tried: one `rows[363][4]` view of the whole object, which would make the read in bounds; that view needs a ruling (a whole-object array view over typed sprite records). Question for the user. |
| st19 `St19_sparks_step_draw` | 436 | 72 lines -> 61 lines | The target keeps a zero in s7 that it ORs into the colour word, and `0x1F5F` in s8. A zero local folds away in CSE (follow-jumps), so the register and its `or` never appear. |
| st17 `Stg_ring_rows_emit_expand` | 668 | 94 lines (not edited) | Needs the store order 1, 2, 7, 9, 3, 5, 6, 8, 4, a frame pad, and a halfword at record +0x98 (StgRec `f98` is a u32, so a per-kind view first). Left for a later task after fade's register work. |
| st1a `Stg_draw_radial_bands` | 680 | 114 lines (score 4665, measured, not edited) | A cousin of fade (three equal colour locals, the same packet words). The asm keeps `record + 0x440` as a pointer local spilled to sp+0x18 and `+ slot` to sp+0x28, so a sub-struct at +0x440 holds `f4A0` (its +0x60) and the s8 age array (its +0x72 = record +0x4B2). Typing that sub-struct comes first, and it did not fit the time left. |
| st06 `Stg_track_place_record` | 396 | 66 lines (not edited) | Its asm equals the st05 and st08 copies (both files branch-changed), whose best is 23 lines with refused forms (ovlretry2: the self-store hit `smvr6qsw`, devicelint D2). |

## Not reached

The other rows in free files were not reached within the 3.5 h task: st1d `St1d_step_damage_dispatch` (117), st19 `St19_step_aim_release_child` (140), support
`Support_draw_weapon_gauge` (195) and `Support_draw_weapon_list` (574). Their newest figures stay those of
`docs/hard/hard-m7-ovlretry1.md` and `docs/hard/hard-m7-ovlretry2.md`.
