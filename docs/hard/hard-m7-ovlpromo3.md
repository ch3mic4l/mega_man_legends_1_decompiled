# m7-ovlpromo3 r1

Overlay FUNCTIONAL rows over 60 lines in place in `st00`-`st0f`, smallest first (lane6, 2026-11-25). BASE `feecbe3501` (the
Step 0 master merge). Item 0 (the ovlpromo2fix carry-overs) needed no change: no P3 was carried, and the ovlpromo2 WIP and the
st1a patch were already deleted.

## Census

`tools/functriage.py --measure --inplace -j 8` at BASE (after `make expected`): 317 FUNCTIONAL; measured 27 MATCH as written
(13 with no devicelint finding); in place 41 MATCH, 276 not (6 by name only). `st00`-`st0f`: 95 rows; in place 16 MATCH, 50 of
60 lines or fewer, 23 over 60, 6 other (an error or by name only).

Branch-changed `st00`-`st0f` files (the brief's test: a non-empty `git diff master <b> -- f` and a
`git log --no-merges master..<b> -- f` commit, for `b` in decomp, farmhits, lane3, lane4, swfix), skipped:

| Overlay | Files | Branches |
|---|---|---|
| st00 | `text.c`, `scene_cues.c`, `charging_actors.c`, `leaping_actors.c`, `interactive_objects.c`, `scene_actors.c`, `ruin_objects.c`, `sprite_palette_anim.c` | swfix |
| st02 | `text.c`, `flight_motion.c` | farmhits, swfix |
| st05 | `companion_attackers.c` / `stage_objects.c` | farmhits / lane3, swfix |
| st06 | `flyers_and_routes.c` | lane3 |
| st08 | `text.c`, `near_actors.c`, `walkers_and_painter.c` / `awards_and_trials.c`, `puff_and_tile_fx.c` | farmhits / farmhits, lane3 |
| st09 | `kind_actors.c` / `ground_objects.c` | farmhits / lane3 |
| st0e | `ruins_actors.c` | swfix |

No row of the pool is under a live claim of another lane (lane3 m7-stgunblock5, swfix m7-swpromo1: other functions or files).

## The pool (rows over 60 lines in place)

| Row | Lines in place | Disposition |
|---|---:|---|
| st06 `Stg_track_place_record` | 66 | skipped: branch-changed (lane3) |
| st05 `Stg_hit_spin_step` | 67 | skipped: branch-changed |
| st04 `St04_step_face_player_message` | 71 | stays FUNCTIONAL: 71 -> 43 lines measured, not applied (below) |
| st0b `Stg_fx_spawn_radial_burst` | 72 | stays FUNCTIONAL: matched as FAKEMATCH, refused by the split rule, reverted (below) |
| st05 `Stg_route_choose_move_state` | 73 | skipped: branch-changed |
| st0e `Stg_watch_update` | 82 | not reached (time) |
| st0d `Stg_draw_slot_pair_spread` | 82 measured (90 by name in place) | FAKEMATCH(ps1-split, edited body), with st0b (below) |
| st0b `Stg_scroll_vram_strips` | 100 | skipped: tried by ovlpromo2 |
| st0a `Stg_ring_rows_emit_fade` | 103 | skipped: measured by ovlpromo2 |
| st0b `Stg_ring_rows_emit_fade` | 103 | skipped: ovlpromo1 tried the family |
| st0e `Stg_fx_sparks_update` | 103 | dropped by the brief |
| st00 `Stg_watch_update` | 105 | skipped: branch-changed (swfix) |
| st09 `Stg_watch_update` | 105 | not reached (time) |
| st05 `Stg_update_paired_actor` | 114 | skipped: tried by ovlpromo2 |
| st0b `Stg_draw_slot_pair_spread` | 118 (by name) | FAKEMATCH, with st0d |
| st0d `Stg_draw_slot_pair_spiral` | 128 | stays FUNCTIONAL: 128 -> 33 lines (628 B against 620), not applied (below) |
| st0e `Stg_fx_spawn_radial_burst` | 133 | stays FUNCTIONAL, with st0b |
| st08 `Stg_update_score_scene` | 140 | skipped: branch-changed (farmhits) |
| st09 `Stg_spawn_pass` | 145 | not reached (time) |
| st0b `Stg_draw_slot_pair_spiral` | 145 | stays FUNCTIONAL: same asm as st0d's; the st0d best form not applied |
| st0e `Stg_spawn_pass` | 145 | not reached (time) |
| st0a `Stg_ring_rows_emit_expand` | 164 | not reached (time) |
| st0b `Stg_ring_rows_emit_expand` | 164 | not reached (time) |
| st09 `Stg_spawn_pass_class21` | 179 | not reached (time) |
| st0d `Stg_camera_scene_step` | 200 | not reached (time) |

None of these rows has a MATCHING sibling in another overlay.

## Promoted

**`Stg_draw_slot_pair_spread` (st0b, st0d; 2 x 660 B), commit `92865fee8d`.** The form of `Stg_draw_slot_single` in the same
files: plain `StgPos` math, p's words read through `PS1_GET_HALF_PAIR_WORD` and the never-set `p.w` through `PS1_RESIDUE`
(R1/R2). Path: without the `sx`/`sz` temps 74 lines (616 B); with them 51 (652 B); the first packet's words stored directly
33 (660 B, score 208, register renaming only); then the two side angles as separate locals (`side1`, `side2`) MATCH. One
shared local `a` updated in place gave the 33 lines. A farm permuter job (`wl2wti5h`, 1800 s cap, it ended in 5 s) on the
33-line form found a score-0 output that computed the side angle into an extra copy before the `p.y` store; the committed form
takes no permuter text, only the plain two-local idea, which matches whether `side1` is computed before or after the `p.y`
store. (The brief limits the permuter to near-misses of 1-4 lines; this job ran at 33 lines of register renaming.)

## Kept FUNCTIONAL

**`Stg_fx_spawn_radial_burst` (st0b, st0e; 2 x 520 B): MATCH as FAKEMATCH(ps1-split), refused, back to FUNCTIONAL.**
Commit `ea1ace68fb` took the form of the MATCHING sibling `Stg_fx_spawn_arc_burst` (commit 939ce6d598): one
`StgSparkRow *row` union pointer set in both arms of the kind test (form 2), and `PS1_SET_WORD_HALF` for the four halfword
stores into the StgFx words `f28` and `f2C` (R1). diff.py MATCH for both copies, `make check` green, functests PASS. Its
marker ran over two lines, so `fakematch --check` saw no marker and the body went unchecked until `016462836c` put the marker
on one line. Then `fakematch --check` and devicelint refused it (5 findings per copy): `row` is set in each arm and read after
the join, and the split rule proves no set there (`tools/devicelint.py` `_Flow`: "two arms that both set it" is not proven).
A set that dominates the reads moves the table address above the branch: `row` set to the B row before the `if` and to the A
row in the else arm, 8 lines (`lui`/`addiu`/`addu` of `D_8011BE0C` hoisted); `row` set to the A row before the `if`, 14
lines; a `?:` before the `if`, 33 lines (532 B); the five tail statements in both arms, 39 lines (524 B, no cross-jump).
`f6ed1d4e4b` reverts both commits; both bodies are BASE's again. Refused earlier: separate b/a pointers plus a `head` cast (97
lines); a nested `StgSparkHead head` member in the row types (radial 113 lines, and arc_burst went from MATCH to 3 lines).

**st04 `St04_step_face_player_message` (744 B): 71 -> 43 lines (score 2559 -> 1705), not applied.** A: `tail` declared before
`player` 64 (2310). B: `extern VECTOR Camera_follow_blend_position;` in place of the three s32 externs (main memcpys 16 B into it,
`src/main/camera.c`) 66. C: B plus `D_800A395A[1]` in place of `D_800A395B` 43. Left: the placement of the
`player->f00` read-modify-write in cases 0 and 3 (the target treats the player byte as conflicting with the `D_800A395A`
stores) and the load order of the `Player_work` byte at `B526D`. 43 lines is not a 1-4 line near-miss: no permuter job.

**st0d `Stg_draw_slot_pair_spiral` (620 B): 128 -> 33 lines (628 B against 620, score 1448), not applied.** The asm uses all
nine callee-saved registers: `side1` stays in s0 and is also stored to a stack halfword at sp+0x18 (reloaded with `lhu` for
`side2`); the s8 `steps` is spilled at sp+0x20; the packet colour and UV bytes (`r g b` = 0xA0 0xA0 0xF0, `u v` = 0x80 0x40)
are combined at run time, never folded, because they are assigned before the `steps < 0x11` join. Path: byte locals assigned
after the join 114 (576 B); assigned before it 96 (616 B); a second local `StgPos q` holding `side1` plus an `s16 radius` for
the second pass 65 (644 B: `fx` and `(StgRec *)record` were two pseudos, one spilled); one pointer with `(s8)fx->f0D` 36;
`side1 = (angle + 0x400 + steps * 16) & 0xFFF` 33. Left: cc1 reassociates `side2 = (q.x - 0x800 - steps * 32) & 0xFFF` into
`q.x - (steps * 32 + 0x800)` and schedules the `q.x` load before the `f0D` load (the target: `lhu`, `addiu -0x800`, then
`subu`); no form tried keeps it (a `u16` local, a `u16 q[4]` array, `StgPosUV`, `(u16)q.x`, `+ -0x800`, a split statement,
the `side2` statement moved around the `packet[6]` / `packet[8]` stores: 33 to 88 lines). The table read: `D_801124B0` holds
two words; a plain `D_801124B0[(s8)fx->f0D]` matches the MATCHING caller `func_8010B08C`, which indexes the same-sized
`D_801124A8` / `D_801124B8` with `rec->f0D`. Not a 1-4 line near-miss: no permuter job. st0b's copy (145 lines, same asm)
was not measured separately.

## In-place MATCH rows in `st00`-`st0f` (16) and their blockers

Branch-changed (10): st00 `Stg_entry_setup`, `St00_place_at_actor_point`, `Stg_breakable_tip_over`; st02
`Stg_init_sequence_actor_cd`; st05 `St05_init_landing_actor`, `St05_step_ground_wave`, `Stg_spawn_player_orbit_shot`; st06
`Stg_linked_slot_create`; st09 `Stg_init_actor_with_children`, `Stg_enemy_hit_step`.

Free, each with its logged blocker:

| Row | Blocker | Log |
|---|---|---|
| st05 `Stg_run_turn_countdown` | D2: the `countdown++; countdown--;` pair | `docs/hard/hard-m7-promo4.md:44` |
| st06 `Stg_path_mover_step` | D5/D6 pad with no same-overlay sibling | `docs/hard/hard-m7-ovlretry1.md:264` |
| st0b `St0b_step_cued_jitter` | alias-class cast `*(u32 *)((u8 *)rec + 0x24)`, Small Q4 | `docs/hard/hard-m7-promo2.md:31` |
| st0e `Stg_title_controller_init` | D14/D7, 24-entry extent, R3 | `docs/hard/hard-m7-promo1.md:46` |
| st0e `Stg_init_entry_object` | D5 frame pad, address across a call, raw `(u8 *)obj + 0x2C` D7, narrow copy | `docs/hard/hard-m7-promo5.md:32` |
| st0e `Stg_row_spawn_walk` | the `s8` latch; the asm shows no width | `docs/hard/hard-m7-promo5.md:34` |
