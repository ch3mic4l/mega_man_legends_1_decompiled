# m7-promo1 r1

FUNCTIONAL -> MATCHING promotions from the census's nearest rows (lane4, 2026-11-24). BASE `8b9c66cc33` (the Step 0 master merge).
Census: `tools/functriage.py --measure -j 8 --since 2026-11-19` at BASE (the first run measured nothing, `expected/` was stale
after the merge: `make expected`, then rerun): 337 FUNCTIONAL, 31 MATCH as written (14 with no devicelint finding), 155 rows at
28 differing lines or fewer. The pool was those rows minus the files another open branch changes (the brief's test: a non-empty
`git diff master <b>` **and** a `git log --no-merges master..<b>` commit, for decomp, lane3, lane6, swfix) and st00
`Stg_scaling_object_init` (decomp m7-neonmatch1). Every MATCH-as-written row in a free file already has an 11-22 or later hard row
naming a refused form that no newer ruling lifts (below), so the work went to the near rows whose blocker is codegen or a
reverted promotion.

Figures are `tools/diff.py --nonmatching` differing lines and score at BASE (the census figure; the scores from this task's runs).

## Promoted

| Function | Bytes | Before | After | Commit | Note |
|---|---:|---|---|---|---|
| st1a `Stg_cutscene_player_track_step` | 668 | FUNCTIONAL, 2 lines (score 20, ovlretry1) | FAKEMATCH(F1, edited body), diff.py MATCH | `0df00701b7` (StgMove `f00`), then the promotion | ovlretry1's F1 form (one-statement boundary around the age-zero `Stg_sequence_pair_select_second(7)` call, ruling 2026-11-18 (b)), reverted in `1ad9c158bd` only because lane4's m7-stgsingle2 claim on the file was unreleased then. Under ruling 23 that row is historical (Servbot `done`, no open fix round). The child's flags byte was `pad0[0]` of the `StgMove` view: struct work first names that byte `f00` (the record's flags byte, stored-lane ruling 2026-11-19; its only other user, `MainGate_cue_20_place_linked_actor`, takes it too; make check byte-identical). Functest `st1a_Stg_cutscene_player_track_step` PASS (394,992 checks). |
| main `Pool_take_classC0_object`, `Pool_take_classE0_object` (family) | 120 + 120 | FUNCTIONAL, 3 lines each (score 65, retry41m) | MATCHING, diff.py MATCH x2 | `7733df5f59` (ObjSlotHdr), then the promotion | The only gap was the +0x10 clear: the asm loads the in-use word above it, and cc1 lets a scalar fixed-address load pass a record member's store, not a cast store (the st09 finding above). A new record `ObjSlotHdr` (the cleared slot head: `ObjHdr`, `f07`, `f08`, `f0C`, `f10`, each byte proved by these clears; local to `game_80031618.c`, `PS1_LAYOUT` 0x14) takes that one store. The other clears keep the PS1-layout lane stores of the MATCHING sibling `Pool_take_classE0_object_at`: `f08`/`f0C` as members as well move above the in-use word's store too (7 lines, score 275), and the +2/+4 lanes through `PS1_SET_BYTE_PAIR`/`PS1_SET_BYTE_QUAD` give the same 7. devicelint `--tree src/main` and formlint: no finding for either. Functests `Pool_take_classC0_object` PASS (2,568 checks), `Pool_take_classE0_object` PASS (2,120 checks). Review (m7-promo1 r1, P2): one field through the view breaks the 2026-11-10 view rule (two or more fields). Fixed in m7-promo1fix r1 (`1c98bfc5a5`): a named `ObjSlotHdr *head` stores `f10` and the +6 byte as `hdr.mask` (the ObjHdr field; was `slot[6]`), two real fields, diff.py MATCH x2 (the +6 store stays last, it does not move), functests PASS (2,568 and 2,120 checks), make check green; the other lane clears as before. |

## Stay FUNCTIONAL (tried this task)

| Function | Bytes | Figure before -> after | Reason |
|---|---:|---|---|
| st09 `St09_init_ground_offset_actor` | 356 | 6 lines / 130 -> 6 / 130 (kept) | The only gap: the target loads `D_80098844` above the f35C/f360 word clears. A scalar fixed-address load may pass a struct-member store in cc1, not a store through the pair macro's cast, so the original cleared two 32-bit members there (the existing `StgWords35C` view reaches the MATCH, rec384f1). Carry Q2 temps for the table word: 18 lines / 865 (sub.flags moved), 22 / 1260 (sub.flags in place). Still blocked by the signed `(s8)f0D` index into the split columns `D_8011E948`/`D_8011E949` (R3 bound-overrun, ps1split1). Typing them as one pair array is shared-declaration work in st09 `text_801059D4.c`, which decomp changes. |
| shl_06 `Shl06_initialize_spread_shots` | 536 | 12 lines / 360 -> 12 / 360 (kept) | Each of the six draws puts `move a0,s0` after the mask instead of right after `rand()`. Measured: draw inline in the call argument 18 / 2490; `u32 spread` 12 / 360; `K + (rand() & 0x1F)` 12 / 360; mask then K in the argument 24 / 1920; raw `rand()` then mask in the argument 18 / 2490; `(f64 +- K) + spread` 30 / 1350. The level byte at PL +0x528 is also still a cast read. Farm `smx7nvr7` (ovlretry2): no hit. |
| main `Memory_range_zero` | 20 | 2 lines / 105 -> 2 / 105 (kept) | The cursor copy before `bne` (cgenpat1 post-increment copy). The goto retry loop (11-01 ruling) was not on record: `if (end != p) { p++; goto loop; }` 2 / 300, `if (end == p) return; p++; goto loop;` 2 / 300, `*p = 0; while (end != p) { p++; *p = 0; }` 4 / 265. |
| st17 `St17_init_random_drift_motion` | 668 | 24 lines / 175 (not edited) | The target keeps `rand()` in a0 and copies it to a1 (a0 in the f03 0/1 arm, a1 in the f03 2 arm). The body also holds hand casts that need fields or macros first (`*(u16 *)&rec->f98`, `*(s32 *)((u8 *)rec + 0xBC)` over fBC/fBE, `((s32 *)rec)[0xC8 / 4]`, raw +0x92/+0x96/+0x97). Not reachable in the box. Farm `smxtway9` (ovlretry2): best 25, no hit. |
| main `Actor_action_aim_target` | 712 | 6 lines / 225 (not edited) | One delay slot (`move a0,s0` against `li a1,2` around `Actor_manual_aim_requested`), but the whole body reaches the player record through `u8 *rec` with hand casts (`*(s16 *)(rec + 0x44)`, ...). Typing it as `PL_WORK` comes first (a separate task). |
| main `Start_reset_player_if_changed` | 172 | 9 lines (not edited) | Blocked as bytepair3 logged: one `lhu` over two elements of one byte array (D16, outside the pair-read macro's limits). |
| logo `Logo_fade_setup` | 480 | 11 lines (census, scratch; 7 linked, ubfree1) (not edited) | Needs two word stores over `Logo_scene`..+3 and `Logo_fade_level`..+3, where +2/+3 are unnamed bytes. User ruling #17 (2026-11-20) allows only a halfword pair over two documented `u8` globals. A word over four (two undocumented) is not covered: question in the report. |
| main `Memory_clear_mask_bits` | 52 | 7 lines / 65 -> 7 / 65 (kept) | Register choice only: the asm keeps the -1 in v0 and the loads in t0/t1. The literal `^ -1` folds to `nor` (44 B), so the -1 was a variable. Measured: `*dst &= (*src & *dst) ^ -1` 7 / 625 (44 B); swapped increments with `src != end` 8 / 635; post-increment loads 7 / 625; one `b` local 7 / 625; `m` temp with `src++` between 7 / 65; indexed `for` 11 / 1240; `for` counters with `ones` (pointer, indexed, count-down) 11-12 lines, 56-60 B; one-statement do-while with `ones` 7 / 65. |
| main `Table_lookup_entry` | 444 | 7 lines `--nonmatching` (all `j` targets; MATCH in place, its header) (not edited) | Its two forms stay refused (the store through `MEMMAP_PTR(ENTRY_NOT_FOUND_TRAP)`, 11-09; mainretry7). |
| main `Boot_start_title_task` | 64 | 9 lines (not edited) | The asm addresses the task record's words absolutely, cc1 through `$gp`: the D1 file-boundary question (docs/hard.md). |
| main `Bearing_step_toward_angle` | 112 | 8 lines / 105 (not edited) | Angle result register choice; farm `stz1dxn4` best 30 (mainretry7). |
| main `func_80031F84` | 308 | 5 lines / 25 (not edited) | The matching `u16 flag` parameter is refused (callers pass a word, retry10d); the score-0 farm hit reads an unset local. |

## MATCH as written, refused form unchanged (screened, not edited)

The rows of the census measured MATCH in files no other branch changes, with the blocker their newest row names (no ruling since
lifts it): main `Table_copy_row8` (refused two-local word copy), `Stage_idx_break_cell_step` (Frame R3), `Player_step_request`
(R3 bound-overrun); shl_05 `Shl05_initialize_shot` (open bound-overrun question); shl_09 `Shl09_update_attachment_matrix` (R3),
`Shl09_spawn_forward_effect` (local 16.16 union, refused 11-09); shl_0a `Shl_update_ballistic_shell` (frame slot from a sibling in
another overlay, refused 11-04, besides D12); st00 `Stg_breakable_tip_over`, st06 `St06_cutscene_stage_step` (D5/D6 pad, no
same-overlay sibling); st0e / st14 `Stg_row_spawn_walk` (the `s8` latch: the asm shows no width, so the narrow-counter ruling does
not cover it; st13's copy is in a branch-changed file); st0e `Stg_title_controller_init` (24-entry extent, R3); st0e / st14
`Stg_init_entry_object` (D5 frame, devsweep 11-24); st1a `Stg_transition_step` (overlap copy); st00 `Stg_slot_hit_reaction`,
`St00_place_at_actor_point`, st1a `St1a_actor_init_with_owner` (1 line: D10 pointer to a local; R3; a0/s0 reload, permuted 443k).

## Pool accounting

155 pool rows (76,232 B): 3 promoted (668 B FAKEMATCH, 240 B MATCHING), 12 tried or looked at and kept FUNCTIONAL, 18 MATCH-as-written screened (above), st00 `Stg_scaling_object_init` skipped (decomp m7-neonmatch1), 80 excluded `branch-changed` (39,604 B) and 41 not reached in the time box (20,308 B; their newest hard rows record codegen, refused forms or farm runs with no hit). The row lists are in [the m7-promo1 r1 section of framesib4](hard-m7-framesib4.md#m7-promo1-r1).

## Item 3: lane4's skipped names (skipped again)

decomp m7-mainname26 r1 (review tip `ecd36e4408`) was not in master at the start and was by 22:46, so master was merged again (`4c76d931c8`). mainname26 renamed none of the main names next to these hunks. Each rename was probed (`tools/rename.py func OLD NEW --unit U` in the tree, the result written to a dangling commit through a temporary index, the tree restored to HEAD, `git merge-tree --write-tree --name-only <branch> <probe>`, `src/`/`include/` conflicts beyond the HEAD baseline):

- **The four takeoff copies** (st00 `func_8010190C` -> `Stg_run_row_handler`, st05 `func_801068F4`, st06 `func_80108170`, st0c `func_80101968`): no merge-tree conflict, but in every copy one hunk is on a line naming, or next to a call of, `func_8001EC0C` / `func_8001F070` / `func_80017C30` (st00 `text_801010C4.c`:571 and :618, st05 `text_801060D4.c`:482, st06 `text_80107B94.c`:231, st0c `text.c`:841). decomp m7-mainname27 r1 (running) is renaming those three now (its row: Camera_step_scene_script, Scene_step_script_record, Fade_start_task; decomp's index holds the rename), so the hunks are next to a live claim's lines.
- **main `func_800318D8` -> `Pool_defer_class60_free`** (140 files): conflicts with farmhits in st0a `text_80108794.c` and `st0a_St0a_woods_boss_release.c` (lane1 m7-stgapply61fix r1, running).
- **main `func_80032488` -> `Actor_anim_step_primary_b`** (164 files): conflicts with farmhits (3 st05 files), lane3 (st06 x3, st16), lane6 (one st00 functest) and swfix (st06, st0b, st17), all running: branchclash would not be clean.
