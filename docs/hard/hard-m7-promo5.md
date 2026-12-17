# m7-promo5 r1: FUNCTIONAL -> MATCHING / FAKEMATCH promotions, the census's nearest rows (lane4)

BASE `36b869d958` (the Step 0 master merge). Census: `tools/functriage.py --measure` at BASE after `make expected`, 330 FUNCTIONAL rows;
128 in files no other branch changes, 202 `branch-changed` (decomp 69, decomp+lane3 52, decomp+lane3+swfix 4, decomp+swfix 53, lane3 16,
lane6 6, swfix 2). A file counts as changed by branch `<b>` only if `git diff master <b> -- FILE` is non-empty and
`git log --no-merges master..<b> -- FILE` lists a commit (decomp, lane3, lane4, lane6, swfix); the file is the one holding the function's
`INCLUDE_ASM` line. The 128 free rows were measured with `--measure --inplace`: 8 MATCH as written, 9 MATCH in place, 43 rows of 28 lines or
fewer in all. "In place" is `tools/diff.py` lines with the body moved out of its `#ifdef NON_MATCHING` (linked build); "nonmatching" is
`tools/diff.py --nonmatching`. The census's "(build failed)" in-place figures for main were re-measured by hand where a row was worked.

Item 1, promo4's branch-changed rows: the promo4 log lists 61; at BASE 60 are still branch-changed (decomp 15, decomp+lane3 20,
decomp+lane3+swfix 3, decomp+swfix 15, lane3 7) and one is free, st07 `Stg_entry_setup` (348 B, 9 lines): not committed, its form
uses the `include/ovl/stgrect.h` macros over `STAGE_RECT_TABLE` (item 2's open question) and it reads area 7 of the 7-entry `D_80105658` (R3).
Item 2: st00 `Stg_entry_setup` (524 B, in place MATCH) held as the brief says; no form of it committed.

## Promoted

| function | disposition | figure before -> after | note |
|---|---|---|---|
| shl_0a `Shl_update_ballistic_shell` (352 B) | FAKEMATCH(frame-pad, D12, ps1-split, edited body) | in place MATCH -> linked MATCH | `v`, `dir`, `out` unused frame locals (no same-file sibling); the two identical hit arms (D12); the high halfwords through `PS1_GET_WORD_HI_U16`; the shell's fields through the `Shl0aShellRec` kind type (form 2). `D_800D8F40[16]` is read at `(f0B & 7) * 2` and `+ 1`. Functest PASS (11,673,600 checks), a `display_pos.v` mutant killed (30,720). `90010c2a7e`. |
| st06 `St06_cutscene_stage_step` (2296 B) | FAKEMATCH(frame-pad, addr-across-call, edited body) | census `error` (stale expected) -> in place MATCH -> linked MATCH | `pad[4]` (frame-pad, no same-file sibling); `mode` holds D_800C356C's address across the calls in states 5 and 13 (addr-across-call). Inherited overrun fixed first: records 3-5 of the spawn table are read from the one base `D_80123EFC`, a 0x50-byte label; `ef6173e12b` makes it one 0x78-byte symbol (six 0x14-byte records, `D_80123F4C` was record 4). The word at +0x38 through the `St06CutsceneRec` kind type and `St06Req` with main `Stg_req`'s full field list (`0bdf8cfc22`). Functest PASS (94,040 checks), an f38 -> f34 mutant killed (36). `97408952cb`. |

## Worked, stay FUNCTIONAL

| function | disposition | figure before -> after | note |
|---|---|---|---|
| main `Camera_scene_step` (2616 B) | FUNCTIONAL | in place 22 -> linked MATCH (measure only, not committed) | `PS1_RESIDUE(vec[3])` (the unwritten fourth word) and `PS1_GET_HALF_PAIR_WORD(D_800B51C4[0], D_800B51C6[0]) != PS1_GET_HALF_PAIR_WORD(D_800B51DC[0], D_800B51DE[0])` for the hand word compare make it a linked MATCH. Held (R3, question): `func_80049C54` reads x, y, z from `&Camera_probe_origin`, and the original has three small objects there (`Camera_probe_origin/62/64`, stored gp-relative; one 8-byte SVECTOR symbol makes cc1 store +2/+4 through `lui at`, because aspsx 2.56 gives an extern no gp-relative symbol+offset: 55 lines, 2624 B; tried as `5aa9728d73`, undone by `5343c86770`). The split compare also reads one word across the two arrays D_800B51C4/C6 (a `PL_WORK` view of pos/pos2 gives 63 lines). `Camera_probe_vector` is now `s32[]` (its three words), dropping the `(s32 *)` cast. |
| shl_09 `Shl09_update_attachment_matrix` (732 B) | FUNCTIONAL | MATCH as written -> linked MATCH with the kind type | The R3 overlap (a MATRIX view over the declared f8C..fA8) is gone: `Shl09MatrixRec` declares the effect MATRIX at 0x8C (stgrec.h's `STG_REC_068_TO_08C` / `STG_REC_090_TO_0AC` / `STG_REC_0AC_GENERIC` splits, StgRec unchanged), committed in the FUNCTIONAL body (`3e1dbb7c74`). Held on shl_05 `Shl05_initialize_shot`'s question: the signed player byte +0x53C (`D_800B56EC`) picks a row of three 8-row tables and no write path proves it 0..7 (no `sb` to it in C or asm). Functest PASS (7,681), a `t[1]` mutant killed (512). |
| main `Tile_draw_by_depth` (424 B) | FUNCTIONAL | in place 18 -> 19 lines (416 B against 424) | `PS1_RESIDUE(v.pad)` for the pad the original never writes: the store goes, and cc1 then schedules differently; the a2/t0 tile register and the `D_8009886C` address register remain. |
| main `Stage_idx_break_cell_step` (648 B) | FUNCTIONAL | MATCH as written, not edited | Not only the frame pad: the IDX records (12 bytes at `STAGE_IDX`) and the scratchpad window words are read through hand casts and byte offsets; a typed IDX record is the lever. |
| main `Player_step_request` (704 B) | FUNCTIONAL | MATCH as written, not edited | `Player_request_hold_bits` (four words) indexed by the unchecked u8 `arg_a`: no caller bound is proven (R3). |
| st0e `Stg_init_entry_object` (1084 B) | FUNCTIONAL | census `error` -> in place MATCH, not edited | As st14's copy: D5 frame pad, addr-across-call, the raw `(u8 *)obj + 0x2C` pointer (D7) and the narrow copy `w2` of `v` (refused 2026-11-01, no allowed class). |
| st14 `Stg_init_entry_object` (1084 B) | FUNCTIONAL | in place MATCH, not edited | Same body and devices as st0e's. |
| st0e `Stg_row_spawn_walk` (700 B) | FUNCTIONAL | census `error` -> in place MATCH, not edited | The `s8` latch: the asm shows no width for it (s2 is only set and copied), so the narrow-counter ruling does not cover it. |
| st14 `Stg_row_spawn_walk` (700 B) | FUNCTIONAL | in place MATCH, not edited | Same as st0e's. |
| st1d `Subcity_request_area_reentry` (304 B) | FUNCTIONAL | in place MATCH (nonmatching 19); typed row 24 | The match reads `*(u16 *)(D_80115258 + row_offset)` over the 2-byte splat labels D_80115258..D_80115260 (bound overrun); a typed row form measured 24 lines. |
| shl_05 `Shl05_initialize_shot` (616 B) | FUNCTIONAL | MATCH as written, not edited | The signed player byte +0x51E selects one of eight rows without a proved range (the open question above). |
| shl_09 `Shl09_spawn_forward_effect` (244 B) | FUNCTIONAL | MATCH as written, not edited | Identical only with a local word/halfword union for the 16.16 sums: no ruling covers it. |

## Read, no new idea (kept as their newest rows)

| function | figure | note |
|---|---|---|
| st1a `St1a_actor_init_with_owner` (76 B) | 1 line | permuted 443k iterations earlier, no hit |
| main `Actor_draw_all` (500 B) | in place 2 (nonmatching 32) | the fixed-address substitution for a game extern is refused (11-04) |
| main `Map_draw_queued_tiles` (380 B) | in place 2 | `PS1_RESIDUE(v.pad)` 22 lines, a memmap address 32 (logged); farm `su0dox3i` no hit |
| main `Memory_range_zero` (20 B) / `Memory_range_is_clear` (40 B) / `Memory_range_clear` (24 B) / `Memory_clear_mask_bits` (52 B) | 2 / 3 / 4 / 7 | register choice; each has its farm runs (promo1, mainretry7) and no new form |
| main `Stack_*` helpers | 4-20 | skipped by the brief |
| shl_0d `Shl_append_beam_segments` (776 B) | 4 | hi/lo hazard nops; farm `smxyi4mc` no hit |
| st1d `Stg_spawn_pass_nodes` (1248 B) | 5 | `i = 1` scheduling; farm `vyy9eszb` best 290 |
| main `Boot_start_title_task` (64 B) | 8 | the D1 file-boundary question |
| logo `Logo_fade_setup` (480 B) | 9 | word stores over two undocumented bytes (ruling #17 covers only a halfword pair) |
| main `Start_reset_player_if_changed` (172 B) | 9 | D16 `lhu` over two byte elements |
| shl_06 `Shl06_initialize_spread_shots` (536 B) | 12 | `move a0,s0` placement, seven forms |
| main `Model_split_quad` / `Model_split_quad_copy` (1344 B) | 15 / 17 | allocation choices (promo4) |
| main `Player_start_hit_effect` (452 B) | 17 | cross-jumped arms |
| st1a `Stg_player_in_box` (104 B) | 17 | load scheduling |
| main `Memory_copy_blocks16` (56 B) | 12-18 | hand-asm shape |
| main `Cd_supervise` (336 B) | 19 | D7 address across several calls plus D1 allocation |
| main `Sound_mixer_step` (1024 B) | 19 | accumulator lifetimes |
| main `Thread_init_slots` (188 B) | 19 | the 0x100 base register |
| main `Map_walk_models_mode01` (416 B) | 20 | s5/s6 swap |
| main `func_8001B33C` (168 B) | 20 | its match overruns the 32 B table (R3) |
| main `Fade_draw_overlay` (268 B) | 21 -> 9 (frame-pad) | a2/a3 swap; farm best 30 earlier |
| main `Cd_read_buffer_start` (228 B) / `Sound_init` (436 B) | 23 / 25 | farm best 630 / 130 (permsweep1) |
| main `Start_down_menu_step` (1256 B) | 24 | choice-byte copy and the s1 tail |
| main `func_800176DC` (88 B) | 28 | hand-asm shape |

## Item 3 (farm permuter)

No job: every 1-4-line row (`St1a_actor_init_with_owner`, `Actor_draw_all`, `Map_draw_queued_tiles`, `Memory_range_zero`,
`Memory_range_is_clear`, `Memory_range_clear`, `Shl_append_beam_segments`) already has its farm runs with no hit or a ruling as its
blocker, and no new form came up for them; the two new linked matches (`Camera_scene_step`, `Shl09_update_attachment_matrix`) are held on
questions, not codegen.

## Questions

1. main `Camera_scene_step`: may a FAKEMATCH pass the first of three small objects (`Camera_probe_origin/62/64`, s16 each) to a callee that reads
   them as one point? The original is that shape (the gp-relative stores prove three symbols); everything else is in allowed classes.
2. shl_09 `Shl09_update_attachment_matrix` (and shl_05 `Shl05_initialize_shot`): does a table index read from a player byte need a proved
   0..7 range before FAKEMATCH, or is the 8-row extent enough?
