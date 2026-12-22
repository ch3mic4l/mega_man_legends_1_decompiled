# m7-ovlpromo4 r1

Overlay FUNCTIONAL rows over 60 lines in place in `st00`-`st0f`, smallest first, starting with the rows m7-ovlpromo3 did not
reach (lane6, 2026-11-25). BASE `7ff06a234d` (the Step 0 master merge).

## Census

`tools/functriage.py --measure --inplace` at BASE (after `make expected`): 308 FUNCTIONAL rows in the overlays; `st00`-`st0f`:
90 rows, measured 13 MATCH as written (5 with no devicelint finding), 77 not. In place 11 MATCH and 2 build failures (below).

Branches: this task applies the section rule (`tools/branchclash.py` after each function's commit, revert and skip on a CONFLICT
in a game-code file), not the file rule. decomp's call renames (`Sce_flag_clear`, was `func_8001DCD0`; `Fade_start_task`, was
`func_80017C30`) touch almost every `st00`-`st0f` file, so a file-level skip would empty the pool. Before each try the rows'
line ranges were checked against `git diff -U0 $(git merge-base HEAD b) b` for decomp, lane3, swfix, lane4 and farmhits; st08
`Stg_update_score_scene` is the only remaining pool row whose lines a branch edits (decomp).

## The pool (rows over 60 lines in place)

| Row | Lines in place | Disposition |
|---|---:|---|
| st06 `Stg_track_place_record` | 66 | stays FUNCTIONAL: 66 -> 23 lines (by name) with st08's form, not applied (below) |
| st04 `St04_step_face_player_message` | 71 | skipped: the brief (tried by ovlpromo2/3, no new idea) |
| st0b `Stg_fx_spawn_radial_burst` | 71 | skipped: the brief (the radial-burst family) |
| st05 `Stg_route_choose_move_state` | 73 | not reached (time); ovlpromo2's 67-line note stands |
| st05 `Stg_hit_spin_step` | 74 | not reached (time); ovlpromo2's 58-line note stands |
| st0e `Stg_watch_update` | 82 | stays FUNCTIONAL: 82 -> 70 lines (1,216 B, size right), not applied (below) |
| st0b `Stg_scroll_vram_strips` | 100 | stays FUNCTIONAL: no form below 87 lines at the right size (below) |
| st0e `Stg_fx_sparks_update` | 103 | not reached (time) |
| st00 `Stg_watch_update` | 105 | stays FUNCTIONAL: the same asm as st0e's; not edited |
| st09 `Stg_watch_update` | 105 | stays FUNCTIONAL: the same asm as st0e's; not edited |
| st0a `Stg_ring_rows_emit_fade` | 110 | **MATCHING**, with st0b (`b055e94980`) |
| st0b `Stg_ring_rows_emit_fade` | 110 | **MATCHING**, with st0a |
| st05 `Stg_update_paired_actor` | 114 | not reached (time); ovlpromo2's 104-line note stands |
| st0d `Stg_draw_slot_pair_spiral` | 128 | skipped: the brief |
| st0e `Stg_fx_spawn_radial_burst` | 133 | skipped: the brief |
| st08 `Stg_update_score_scene` | 140 | skipped: decomp edits its lines (call renames) |
| st0b `Stg_draw_slot_pair_spiral` | 145 | skipped: the brief |
| st0e `Stg_spawn_pass` | 145 | waiting for swfix t435 (orchestrator 2026-11-25: swfix m7-swpromo2 matched st1d/st14/st1a and changes `include/ovl/stgspawnpass.h`) |
| st09 `Stg_spawn_pass` | 151 | waiting for swfix t435 |
| st0a `Stg_ring_rows_emit_expand` | 164 | **MATCHING**, with st0b (`7f6df028af`) |
| st0b `Stg_ring_rows_emit_expand` | 164 | **MATCHING**, with st0a |
| st09 `Stg_spawn_pass_class21` | 180 | waiting for swfix t435: it reads `StgSpawnMap` / `StgSpawnRow` from `include/ovl/stgspawnpass.h` |
| st0d `Stg_camera_scene_step` | 200 | matched in place (`a31be3635c`), reverted (`5af16e1f7e`): CONFLICT with decomp (below) |

No pool row is under a live claim of another lane. The st17 and st19 copies of `Stg_ring_rows_emit_expand` (same asm) are in
swfix's `st10`-`st1f` scope and were not edited.

## Promoted

**`Stg_ring_rows_emit_expand` (st0a, st0b; 2 x 668 B), commits `2807fd9c94` (type), `7f6df028af`, `ade3cb1402` ([sym]).**
164 lines in place -> MATCH. The ring's own halfword +0x98 goes through a kind type, `StgRingRec` (`include/ovl/stgring.h`,
docs/record-kinds.md form 2: the handler keeps `StgRec *` and casts at the one access). The form: a `u8` row counter (the asm's
`andi 0xFF` at each row index and at the `sltiu 0x18` test; `s32` gives 64 lines), `s16` locals for the phase, height, radius
and angle (formlint: as `s32` 79, 46, 72 and 57 lines), the colours set in each arm with blue = red, an `SVECTOR` point, and
the packet words stored in the order a store-order sweep found (`packet[4]` and `packet[3]` right after `packet[2]`). formlint
0 NEEDED without a comment, devicelint 0, functest `st0a_Stg_ring_rows_emit_expand` PASS (561 checks).

**`Stg_ring_rows_emit_fade` (st0a, st0b; 2 x 764 B), commits `b055e94980`, `d9a1ff1c5c` ([sym]).** 110 lines in place
(ovlpromo2 measured 103) -> MATCH with the expand form: the same locals, then in the in-window arm the base products first
(`height = start * (h / 16); radial = start * (r / 16);`) and the phase terms added after (`height += phase * (h / 32)`);
one sum per statement gave 58 lines. formlint figures as comments (`u8 i` as `s32`: 85 lines; `height`, `radial`, `angle`,
`phase` as `s32`: 45, 49, 34, 30), devicelint 0, functest `st0a_Stg_ring_rows_emit_fade` PASS (5,121 checks).

## Matched, then reverted

**st0d `Stg_camera_scene_step` (1,064 B): 200 lines -> MATCH in place (`a31be3635c`), reverted in `5af16e1f7e`.**
`tools/branchclash.py` after the commit: CONFLICT in `src/ovl/st0d/near_actors_and_awards.c` with decomp, whose `Fade_start_task`
rename (decomp `51123034e5`) edits two lines of the FUNCTIONAL body this rewrite replaces. The coder rule is revert and skip.
The matching form, for a task after decomp merges (a local patch copy is in the lane's `.team/`, gitignored):
- the five argument words as `u32 *words`; the PC-only memcpy helpers go;
- case 0 in the shape of st04 `Stg_talk_npc_wait_select` (MATCHING): the turn call repeated in the test and in each arm with
  its `(s16)` casts (formlint: 26 / 37 / 39 lines without them), the fourth camera word `PS1_RESIDUE`, as in st04/st0d
  `Stg_near_mode7_camera_begin`;
- case 2's variant switch written twice, one copy under `if (words[0] != 0x7FFFFFFF) { if (!(D_80098A58 & 0x08000000)) ... }`
  and one in the `else` (the asm has two copies; one switch after a `&&` test is 68 B short);
- case 5's flag call on two paths: `if (words[2] != 0x7FFFFFFF) { if (Sce_flag_test(words[2]) != 0) call; } else call;`
  (one `||` test: 29 lines);
- the camera request written through `Stage_request` declared `extern St0dReq Stage_request[];` (the form of st0d
  `St0d_set_boat_shop_entry_request`, and main's `Stg_req`): as the scalar globals `D_800C356C`... the entry's field reads were
  scheduled above the stores (44 lines); through a `St0dReq *` local the base sat in s2 (45). xdeclcheck then wants
  `src/ovl/st0d/boat_shop_scenes.c`'s `u8 Stage_request[]` declaration changed to the same type (its one user casts it).
make check was green, make pc-check exit 0, functest `st0d_Stg_camera_scene_step` PASS (101,073 checks), devicelint 0.

## Kept FUNCTIONAL

**st0e `Stg_watch_update` (1,216 B): 82 -> 70 lines (1,216 B, score 2285), not applied.** The second loop's edge test as
`(((1u << 31) >> (code[0] & 0x1F)) & ((cur ^ prev) & prev)) != 0` (82 -> 71), then `dz` declared before `dx` in the box test
(71 -> 70, size right). Left: in each of the four class cases of the first loop the target keeps `func_80036294`'s result in
v0 until after the edge test and then moves it to a0; ours copies it to a1 right after the call (5 lines per case); and the
`0x80000000` mask constant and the entry address swap s3 and s4. No change from: `object` declared at the top, per entry or
as `u8 *`; the case bodies as `if (edge == 0) { ... break; } goto notify;` or without `!= 0`; the mask-first test in the first
loop (95); inline box tests (87); `0x80000000u` (70); the edge into a local (87). 70 lines is not a near-miss: no permuter
job. st00 and st09 (105 lines in place, the same asm) were not edited; the st0e form would apply to them.

**st0b `Stg_scroll_vram_strips` (1,228 B): 87 lines by name (100 in place), not applied.** The target loads each packet
address into v1 and copies it to s0, and later reuses s0 for a copy of `scroll` that the second packet's `rc.h` store reads;
ours loads the packet straight into s0 and keeps the `scroll` copy in s5 (one more saved register). Tried: one `dm` for both
packets (79, 1,204 B), `scroll` as `u8` / `s16` / `u32` (145 / 81 / 87), `rc.h` before `rc.y` in the second packet (63 lines
but 1,196 B), the packet taken after the `rc` stores (87), and the st09 MATCHING sibling `Stg_vram_strip_scroll`'s form
(advance the scratchpad pointer, then `packet = new - sizeof`: 87, the same code).

**st06 `Stg_track_place_record` (396 B): 66 -> 23 lines by name (score 910), not applied.** st08's form (same asm) on st06
gives 23 lines; a `switch` on fD8 builds a decision tree (38). The target reloads both position words in every arm and keeps
the fD8 load after the first store; no store/read view changes that (`StgMotionArr` `values[0]` / `[2]` for the stores, the
read-modify-writes or both, a `s32 *fix` pointer: all 23). The farm hit that matches it is the refused self-store
(`docs/hard/hard-m7-ovlretry2.md`, D2).

## In-place MATCH rows in `st00`-`st0f` at BASE and their blockers

| Row | Blocker | Log |
|---|---|---|
| st00 `Stg_entry_setup` | D15 carry-temp; the `STAGE_RECT_TABLE` memmap address | `docs/hard/hard-m7-promo4.md:43` |
| st00 `Stg_breakable_tip_over` | D10, D5 | `docs/hard/hard-m7-ovlpromo3.md:108` |
| st05 `Stg_run_turn_countdown` | D2: the `countdown++; countdown--;` pair | `docs/hard/hard-m7-promo4.md:44` |
| st05 `St05_init_landing_actor` | the raw +0x440 view (D7) and its overlap | `docs/hard/hard-m7-ovlpromo3.md:109` |
| st05 `St05_set_message_value_by_count` | in place the build fails: the D8 view (R3) | census |
| st05 `St05_step_message_35` | in place the build fails: the D8 view (R3) | census |
| st06 `Stg_path_mover_step` | D5/D6 pad with no same-overlay sibling | `docs/hard/hard-m7-ovlretry1.md:264` |
| st06 `Stg_linked_slot_create` | a narrow copy / narrow parameter | `docs/hard/hard-m7-ovlpromo3.md:110` |
| st09 `Stg_init_actor_with_children` | D16 | `docs/hard/hard-m7-ovlpromo3.md:110` |
| st0b `St0b_step_cued_jitter` | alias-class cast `*(u32 *)((u8 *)rec + 0x24)`, Small Q4 (D10) | `docs/hard/hard-m7-promo2.md:31` |
| st0e `Stg_title_controller_init` | D14/D7, 24-entry extent, R3 | `docs/hard/hard-m7-promo1.md:46` |
| st0e `Stg_init_entry_object` | D5 frame pad, address across a call, raw `(u8 *)obj + 0x2C` D7, narrow copy | `docs/hard/hard-m7-promo5.md:32` |
| st0e `Stg_row_spawn_walk` | the `s8` latch; the asm shows no width | `docs/hard/hard-m7-promo5.md:34` |
