# Main FUNCTIONAL farm permuter pass (m7-mainretry7)

BASE `701fd985e7` (merge of master aa9a57e9f5). Dated 2026-11-22. Task m7-mainretry7 r1 (decomp).

## Triage (item 1)

Every main FUNCTIONAL function at BASE: 146 (`tools/functriage.py`, unit `main`; m7-mainretry6 triaged 149, three went FAKEMATCH there).
Blocker: the newest hard-log entry as summarised in m7-mainretry6's triage table. Farm record: `docs/hard*.md`, the m7-mainretry6
report and permsweep1's ledger (`~/MML1-swfix/.team/permsweep1-results.tsv`, not committed): many main rows of that sweep failed
before running (`expected/split/main/asm/*.s is older than symbols.us.main.txt`), so they have no farm run.
Classes: **run** (pure codegen, no farm run for its form, 1,000 B or less), **retry** (a ruling newer than m7-mainretry6's triage allows the
blocker: none; rulings 17-23 are a byte-pair store already used there, and naming/merge process), **stays** (R3 or another refused form,
a farm run already recorded, or over 1,000 B), **skip** (another lane holds its section: none; no open lane branch changes `src/main` or
`include` at BASE, `tools/branchclash.py` OK, and no live claim covers these functions).

| Function | Size (B) | File | Blocker (m7-mainretry6) | Class | Why / farm record |
| --- | ---: | --- | --- | --- | --- |
| `func_800177CC` | 20 | game_80017618.c | Inclusive fill cursor copy and backedge scheduling. | run | codegen; no farm permuter run recorded for its form; farm `stz1lq0x` (started 2026-11-22 21:33), best 5: no hit, stays FUNCTIONAL |
| `Stack_restore_scratchpad` | 24 | game_800155A4.c | Restores the live stack pointer before returning. | stays | farm run recorded: permsweep1 best 310; 400 |
| `Stack_restore_high` | 24 | game_80017618.c | Restores the live stack pointer without a copy back. | stays | farm run recorded: permsweep1 best 310; 400 |
| `Memory_range_clear` | 24 | game_80017618.c | Inclusive clear retains a cursor copy before the branch. | run | codegen; no farm permuter run recorded for its form; farm `su0dd3z4` (started 2026-11-22 21:33), best 20: no hit, stays FUNCTIONAL |
| `Stack_switch_scratchpad` | 32 | game_800155A4.c | Saves the live stack pointer and installs the scratchpad stack. | stays | farm run recorded: permsweep1 best 570; 600 |
| `Memory_range_is_clear` | 40 | game_80017618.c | Final-word scan, load/test allocation and branch scheduling. | run | codegen; no farm permuter run recorded for its form; farm `stzp1dla` (started 2026-11-22 21:33), best 0: hit refused (see "Hits" below) |
| `Memory_clear_mask_bits` | 52 | game_80017618.c | Register allocation in the forward overlap-safe mask loop. | run | codegen; no farm permuter run recorded for its form; farm `stz1pbvc` (started 2026-11-22 21:33), best 55: no hit, stays FUNCTIONAL |
| `Memory_copy_blocks16` | 56 | game_80017618.c | Block copy scheduling. The latest farm run found no hit. | stays | farm run recorded: permsweep1 best 180 |
| `Boot_start_title_task` | 64 | game.c | Word clear proves four TaskRec byte lanes (rulings 1 and 10). Try the split store without a D1 compiler change. | run | codegen; no farm permuter run recorded for its form; farm `stz1fyn6` (started 2026-11-22 21:33), best none: no hit, stays FUNCTIONAL |
| `Table_copy_row8` | 76 | game_8002D004.c | Bytes8 can split, but the match independently needs the refused two-local word copy. | stays | R3/refused: the match needs the refused two-local word copy (11-02) |
| `Stack_switch_high` | 80 | game_80017618.c | Captures the live stack pointer, changes stacks and jumps with the old bounds. | stays | architectural: live $sp capture and stack switch (permsweep1 rows failed before the run); no C form outside the 11-07 asm-macro ruling |
| `func_800176DC` | 88 | game_80017618.c | Block-copy loop scheduling. The latest farm run found no hit. | stays | farm run recorded: permsweep1 best 320; 350 |
| `Bearing_step_toward_angle` | 112 | game_80031618.c | Angle result register allocation. Early narrowing fails. | run | codegen; no farm permuter run recorded for its form; farm `stz1dxn4` (started 2026-11-22 21:33), best 30: no hit, stays FUNCTIONAL |
| `Moji_cmd_call_selected` | 112 | game_800485E4.c | Selection table result register and load-delay return. Retain selector and table reloads across the opaque call. | run | codegen; no farm permuter run recorded for its form; farm `stz2ly6v` (started 2026-11-22 21:33), best 0: hit refused (see "Hits" below) |
| `Pool_take_classC0_object` | 120 | game_80031618.c | Bitmap probe and word clear scheduling in a raw pool slot. No proved named pad field. | stays | farm run recorded: permsweep1 best 60 |
| `Pool_take_classE0_object` | 120 | game_80031618.c | Bitmap load and mask precede an overlapping word clear. No proved named pad field. | run | codegen; no farm permuter run recorded for its form; farm `stz1kksy` (started 2026-11-22 21:33), best 5: no hit, stays FUNCTIONAL |
| `Model_draw_jointed_pools_unflagged` | 144 | game_8002D004.c | Separate end pointers and backward sweep by 0x560. | stays | farm run recorded: permsweep1 best 190; 275 |
| `Cd_flush_marked_image_pages` | 152 | game_80017618.c | Hand-scheduled GTE code and address materialization. | stays | farm run recorded: permsweep1 best 2700 |
| `func_8001B33C` | 168 | game_80017618.c | Second cursor steps outside the 0x20-byte table. R3. | stays | R3 bound-overrun (second cursor outside the 0x20-byte table) |
| `func_80060DB8` | 172 | game_8005ECE0.c | Wider read across a byte table with unproved extent. R3. Ruling 17 covers stores. | stays | R3 bound-overrun / overlap (wider read across a byte table; ruling 17 covers stores only) |
| `Thread_init_slots` | 188 | game.c | Thread table setup and store scheduling. Latest farm sweep missed. | stays | farm run recorded: permsweep1 best 365; 395 |
| `func_80042094` | 192 | game_8003BE40.c | Register and scheduling gap. Latest farm sweep missed. | stays | farm run recorded: permsweep1 best 115; 65 |
| `func_8005D6E8` | 216 | game_800485E4.c | Typed cursor leaves shared-tail and record search scheduling differences. | stays | farm run recorded: permsweep1 best 3420; 3615 |
| `Cd_read_buffer_start` | 228 | game_80017618.c | Read setup and call scheduling. Latest farm sweep missed. | stays | farm run recorded: permsweep1 best 630 |
| `Start_pair_digits_draw` | 236 | game_8005ECE0.c | Packet drawing still differs in code size and allocation. Latest entry has a baseline measurement. | stays | farm run recorded: permsweep1 best 1565; 1695 |
| `Start_strip_digits_draw` | 240 | game_8005ECE0.c | Packet visibility skip changes write schedule and frame. | stays | farm run recorded: permsweep1 best 1460; 1470 |
| `Actor_test_pool_room` | 244 | game_800358F0.c | R3: negative byte indexing and wide stores into byte counters. | stays | farm run recorded: permsweep1 best 1515; 1740 |
| `Fade_draw_overlay` | 268 | game_80017618.c | Fade packet and branch scheduling. Latest farm sweep missed. | stays | farm run recorded: permsweep1 best 30 |
| `Hud_draw_sprite_coloured` | 292 | game_800485E4.c | Primitive stores can alias the display-word address. The working PC address-space read preserves that alias. | stays | farm run recorded: permsweep1 best 100 |
| `Stage_effect_pickup_test` | 296 | game_80043F34.c | Signed mode indexes beyond the named table. R3. | stays | R3 bound-overrun (signed mode index past the named table) |
| `Moji_sub_03_frame_place` | 304 | game_800485E4.c | State and cursor reloads plus corner load/store interleaving. Separate use required by D7 is absent. | stays | farm run recorded: permsweep1 best 10; 585 |
| `Moji_frame_step` | 304 | game_800485E4.c | Frame state dispatch and register allocation. Latest farm sweep missed. | stays | farm run recorded: permsweep1 best 590; 620 |
| `func_80031F84` | 308 | game_80031618.c | The callers supply a full-width argument. Early u16 narrowing is refused. | stays | R3 narrow-param (callers pass a full word; ruling 6 u16 flag) |
| `Shadow_queue_actor_unclamped` | 312 | game_8002C794.c | Height store and probe/branch scheduling. Allowed control flow still differs. | run | codegen; no farm permuter run recorded for its form (permsweep1 rows failed before the run: stale expected asm); farm (m7-mainretry7fix r1, scratch package with the alias as a plain array extern of the same symbol, see below): `sxf15ab0` (started 2026-11-23 07:10:26 UTC), base 1745, best 835: no hit, stays FUNCTIONAL |
| `Screen_curtain_draw` | 324 | game_800155A4.c | Height and packet-store scheduling. Volatile trial misses. | stays | farm run recorded: permsweep1 best 2645; 2675 |
| `func_8002C8CC` | 324 | game_8002C794.c | Post-probe height-store schedule. F1 trial still differs. | run | codegen; no farm permuter run recorded for its form (permsweep1 rows failed before the run: stale expected asm); farm (m7-mainretry7fix r1, same scratch package fix): `sxf1173h` (started 2026-11-23 07:10:26 UTC), base 1720, best 510: no hit, stays FUNCTIONAL |
| `func_80031AA4` | 328 | game_80031618.c | Load/store sequence spans separate globals. R3 covers the load. swfix has an active naming claim. | stays | R3 scalar-extern (10-28) |
| `Cd_supervise` | 336 | game_80017618.c | CD result-buffer address held across multiple library calls plus D1 allocation. | stays | D7 address across several calls (refused 11-11 11:25) plus D1 allocation |
| `func_8001E550` | 368 | game_8001DDE4.c | Unset locals are now eligible for a split, and swfix claims this function in m7-fnname5. | stays | farm run recorded: permsweep1 best 1185; 1510 |
| `Map_draw_queued_tiles` | 380 | game_800203A8.c | VZ rule resolves the pad read, and lane6 claims the function in m7-ubfree1. | run | codegen; no farm permuter run recorded for its form; farm `su0dox3i` (started 2026-11-22 21:34), best 6340: no hit, stays FUNCTIONAL |
| `func_80067E6C` | 396 | game_80064060.c | Register allocation and code size gap outside split-form scope. | run | codegen; no farm permuter run recorded for its form; farm `stzgs9ov` (started 2026-11-22 21:34), best 2225: no hit, stays FUNCTIONAL |
| `Map_walk_models_mode01` | 416 | game_800203A8.c | Model traversal allocation and scheduling. Latest farm sweep missed. | stays | farm run recorded: permsweep1 best 3010; 3140 |
| `Map_walk_models_mode23` | 416 | game_800203A8.c | Model traversal allocation and scheduling. Latest farm sweep missed. | stays | farm run recorded: permsweep1 best 3010 |
| `Nearobj_collide_pairs` | 416 | game_8003450C.c | The PS1 callee consumes inherited frame residue. Its native interface passes explicit state as an extra argument. | stays | farm run recorded: permsweep1 best 1935; 2030 |
| `Tile_draw_by_depth` | 424 | game_800203A8.c | VZ consumes 16 bits under ruling 13. Test omitting the pad store and reshaping the remaining address/index calculation. | stays | farm run recorded for the current form (mainretry6 `rl04bqvt` 6,650, `rlccvzgc` 6,135) |
| `Model_draw_jointed_pools` | 432 | game_800203A8.c | Two model pool sweeps plus addressing settings. Prior setting trial did not isolate collateral. | stays | farm run recorded: permsweep1 best 4110; 4295 |
| `Sound_init` | 436 | game_80017618.c | Sound initialization store order and register lifetimes. | stays | farm run recorded: permsweep1 best 130 |
| `Mesh_draw_gouraud_tris` | 436 | game_800203A8.c | Three cursors, fog bias reload and packet scheduling. | stays | farm run recorded: permsweep1 best 11140; 11145 |
| `func_8004B414` | 440 | game_800485E4.c | Scratch halfword rereads and negative arm scheduling. Volatile forcing is refused. | stays | farm run recorded: permsweep1 best 705 |
| `Table_lookup_entry` | 444 | game_8002D004.c | Literal fault store is refused. Break changes the exception. | stays | refused literal fault store (MEMMAP trap, 11-09) |
| `func_80061C50` | 444 | game_8005ECE0.c | Last-packet construction and dispatch retain allocation and scheduling differences. | stays | farm run recorded: permsweep1 best 1680; 1845 |
| `func_8004EF90` | 448 | game_800485E4.c | Scratchpad address hoisting and clip register allocation. | stays | farm run recorded: permsweep1 best 2715; 2800 |
| `Player_start_hit_effect` | 452 | game_8003545C.c | Unused 16-byte frame gap lacks qualifying evidence. Distinct arm addresses survive through Z store. | stays | farm run recorded: permsweep1 best 360; 375 |
| `Moji_start_slot_message` | 476 | game_800485E4.c | Prior branch-changed exclusion. No late-ruling blocker established. | stays | farm run recorded: permsweep1 best 30 |
| `Mesh_draw_gouraud_quads` | 484 | game_800203A8.c | Two streams and packet count timing. The closest candidate loses a potentially aliasing bias reload. | stays | farm run recorded: permsweep1 best 12155 |
| `Actor_draw_all` | 500 | game_800203A8.c | The outstanding difference is an address load for a game extern. Fixed-address substitution is refused. | stays | refused fixed-address substitution for a game extern (11-04) |
| `func_8004AC8C` | 508 | game_800485E4.c | Negate-arm register copy and epilogue scheduling. | stays | farm run recorded: permsweep1 best 460 |
| `Hud_draw_weapon_gauge` | 520 | game_800485E4.c | Unexplained frame difference. An unused 8-byte local does not close the size gap. | stays | farm run recorded: permsweep1 best 395; 770 |
| `Map_wall_resolve_corner` | 536 | game_800485E4.c | Bounded scratchpad and switch paths still differ in register and branch scheduling. | stays | farm run recorded: permsweep1 best 2045; 2075 |
| `Start_status_strip_draw` | 540 | game_8005ECE0.c | Packet tags and ordering-table reloads. Numeric-address trial lacks approval. | stays | farm run recorded: permsweep1 best 1465; 1620 |
| `Start_bar_draw` | 548 | game_8005ECE0.c | Sprite predicate, frame and packet-cursor scheduling. | stays | farm run recorded: permsweep1 best 3440; 3625 |
| `Actor_pools_update_distances` | 552 | game_800358F0.c | Pool update scheduling and coordinate loads. Snapshot misses. | stays | farm run recorded: permsweep1 best 2405; 2505 |
| `Moji_build_window_prims` | 556 | game_800485E4.c | Gradient record cursor and primitive pointer reread. | stays | farm run recorded: permsweep1 best 2190; 2265 |
| `Map_ground_height` | 572 | game_800485E4.c | Copy and loop registers plus frame. The fourth-word note concerns this function's caller. | stays | farm run recorded: permsweep1 best 760; 830 |
| `func_80038648` | 588 | game_80037534.c | Table-end index, loop shape and excess code size. | stays | farm run recorded: permsweep1 best 1790; 1810 |
| `StgFx_step_effect` | 592 | game_80043F34.c | Flag store and map effect dispatch scheduling. | stays | farm run recorded: permsweep1 best 1130 |
| `Moji_cmd_E4_answer_swap` | 636 | game_800485E4.c | Result register and text-field load. Volatile register forcing is refused. | stays | farm run recorded: permsweep1 best 180; 195 |
| `Moji_sub_0A_frame_flash` | 644 | game_800485E4.c | Ordering-table link allocation and load schedule. | stays | farm run recorded: permsweep1 best 235; 300 |
| `func_80037CD8` | 648 | game_80037534.c | Refused byte-offset arithmetic in the inner loop. | stays | refused in-loop scheduling temp (Frame R3, 11-11) |
| `func_8002E7A8` | 680 | game_8002D004.c | False exits in the exact spelling and table cursor allocation. | stays | farm run recorded: permsweep1 best 5950; 6095 |
| `Cd_state_read_range` | 688 | game_80017618.c | CD request offsets, ramp control flow and allocation. | stays | farm run recorded: permsweep1 best 3145; 3270 |
| `Math_steer_direction` | 696 | actor_anim.c | Vector selection branches, frame and matrix scheduling. | stays | farm run recorded: permsweep1 best 3625 |
| `func_8004AF28` | 696 | game_800485E4.c | Scratchpad source must be reread at the original point. Snapshot changes the behavior. | stays | farm run recorded: permsweep1 best 75 |
| `func_8004E490` | 704 | game_800485E4.c | Scratchpad address hoisting and clip register allocation. | stays | farm run recorded: permsweep1 best 450; 455 |
| `func_8004EA10` | 704 | game_800485E4.c | Scratchpad result hoisting and clip-bound local allocation. | stays | farm run recorded: permsweep1 best 385; 495 |
| `Player_step_request` | 704 | game_80063BA8.c | R3: typed request access still crosses an independently declared object bound. | stays | R3 bound-overrun (request access crosses an object bound) |
| `func_8003EEC0` | 712 | game_8003BE40.c | Single call-delay mismatch in the unwrapped body. Distinct mode snapshots do not resolve it. | stays | farm run recorded: permsweep1 best 175 |
| `func_80040818` | 724 | game_8003BE40.c | Probe lifetime and floor guard scheduling. | stays | farm run recorded: permsweep1 best 3040; 3070 |
| `Map_wall_resolve_diagonal` | 724 | game_800485E4.c | Multiply/denominator register allocation and call-delay scheduling. Volatile forcing is refused. | stays | farm run recorded: permsweep1 `otecfou2` score 0, refused: the hit only adds `dx++; dx--;` (cancelling operations, a scheduling device) |
| `Effect_draw_queued_squares` | 740 | game_8002D004.c | Unaccessed 12-byte inline-GTE frame hole with no approved device for this body. | stays | device-unruled: unaccessed 12-byte frame hole with no sibling (frame-gap rule) |
| `StgFx_spray` | 764 | game_80043F34.c | Effect spray loop and call scheduling. Latest permuter did not improve the seed. | stays | farm run recorded: permsweep1 best none |
| `Map_probe_ceiling` | 764 | game_800485E4.c | Direct scratchpad copy loses the alias-aware source read timing. | run | codegen; no farm permuter run recorded for its form (permsweep1 rows failed before the run: stale expected asm); farm `stzhqpy7` (started 2026-11-22 21:34), best 2550: no hit, stays FUNCTIONAL |
| `func_8004F150` | 764 | game_800485E4.c | Clip cursor register allocation and address hoisting leave a 64-byte gap. | run | codegen; no farm permuter run recorded for its form (permsweep1 rows failed before the run: stale expected asm); farm `stzi7v7b` (started 2026-11-22 21:34), best 5585: no hit, stays FUNCTIONAL |
| `Light_bake_item_faces` | 780 | game_80037534.c | Lighting maximum selection and scan scheduling. | run | codegen; no farm permuter run recorded for its form (permsweep1 rows failed before the run: stale expected asm); farm `stzh4y01` (started 2026-11-22 21:34), best 5735: no hit, stays FUNCTIONAL |
| `Load_screen_spin_step` | 796 | game_80017618.c | Bearing arithmetic and quad cursor allocation. | run | codegen; no farm permuter run recorded for its form (permsweep1 rows failed before the run: stale expected asm); farm `stzkt84j` (started 2026-11-22 21:34), best 3375: no hit, stays FUNCTIONAL |
| `Contact_run_queue` | 804 | game_800485E4.c | Contact cases 4 and 5 plus queue control flow and frame layout. | run | codegen; no farm permuter run recorded for its form (permsweep1 rows failed before the run: stale expected asm); farm `stzly8v9` (started 2026-11-22 21:34), best 6915: no hit, stays FUNCTIONAL |
| `Effect_scale_start` | 848 | game_80047318.c | Known word write combines the MATRIX diagonal lane and SDK padding (R1). Try split stores with the existing overlap-sensitive paths. | run | codegen; no farm permuter run recorded for its form (permsweep1 rows failed before the run: stale expected asm); farm `stzxr76r` (started 2026-11-22 21:34), best 2655: no hit, stays FUNCTIONAL |
| `Scene_draw_step` | 852 | game_800203A8.c | Scene pool traversal, frame-timer and register scheduling. | run | codegen; no farm permuter run recorded for its form (permsweep1 rows failed before the run: stale expected asm); farm `stzytsti` (started 2026-11-22 21:34), best 14365: no hit, stays FUNCTIONAL; sceneuse1 r5 (2026-11-24): its only scene access is the byte `D_800C4C48[0]` (Scene_work f00, a plain byte read); `Scene_work` is linked only in the overlays, so no retype applies; measured `tools/diff.py --nonmatching` 111 differing lines, 812 vs 852 B, body unchanged; funcretry1 r1 (2026-11-24): main now links `Scene_work` (main.aliases.ld, 0f9f35cdc4), so the read is the typed `Scene_work.f00` (6ed96a8c95, PS1 bytes identical); measured `tools/diff.py --nonmatching` 111 differing lines, 812 vs 852 B (unchanged): the scene byte was never the blocker, stays FUNCTIONAL |
| `func_80048EA4` | 872 | game_800485E4.c | Register allocation and the refused cursor increment device. | stays | farm run recorded: permsweep1 best 90 |
| `func_80037FB4` | 880 | game_80037534.c | Bytes 18 and 19 include a live shift count. A generic matrix pad store does not model these bytes. | stays | device-unruled: bytes 18/19 hold a live shift count, not a matrix pad (no split shape) |
| `Moji_cmd_B8_answer_list_build` | 928 | game_800485E4.c | Retained answer count, coordinates and flag register scheduling. | run | codegen; no farm permuter run recorded for its form (permsweep1 rows failed before the run: stale expected asm); farm `stzzj1q2` (started 2026-11-22 21:34), best 965: no hit, stays FUNCTIONAL |
| `Player_draw_prepare` | 932 | game_800203A8.c | Scratch cursor, shade gate and register lifetimes. | run | codegen; no farm permuter run recorded for its form (permsweep1 rows failed before the run: stale expected asm); farm `stzyph7s` (started 2026-11-22 21:34), best 9470: no hit, stays FUNCTIONAL; sceneuse1 r5 (2026-11-24): its only scene access is the byte `D_800C4C48[0]` (Scene_work f00, a plain byte read); `Scene_work` is linked only in the overlays, so no retype applies; measured `tools/diff.py --nonmatching` 116 differing lines, 860 vs 932 B, body unchanged; funcretry1 r1 (2026-11-24): `Scene_work.f00` typed read (main links the alias, 6ed96a8c95); measured 116 differing lines, 860 vs 932 B (unchanged), stays FUNCTIONAL |
| `Effect_draw_radial_mesh` | 936 | game_800203A8.c | Radial phase cursor and packet traversal allocation. | run | codegen; no farm permuter run recorded for its form (permsweep1 rows failed before the run: stale expected asm); farm `su02o4zb` (started 2026-11-22 21:34), best 4590: no hit, stays FUNCTIONAL |
| `Model_block_draw` | 984 | game_8002D004.c | Load and store scheduling on the GTE path. | run | codegen; no farm permuter run recorded for its form (permsweep1 rows failed before the run: stale expected asm); farm `su030hp8` (started 2026-11-22 21:34), best 28275: no hit, stays FUNCTIONAL |
| `Mesh_draw_colour_attributes` | 996 | game_800203A8.c | Face-loop allocation and packet store scheduling. | run | codegen; no farm permuter run recorded for its form (permsweep1 rows failed before the run: stale expected asm); farm `su06h6z9` (started 2026-11-22 21:34), best 20830: no hit, stays FUNCTIONAL |
| `Sound_mixer_step` | 1,024 | game_80017618.c | Mixer dispatch, accumulator and register lifetimes. | stays | over 1,000 B |
| `Stage_pickup_spray` | 1,028 | game_80043F34.c | Spray field copy and colour store ordering still miss with defined fields. | stays | over 1,000 B |
| `Map_edge_move_nearer` | 1,032 | game_800485E4.c | Near-edge move register allocation and shared tail. Farm search was documented. | stays | over 1,000 B |
| `func_80049C54` | 1,036 | game_800485E4.c | Prior branch-changed exclusion. No late-ruling blocker established. | stays | over 1,000 B |
| `Fx_grid_draw` | 1,040 | game_80064060.c | Grid packet traversal, dispatch and frame allocation. | stays | over 1,000 B |
| `Effect_scale_step_fade` | 1,064 | game_80047318.c | The +0x10 MATRIX word spans the diagonal half and SDK padding. Ruling 10 provides the split form. | stays | over 1,000 B; funcretry1 r1 (2026-11-24): BASE 72 differing lines (score 3220); the ruled split form for the matrix clears (`PS1_SET_HALF_PAIR` x4 + `PS1_SET_MATRIX_PAD_WORD` + three `t[]` words, then `m[0][0] = scale`) measured 179 lines, 1184 vs 1064 B (score 7472): worse, BASE body kept, stays FUNCTIONAL |
| `Stage_idx_apply_choices` | 1,068 | game_80037534.c | Target lhu reads two independent byte globals. R3. Ruling 17 covers stores. | stays | over 1,000 B; funcretry1 r1 (2026-11-24): BASE 60 differing lines, 1088 vs 1068 B (score 1052); the request bytes through the read macro `PS1_GET_BYTE_PAIR_HALF(Stage_downtown_setup_request[0], Stage_city_hall_setup_request[0])` (ps1-split R1) give the target's lhu and the size: 52 lines (score 287), the rest register choice in the table loops; farm permuter `upy3fk2k` (8 cores, 1500 s, `--where any`) from that form: base 235, best 195, no hit (the best duplicates a branch arm); BASE body kept, stays FUNCTIONAL |
| `Model_draw_jointed_block` | 1,072 | game_800203A8.c | Triangle and quad loop and projection scheduling even with typed stores. | stays | over 1,000 B |
| `Model_draw_block_bounded` | 1,088 | game_800203A8.c | Depth-bound calculation and fixed scratch slot allocation. | stays | over 1,000 B |
| `func_8002EA50` | 1,088 | game_8002D004.c | Absolute addressing for Pool_player_in_use is outside the D1 ruling. | stays | over 1,000 B |
| `Map_wall_probe` | 1,112 | game_800485E4.c | Scratch source can alias the target. Source snapshot and direct copy have different schedules. | stays | over 1,000 B |
| `Hud_step` | 1,128 | game_800485E4.c | GP-relative scalar versus absolute array address allocation. | stays | over 1,000 B; sceneuse1 r5 (2026-11-24): its only scene accesses are two reads of the byte `D_800C4C48[0]` (Scene_work f00, plain byte reads); `Scene_work` is linked only in the overlays, so no retype applies; measured `tools/diff.py --nonmatching` 99 differing lines, 1132 vs 1128 B, body unchanged; funcretry1 r1 (2026-11-24): both reads are now `Scene_work.f00` (main links the alias, 6ed96a8c95; functest checks the two names share the byte); measured 99 differing lines, 1132 vs 1128 B (unchanged), stays FUNCTIONAL |
| `Map_edge_move` | 1,136 | game_800485E4.c | Shared-tail, arithmetic and scratch-store scheduling persist after allowed F1. | stays | over 1,000 B |
| `Map_trigger_lookup` | 1,140 | game_800485E4.c | Original passes only a0. The callee reads a1. Unprototyped arguments are refused. | stays | over 1,000 B |
| `Mesh_draw_textured` | 1,152 | game_800203A8.c | Texture face-loop and packet scheduling. Latest searches did not start. | stays | over 1,000 B |
| `Effect_draw_queued_sprites` | 1,172 | game_8002D004.c | Line-path RTPT consumes the original unset third vertex. Trial R2 with the fixture's existing zero model. | stays | over 1,000 B; mainretry6 `rm17dfc0` 25,765 |
| `Debug_draw_crash_screen` | 1,228 | game.c | Exception register snapshot and display branch scheduling. | stays | over 1,000 B |
| `Model_draw_jointed_unflagged` | 1,252 | game_8002D004.c | Depth shift is already guarded. Remaining GTE and triangle scheduling. | stays | over 1,000 B |
| `Start_down_menu_step` | 1,256 | game_8005ECE0.c | Choice store width and delay-slot register assignment. | stays | over 1,000 B |
| `Stage_fade_step` | 1,296 | game_80043F34.c | Stage fade counter and field-store scheduling despite real halfword members. | stays | over 1,000 B |
| `func_8002EE90` | 1,304 | game_8002D004.c | Occupancy mask traversal and D1 absolute addressing outside the ruling. | stays | over 1,000 B |
| `Moji_cmd_CE_name_entry` | 1,316 | game_800485E4.c | Pad pair already has a ruled union word. Remaining input-loop register and tail scheduling. | stays | over 1,000 B |
| `Backdrop_draw_layers` | 1,320 | game_800203A8.c | Backdrop scanline and sprite loop register allocation. | stays | over 1,000 B |
| `Tile_split_quad` | 1,344 | game_800203A8.c | Already uses half-vector GTE semantics. Fixed-offset GTE and triangle loop scheduling still differ. | stays | over 1,000 B |
| `Model_split_quad` | 1,344 | game_800203A8.c | Current lane6 claim (m7-ubfree1). GTE16 applied in follow-up, with triangle allocation remaining. | stays | over 1,000 B |
| `Model_split_quad_copy` | 1,344 | game_800203A8.c | Ruling 13 already applied. Tri-loop scheduling and UV register assignment remain. | stays | over 1,000 B |
| `Model_draw_billboard` | 1,344 | game_800203A8.c | Ruling 13 already applied. Whole stack-word scheduling and frame remain outside the padding fix. | stays | over 1,000 B |
| `Nearobj_pick_screen_centre` | 1,444 | game_8003450C.c | Walker register lifetimes, frame and player cursor scheduling. | stays | over 1,000 B |
| `Contact_test_object` | 1,568 | game_800485E4.c | No single qualifying sibling establishes the old full frame gap. | stays | over 1,000 B |
| `Contact_push_out` | 1,620 | game_800485E4.c | Scratchpad Y address carried across calls and collision scheduling. | stays | over 1,000 B |
| `Load_screen_close_ring` | 1,624 | game_80017618.c | Ring countdown and quad-loop schedule. | stays | over 1,000 B |
| `Map_draw_tiles` | 1,700 | game_800203A8.c | Callee already sets vy on surviving paths. Bounds, register allocation and control flow remain. | stays | over 1,000 B |
| `Tile_draw` | 1,740 | game_800203A8.c | Hand-scheduled GTE and packet paths. Large linked gap persists. | stays | over 1,000 B |
| `Mesh_draw_sequential_colours` | 1,744 | game_800203A8.c | Packet tag mask allocation and store scheduling. | stays | over 1,000 B |
| `Mesh_draw_indexed_colours` | 1,796 | game_800203A8.c | Indexed attributes and packed colour store scheduling. Typing the vertex indices did not close the gap. | stays | over 1,000 B |
| `Map_collide_move` | 1,820 | game_800485E4.c | Typed scratch and defined correction stores still differ. Raw cell-address form lacks authority. | stays | over 1,000 B |
| `Moji_cmd_E9_number_entry` | 1,828 | game_800485E4.c | Directional repeat and signed pad tests still leave allocation and control-flow differences. | stays | over 1,000 B |
| `Tile_draw_subdivided` | 1,848 | game_800203A8.c | Complete projection-array store is already used. Hand-scheduled GTE and join ordering remain. | stays | over 1,000 B |
| `Moji_draw_window_background` | 1,964 | game_800485E4.c | The historical match accesses MojiDB.ot outside its bounds for layer -1. R3. | stays | over 1,000 B |
| `Moji_run_windows` | 1,980 | game_800485E4.c | Flag build order, DR_AREA load register and clip-rectangle address allocation. | stays | over 1,000 B |
| `Model_draw_entry_mode0` | 1,988 | game_800203A8.c | Clipping join layout, packet lifetimes and frame allocation. | stays | over 1,000 B |
| `Model_draw_entry_mode3` | 1,988 | game_800203A8.c | GTE depth stores, packet lifetimes and clipping frame layout. | stays | over 1,000 B |
| `Actor_anim_decode_frames` | 1,996 | actor_anim.c | Frame decode scheduling and packed activity field access. | stays | over 1,000 B |
| `Nearobj_pair_collide` | 2,060 | game_8003450C.c | PS1 uses inherited frame residue through a different call interface. R2 covers same-body unset locals. | stays | over 1,000 B |
| `Model_draw_entry_mode1` | 2,072 | game_800203A8.c | Typed scratch already applied. GTE register and packet scheduling remain. | stays | over 1,000 B |
| `Stage_trigger_test` | 2,256 | game_800485E4.c | Section scan and trigger dispatch scheduling, including table relocations. | stays | over 1,000 B |
| `Model_draw_entry_mode2` | 2,412 | game_800203A8.c | GTE and packet ordering differences persist with the authorized extern settings. | stays | over 1,000 B |
| `Camera_scene_step` | 2,616 | game_80037534.c | Unset vector lane is now eligible for a split. Lane6 has this function in m7-ubfree1 review. | stays | over 1,000 B; sceneuse1 r5 (2026-11-24): its only scene access is the byte `D_800C4C48[0]` (Scene_work f00, already a plain byte read); `Scene_work` is linked only in the overlays (include/scene.h), so no retype applies; measured `tools/diff.py --nonmatching` 96 differing lines, 2620 vs 2616 B, body unchanged; funcretry1 r1 (2026-11-24): `Scene_work.f00` typed read (main links the alias, 6ed96a8c95); measured 96 differing lines, 2620 vs 2616 B (unchanged), stays FUNCTIONAL |
| `Map_part_slope_height` | 3,116 | game_800485E4.c | Branch scheduling for the common stores of the ramp result. | stays | over 1,000 B |
| `Cd_state_read_chunks` | 3,236 | game_80017618.c | Typed ring indexing and cursor reuse do not close the header and destination scheduling gap. | stays | over 1,000 B |
| `Map_part_collide` | 9,532 | game_800485E4.c | Handwritten GTE and the large collision walk need independent codegen work. | stays | over 1,000 B |

Farm runs (item 2): `tools/permute_sweep.py --jobs 24 --seeds 1 --where any --time 25m --deadline 1800 --cores 8`, ledger in the task scratch (not committed), all 24 rows started 2026-11-22 21:33-21:35. 22 ran (2 hits, 20 no hit), 2 failed before submitting. Those 2 (`Shadow_queue_actor_unclamped`, `func_8002C8CC`) ran in the fix round m7-mainretry7fix r1 (below).

### The `__asm__` alias rows (m7-mainretry7fix r1, 2026-11-22)

import.py's C parser (pycparser) refuses `extern s32 Shadow_queue_count_view[] __asm__("Shadow_queue_count");` in `game_8002C794.c`. The tree's
source is unchanged. A scratch wrapper (task scratch, not committed) gives import.py a copy of the file, under the gitignored
`build/us/permute/`, where the alias line is `#define Shadow_queue_count_view Shadow_queue_count`, the scalar `extern s32 Shadow_queue_count;` is
`extern s32 Shadow_queue_count[];` and the other functions' scalar uses read `Shadow_queue_count[0]`. So the view and the count are still one symbol.
Check: each package's `base.o` has the same instructions and relocations for the function as the tree's `-DNON_MATCHING` object built
by the unit's pipeline, after normalising offsets and labels (0 differing lines of 94 and 98; the count is relocated against
`Shadow_queue_count`, with no `_view` symbol). The 1995/1803 and 1995/1808 figures first given here were `diff.diff_function` without the
linked ELF (symbols by name), so they are not `tools/diff.py`'s settings; the parity check below (m7-mainretry7fix2 r1) replaces them. Both runs: `tools/permute_farm.py`'s main through the wrapper,
`--time 25m --deadline 1800 --cores 8 --where any`, keys `@mml-m7-mainretry7fix-r1`. Both ended at the 1500 s permuter timeout
(rc 124). No hit, so item 3 has nothing to convert for these rows.

Score parity (m7-mainretry7fix2 r1, 2026-11-23). The package was rebuilt with the same alias rewrite (scratch script
`~/.cache/mml-tmp/mainretry7fix2/score.py`, not committed, deleted at the end), then each object was scored with `diff.diff_function`
against the expected unit object `expected/us/main/src/main/game_8002C794.c.o`, using the elf and original symbols from
`diff.diff_elf(root, unit, refuse_stale=True)` (`build/us/main.elf`, the splat symbol files): the same call and the same settings that
`.venv/bin/python tools/diff.py --nonmatching FUNC` makes. The tree object is `diff.compile_at_g(root, unit, None, out, nonmatching=True)`.

| Function | Package `base.o` vs unit object | Tree object vs unit object | `tools/diff.py --nonmatching` |
| --- | ---: | ---: | ---: |
| `Shadow_queue_actor_unclamped` | 2170 | 2170 | 2170 |
| `func_8002C8CC` | 1873 | 1858 | 1858 |

The code is identical for both functions. `objdump -dr` of the package `base.o` and of the tree object gives the same 159 lines for
`func_8002C8CC`, the same instructions and the same relocation types and symbols. Only the relocation offsets differ, because the
function starts at +0x0 in the package and at +0x130 in the tree object (+0x138 in the expected object). The 15-point gap is the
scorer's literal-address rule (`tools/reloc_resolve.py` `rewrite_dump`, the HI16/LO16 branch for an `abs` place). An expected-side
`%hi`/`%lo` relocation is shown as a literal immediate when the built object has no relocation at the *same section offset*. With the
function at +0x0, more of the expected object's `D_800ACE0x`/`Shadow_queue_count` relocations miss, so they read as `lui at,0x800b` against our
`%hi(...)` (6 expected-side rows here). `Shadow_queue_actor_unclamped` is at +0x0 in all three objects, so its scores agree. The earlier by-name
gap (1803 vs 1808) is the same kind of artifact: the in-section `j` (R_MIPS_26 against `.text`) is shown by its section offset, so
`j 98` (package, function at +0x0) differs from `j 1c8` (tree, +0x130). The package base does not differ in code, so the farm runs
`sxf15ab0` (best 835) and `sxf1173h` (best 510) stand, and neither needs a rerun.

Counts: run 24, stays 122.

## Hits (items 2 and 3), 2026-11-22

Neither hit is usable, so no conversion. Each function had a second farm run, seeded from the best honest hand form (2 seeds, same
settings, ledgers in the task scratch). Figures are `tools/diff.py --nonmatching` unless marked linked.

- **`Memory_range_is_clear`** (40 B, FUNCTIONAL baseline 3 lines). First hit `stzp1dla` (score 0): `new_var = -1; new_var2 = *first;`
  hoisted above the `for (;;)`. Compiled with the permuter's own `compile.sh`, its back branch is `bne a1,a0,<itself>` and never
  reloads `*first`, unlike the original, whose `bne` returns to the `lw`. The permuter's score ignores branch targets, so this is wrong code
  and a parked constant as well. Refused. Hand forms (45 min box): a `const s32 cleared = -1;` local held ahead of the loop (11-01
  named const local, with a loop): 3 lines (score 210), the closest form, so not better than the baseline. The same without `const`: 4 (220).
  A `result` local with breaks: 11 lines, 60 vs 40 B. `while (*first == result)`: 10 lines, 52 B. A `do { } while (last != first++)`
  form, with or without const: 5 lines, 44 B. A `goto` loop: 6 lines, 44 B. Operand-order swaps: 3-4. The hit verbatim in the build is 1 line (score 5).
  The seeded runs `svgtm1ur` and `svgtm9un` (start: the const form) both reached score 0 with the same out-of-loop
  `*first` read (one through `(double)`/`(long long)` casts and an assignment to a const local). Refused for the same reason.
  The blocker is register choice: the original holds -1 in v0 and the word in v1, so the -1 return needs no move. Stays FUNCTIONAL.
- **`Moji_cmd_call_selected`** (112 B). First hit `stz2ly6v` (score 0) and both seeded hits `svikx37y`/`svikxfp1` (score 0)
  change the callee's declaration in the permuter context: `void func_8001DA8C(u32 n);` becomes `volatile unsigned short` (first
  hit) or `volatile short` (seeded). That is a call through an incompatible type (R3 `incompatible-call`), so all three are refused. The typed
  form of its MATCHING sibling `Moji_cmd_C1_call` (`slot->stack2[slot->hC0++] = slot->w6C + 1;`, then the call and the table load) is
  byte-identical in the permuter's cut-down context with the real prototype (its seed #2 output is that form unchanged). In the
  whole file, cc1 picks `$2` instead of `$3` for the table entry (cc1 `-S` of both contexts compared), so the `li v0,1` does not fill the
  load delay: linked 4 lines, 116 vs 112 B (score 170). A flag temp before the store, a `depth` local or index casts
  (`(u32)`, `(s32)`, `& 0xFF`, pointer form): all 5 lines, 116 B. The typed form also indexes `stack2[8]` with the unchecked depth (the
  body's `PS1-layout` comment), so the FUNCTIONAL body keeps its PS1-layout store. Stays FUNCTIONAL. Lever: the file context
  that changes cc1's register choice (the cut-down context is byte-identical).
- **`Map_wall_resolve_diagonal`** (stays row): permsweep1's `otecfou2` score 0, noted in triage, only adds `dx++; dx--;`. Refused.
