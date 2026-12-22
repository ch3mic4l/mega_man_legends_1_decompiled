# m7-retry11b r1: own-lane FUNCTIONAL retries (2026-11-03)

Base: `bb342436a8dc428611b0cc701f9654acd07ccdbc`; no master merge, as directed.
Two promotions, 844 B total: `Contact_move_target` (404 B) and `func_80030D30` (440 B).
Each uses one original main sibling covering the entire unused interval under the
2026-11-02 original-frame ruling and 2026-11-03 whole-gap restriction. Each has a
separate naming commit. No other source form is retained.

## New evidence and bounded probes

- `Contact_move_target`: original frame 0xA8; unused intervals +0x18..0x37 and +0x78..0x87.
  Original `func_8004BDC8` in the same unit alone leaves +0x10..0xAF unused: frame 0xC8,
  saves at +0xB0..0xC0 only, no formed stack address or frame-pointer alias, and all
  five callees take at most three arguments. This covers both complete intervals.
  Its original asm tier is irrelevant; no gap is inferred from padded C. Scratch
  NON_MATCHING comparison: 5 lines, score 25, 404/404 B (unit relocation drift).
  Fresh normal linked comparison: MATCH; `make check` byte-identical. Historical byte
  identity is the existing equivalence evidence; there is no standalone fixture for
  this function and this task makes no new independent PC-model claim.
- `func_80030D30`: original frame 0x40; position work at +0x10..0x1B, saves +0x28..0x3F,
  entire unused gap +0x1C..0x27. Original `func_8003EEC0` alone leaves +0x10..0x3F unused:
  frame 0x50, saves +0x40..0x4F only, no formed stack address, calls of at most four
  arguments. This reopens maintenth1's formerly refused 8-byte local (plus alignment). **Superseded 2026-11-08 (m7-sibdemote1 r1):** the user ruled on 2026-11-07 that a frame-gap sibling must be in the same source file; `func_8003EEC0` is in `actor_actions.c`, so this function is FUNCTIONAL again (`docs/hard/hard-m7-sibdemote1.md`).
  Baseline: 68 lines, score 3449, 412/440 B. An unsigned one-expression vertical
  correction with the array/shared gap gives 10 lines, score 205, 436/440 B.
  Computing the low-word scaled vertical component in its work slot before the
  correction gives 2 lines, score 10, 440/440 B (internal jump relocation drift).
  Fresh normal linked comparison: MATCH; `make check` byte-identical. All products,
  the scale shift and final subtraction retain unsigned low-word semantics; no signed
  overflow is introduced. Common result/branch structure follows the asm. The
  existing independent 64-bit instruction-model fixture stays registered, including
  endpoint and wrap cases; the original signed divide trap remains outside its
  defined-output domain.
- `func_80053B40`: original unused +0x20..0x27 is also covered by original
  `func_8004BDC8` alone. A two-word slot after `rect` reduces 106 lines/score 2769,
  1976/1980 B to 67 lines/score 2510, 1976/1980 B. Register/scheduling differences
  remain. Restored the unchanged FUNCTIONAL source; no score-only pad was retained.
- `func_80051F08`: original frame 0xF8, unused +0xC0..0xCF, C frame 0xF0. A
  conservative scan of original main frames found no single sibling covering that
  whole interval without a formed stack address. No frame pad was tried or retained.
- Other logged forms remain skipped. In particular, zero scratch scores for
  `func_8002DD1C`, `Contact_carry_position` and st00 `func_8010038C` are existing refused
  local-pair/parked-constant/carry-read forms, not new promotions. Repeated reads of
  one field, early one-use pointers, fake record views, uninitialized locals and
  empty do/while devices remain refused. No new ruling question.

## Family and ownership checks

`tools/families.py --json` finds no identical-body family for either promoted function.
The measured main pool includes the 304 B pair `func_8005AB78` / `func_8005B85C`;
no promotion or new form is claimed for either. No duplicate promotion is omitted.
Before every commit, source-file ownership was checked against `master...decomp`,
`lane3`, `lane6` and `swfix`; neither edited source file is busy. Both edited files
have no `master...lane4` diff. Protected/excluded functions and foreign code stay
untouched. No master merge, compiler-setting change, fixture edit or permuter run.

## Remeasurement

94 still-FUNCTIONAL/promotion bodies were measured, including all 51 assigned
`collide_moji_hud.c` bodies. Another 20 inventory rows were skipped as already MATCHING,
busy, or non-resolving duplicate unit spellings. These are scratch NON_MATCHING
comparisons with one compilation per unit; linked normal comparisons above are the
promotion proof. Scores can differ from earlier logs through unit relocation drift.
Every unpromoted row is unchanged FUNCTIONAL; its previous forms are not retried.

| Unit | Function | Scratch figures (ours/target) | Result / boundary |
|---|---|---|---|
| `main/model_tables` | `func_8002DD1C` | 0 lines, score 0, 76/76 B | Unchanged FUNCTIONAL: frame addiu sp placement; t0/t1 two-local form scores 0; excluded: local-pair copy device (devsweep2), no ruling covers it. |
| `main/collide_moji_hud` | `Contact_carry_position` | 0 lines, score 0, 464/464 B | Unchanged FUNCTIONAL: new named-constant probes above do not match; earlier device forms remain refused. |
| `st00/stage_entry_and_intro_cues` | `func_8010038C` | 0 lines, score 0, 524/524 B | Unchanged FUNCTIONAL. Early table-word read carried over scratchpad +0x4C store remains; field-read reorder alone does not permit it. |
| `main/debug_menu_items` | `Dbg_menu_step_headgear` | 4 lines, score 275, 720/720 B | Unchanged FUNCTIONAL: new named-constant probes above do not match; earlier device forms remain refused. |
| `main/request_screen_fx` | `func_80063BC8` | 5 lines, score 125, 100/104 B | Unchanged FUNCTIONAL: negative subscript D_800987B1[-1] before array object; excluded: UB OOB indexing. |
| `main/collide_moji_hud` | `Contact_move_target` | 5 lines, score 25, 404/404 B | MATCHING, 404 B normal-link MATCH; single original sibling covers both full gaps. |
| `main/actor_actions` | `Actor_stage_reset` | 5 lines, score 51, 528/528 B | Unchanged FUNCTIONAL: callee-saved store order in prologue; match needs dead new_var copy; excluded: device (dead copy steering regalloc, D5). |
| `main/actor_actions` | `func_8003EEC0` | 6 lines, score 225, 712/712 B | Unchanged FUNCTIONAL: delay-slot fill and a1/a0 operand order at call; excluded: scheduling, no ruling covers it. |
| `main/collide_moji_hud` | `func_8005B5D8` | 7 lines, score 325, 648/644 B | Unchanged FUNCTIONAL: display pointer loaded once for two reads; excluded: two reads of one field, no R9/R10 fit. |
| `main/model_tables` | `func_8002D464` | 8 lines, score 245, 84/84 B | Unchanged FUNCTIONAL: never-false branch scheduling device; excluded: scheduling device, no branch-free form. |
| `main/model_tables` | `func_8002D4B8` | 8 lines, score 245, 84/84 B | Unchanged FUNCTIONAL: array extern lui/addiu base sharing; excluded: D1 array extern addressing (scalar form UB). |
| `main/pool_bearing` | `func_80031D5C` | 9 lines, score 110, 112/112 B | Unchanged FUNCTIONAL: result in v1 vs a2/a3 regalloc; excluded: regalloc. |
| `st01/title_screen` | `Stg_entry_setup` | 9 lines, score 480, 340/340 B | Unchanged FUNCTIONAL. Early address/table-read device; 340 B st01/st02 family, not the protected 360 B F354 family. |
| `main/collide_moji_hud` | `func_80057A24` | 11 lines, score 520, 120/112 B | Unchanged FUNCTIONAL: parked constant and single-use pointer; excluded: device: parked constant, not a loop const. |
| `main/pool_bearing` | `func_80031F84` | 13 lines, score 96, 308/308 B | Unchanged FUNCTIONAL: prologue store order, result=0 place; permuter used unset local; excluded: UB/scheduling. |
| `main/collide_moji_hud` | `Moji_cmd_EC_swap_answers` | 14 lines, score 75, 548/548 B | Unchanged FUNCTIONAL: needs do{}while(0)/new_var wrapper; excluded: device: do-while(0) wrapper. |
| `main/model_tables` | `func_8002FA38` | 16 lines, score 435, 440/444 B | Unchanged FUNCTIONAL: prologue save order, dead alias pad local; excluded: scheduling device (alias pad). |
| `main/collide_moji_hud` | `func_80049C54` | 17 lines, score 330, 1028/1036 B | Unchanged FUNCTIONAL: s4/v1 allocation differs; excluded: regalloc dead end. |
| `st03/forest_script_dialog` | `func_8010AB8C` | 18 lines, score 839, 364/368 B | Unchanged FUNCTIONAL. Explicitly refused one-use pointer across calls in the 2026-11-02 ruling. |
| `main/collide_moji_hud` | `Moji_cmd_87_wait_color` | 20 lines, score 130, 204/204 B | Unchanged FUNCTIONAL: register numbering only; excluded: regalloc dead end. |
| `st00/interactive_objects` | `func_80107060` | 21 lines, score 693, 344/352 B | Unchanged FUNCTIONAL. D7: early single-use +0x308 pointer; no new distinct-field use. |
| `main/collide_moji_hud` | `func_8005382C` | 22 lines, score 118, 476/476 B | Unchanged FUNCTIONAL: new named-constant probes above do not match; earlier device forms remain refused. |
| `main/collide_moji_hud` | `func_80050400` | 22 lines, score 685, 1016/1032 B | Unchanged FUNCTIONAL: baseline best, no form helps; excluded: regalloc dead end. |
| `main/collide_moji_hud` | `func_8005B85C` | 24 lines, score 2130, 296/304 B | Unchanged FUNCTIONAL: slot kept in a1; b7D/w6C read twice; excluded: same field twice, D7 still applies. |
| `main/collide_moji_hud` | `func_8004B414` | 24 lines, score 1635, 408/440 B | Unchanged FUNCTIONAL: volatile first read steers order; excluded: device (volatile). |
| `main/collide_moji_hud` | `Moji_cmd_A5_aim_camera` | 24 lines, score 120, 528/528 B | Unchanged FUNCTIONAL: stack-residue word needed (PS1_RESIDUE); excluded: UB: stack residue. |
| `main/collide_moji_hud` | `func_80058F18` | 25 lines, score 630, 988/996 B | Unchanged FUNCTIONAL: sll/sra operand placed in delay slot; excluded: scheduling, no ruling. |
| `main/pool_bearing` | `func_800316BC` | 26 lines, score 1440, 124/120 B | Unchanged FUNCTIONAL: sw zero placement; extra pointer temp and dummy label; excluded: scheduling devices, D1 -G boundary. |
| `main/pool_bearing` | `func_80031734` | 27 lines, score 1445, 124/120 B | Unchanged FUNCTIONAL: D1 -G boundary: in-use word absolute vs gp_rel; excluded: D1 boundary. |
| `st00/sprite_palette_anim` | `func_8011917C` | 27 lines, score 1240, 528/540 B | Unchanged FUNCTIONAL. Earlier defined union word/byte buffer retained; address/add scheduling and register allocation remain. |
| `main/actor_actions` | `func_80042094` | 29 lines, score 762, 184/192 B | Unchanged FUNCTIONAL: held-value store placement; permuter 1-line form with else-branch store never committed; in: no MATCH, 27 lines (184 vs 192 B). |
| `main/start_menu` | `func_80060618` | 29 lines, score 358, 1256/1256 B | Unchanged FUNCTIONAL: regalloc swap plus do-while device; excluded: regalloc + device. |
| `main/collide_moji_hud` | `func_800598C8` | 30 lines, score 542, 628/636 B | Unchanged FUNCTIONAL: s3/s0 slot and frame 0x38 vs 0x30; excluded: regalloc dead end (r2: 22 lines in place, pad[4] 26). |
| `main/collide_moji_hud` | `func_8004AC8C` | 31 lines, score 1645, 500/508 B | Unchanged FUNCTIONAL: tail and branch shape; excluded: tail/branch shape, no ruling. |
| `main/request_screen_fx` | `func_80063C30` | 31 lines, score 823, 704/704 B | Unchanged FUNCTIONAL: frame 0x28 vs 0x20; excluded: r2 12 lines (score 728), frame already 0x28; lui+lb of D_800987B0[0] before the prologue; pointers survive calls (no Q2). |
| `st03/forest_script_dialog` | `func_8010AA28` | 32 lines, score 1098, 352/356 B | Unchanged FUNCTIONAL. Explicitly refused one-use pointer across calls in the 2026-11-02 ruling. |
| `main/collide_moji_hud` | `Hud_draw_life_gauge` | 34 lines, score 220, 824/824 B | Unchanged FUNCTIONAL: move s5,zero solely for a delay slot; excluded: device: unset local / early reset. |
| `main/actor_actions` | `func_800414F0` | 39 lines, score 1742, 596/604 B | Unchanged FUNCTIONAL: loop regs a3/t0 and early loads; X,Z,Y read order tried; excluded: ruling form tried hard-m7-mainuntried2.md:63. |
| `main/model_tables` | `func_8002D320` | 44 lines, score 2025, 232/228 B | Unchanged FUNCTIONAL: order of record address computations plus 0x10 frame from inlined helper; excluded: read order plus frame size, permuter no near hit. |
| `main/collide_moji_hud` | `func_800514FC` | 44 lines, score 900, 1144/1140 B | Unchanged FUNCTIONAL: original passes a0 only, callee reads a1: R2 not allowed; excluded: callee reads missing param, R2 fails. |
| `main/collide_moji_hud` | `func_8005DE28` | 45 lines, score 2120, 276/276 B | Unchanged FUNCTIONAL: Map_view_cell_size store scheduled after wrong load; excluded: scheduling, 13 store orders tried. |
| `main/collide_moji_hud` | `func_8005AB78` | 46 lines, score 1515, 300/304 B | Unchanged FUNCTIONAL: repeated state/cursor loads (same field twice); excluded: same field twice, D7 still applies. |
| `main/collide_moji_hud` | `func_8005D6E8` | 48 lines, score 4530, 124/216 B | Unchanged FUNCTIONAL: unused frame, byte-offset induction, cross-object index; in (Q4): r2 48 lines (124 vs 216 B); Q4 covers only the frame, the byte-offset induction, D_800BBD98 cross-object index and 8 stores for memset remain; stays FUNCTIONAL. |
| `main/collide_moji_hud` | `func_8005BFC0` | 48 lines, score 1530, 296/292 B | Unchanged FUNCTIONAL: quotient order and registers; excluded: regalloc dead end. |
| `main/collide_moji_hud` | `func_8005BCE4` | 51 lines, score 2970, 552/556 B | Unchanged FUNCTIONAL: gradient base scheduling and registers (pp++ form tried 10-31); excluded: regalloc/scheduling, R5 form already tried. |
| `main/start_menu` | `func_8006227C` | 53 lines, score 4005, 248/236 B | Unchanged FUNCTIONAL: goto retry tried, divide constant differs; excluded: R6 form already tried, still differs. |
| `main/pool_bearing` | `func_80031AA4` | 53 lines, score 1565, 328/328 B | Unchanged FUNCTIONAL: scalar extern for array object needed; excluded: UB scalar-for-array (user 2026-10-28). |
| `main/collide_moji_hud` | `Moji_cmd_CE_name_entry` | 55 lines, score 1513, 1320/1316 B | Unchanged FUNCTIONAL: register roles differ; excluded: regalloc dead end. |
| `main/actor_actions` | `Actor_seek_target` | 56 lines, score 330, 788/788 B | Unchanged FUNCTIONAL: one-cursor form regalloc only; two-cursor match was steering device; excluded: regalloc, no form left. |
| `main/collide_moji_hud` | `func_8004F44C` | 57 lines, score 888, 1136/1136 B | Unchanged FUNCTIONAL: tail sharing and store scheduling; excluded: scheduling, no ruling. |
| `main/collide_moji_hud` | `func_8004920C` | 58 lines, score 1977, 592/572 B | Unchanged FUNCTIONAL: copy/loop registers and frame; excluded: regalloc. |
| `main/start_menu` | `func_80062118` | 59 lines, score 1295, 340/356 B | Unchanged FUNCTIONAL: scheduling order; excluded: scheduling. |
| `main/start_menu` | `func_80062028` | 60 lines, score 3495, 252/240 B | Unchanged FUNCTIONAL: goto retry tried, hoisting differs; excluded: R6 form already tried, still differs. |
| `main/collide_moji_hud` | `func_80048EA4` | 66 lines, score 1207, 904/872 B | Unchanged FUNCTIONAL: copy/loop registers and frame; excluded: regalloc. |
| `main/collide_moji_hud` | `func_80051F08` | 66 lines, score 939, 1568/1568 B | Unchanged FUNCTIONAL; no single original sibling found for full +0xC0..0xCF gap. |
| `main/collide_moji_hud` | `func_8004E490` | 67 lines, score 2150, 704/704 B | Unchanged FUNCTIONAL: clip-edge registers; excluded: regalloc dead end. |
| `main/model_tables` | `func_8002EA50` | 67 lines, score 2240, 1096/1088 B | Unchanged FUNCTIONAL: regalloc, over 1000 B; excluded: regalloc/size. |
| `main/model_tables` | `func_80030D30` | 68 lines, score 3449, 412/440 B | MATCHING, 440 B normal-link MATCH after new original-sibling proof and defined work-array form; see probes above. FUNCTIONAL again since m7-sibdemote1 (sibling in another file, user 2026-11-07). |
| `main/collide_moji_hud` | `func_8004AF28` | 69 lines, score 1701, 720/696 B | Unchanged FUNCTIONAL: loop, callee and coordinate registers; excluded: regalloc dead end. |
| `main/collide_moji_hud` | `Moji_cmd_B8_answer_list_build` | 69 lines, score 2518, 928/928 B | Unchanged FUNCTIONAL: extra callee-saved register s6; excluded: regalloc dead end. |
| `main/collide_moji_hud` | `func_8004E750` | 71 lines, score 2195, 704/704 B | Unchanged FUNCTIONAL: clip-edge registers; excluded: regalloc dead end. |
| `main/collide_moji_hud` | `func_8005CCF4` | 73 lines, score 1890, 504/520 B | Unchanged FUNCTIONAL: frame 0x38 vs 0x30, division and packet-store scheduling; in (Q4): r2 50 lines (score 1708) with the pad, frame 0x38 matches, 504 vs 520 B (x kept in s6 + copy s3); searched before; stays FUNCTIONAL. |
| `main/collide_moji_hud` | `func_8004ECD0` | 77 lines, score 2360, 704/704 B | Unchanged FUNCTIONAL: clip-edge registers; excluded: regalloc dead end. |
| `main/model_tables` | `func_8002D50C` | 78 lines, score 1884, 1176/1172 B | Unchanged FUNCTIONAL: unwritten vector halves; over 1000 B; excluded: size and setting gap. |
| `main/collide_moji_hud` | `func_8005ACA8` | 78 lines, score 1635, 1964/1964 B | Unchanged FUNCTIONAL: absolute scalar vs gp-relative; excluded: D1 gp-relative gap. |
| `main/effect_scale_radial` | `Effect_draw_radial_lines` | 79 lines, score 3785, 924/928 B | Unchanged FUNCTIONAL: address and trig registers remain; excluded: regalloc. |
| `main/collide_moji_hud` | `func_80052B04` | 79 lines, score 1126, 1620/1620 B | Additional named FUNCTIONAL in assigned main file; inspect original frame evidence. |
| `main/collide_moji_hud` | `func_8004EF90` | 87 lines, score 4895, 428/448 B | Unchanged FUNCTIONAL: offsets hoisted up front (not R7), registers; excluded: scheduling/regalloc, not R7. |
| `main/collide_moji_hud` | `func_800497CC` | 87 lines, score 1097, 1120/1112 B | Unchanged FUNCTIONAL: register roles differ; excluded: regalloc dead end. |
| `main/collide_moji_hud` | `func_800501E8` | 88 lines, score 3209, 532/536 B | Unchanged FUNCTIONAL: block layout and register rotation; excluded: regalloc dead end. |
| `main/effect_scale_radial` | `func_800477A0` | 88 lines, score 3270, 1064/1064 B | Unchanged FUNCTIONAL: register/branch differences after typed forms; excluded: regalloc. |
| `main/start_menu` | `func_80061E0C` | 90 lines, score 3661, 552/540 B | Unchanged FUNCTIONAL: tag/store registers; entry pointer in s1 vs a3; excluded: regalloc dead end. |
| `main/start_menu` | `func_80061C50` | 96 lines, score 5235, 412/444 B | Unchanged FUNCTIONAL: regalloc and address folding; excluded: regalloc/address folding. |
| `main/model_tables` | `func_8002F420` | 99 lines, score 973, 1124/1124 B | Unchanged FUNCTIONAL: regalloc, over 1000 B; excluded: regalloc. |
| `main/collide_moji_hud` | `func_80049470` | 106 lines, score 3627, 768/764 B | Unchanged FUNCTIONAL: callback and result registers; excluded: regalloc dead end. |
| `main/collide_moji_hud` | `func_8005C2B8` | 106 lines, score 2175, 1132/1128 B | Unchanged FUNCTIONAL: gp-relative scalar vs absolute array; excluded: D1 gp-relative gap. |
| `main/collide_moji_hud` | `func_80053B40` | 106 lines, score 2769, 1976/1980 B | Unchanged FUNCTIONAL; new single-sibling gap probe 67 lines/2510/1976 B, restored; scheduling remains. |
| `main/start_menu` | `func_80061A2C` | 111 lines, score 7778, 528/548 B | Unchanged FUNCTIONAL: packet addresses folded into one base; frame 0x10 vs 8; excluded: regalloc dead end. |
| `main/collide_moji_hud` | `func_8004FF14` | 114 lines, score 5161, 744/724 B | Unchanged FUNCTIONAL: multiply order and registers; excluded: scheduling, no ruling. |
| `main/model_tables` | `func_8002E7A8` | 117 lines, score 6820, 548/680 B | Unchanged FUNCTIONAL: needs record-array struct work (8 files) and [] extern for counters; excluded: struct work, not a ruling. |
| `main/actor_actions` | `func_80040818` | 125 lines, score 4169, 760/724 B | Unchanged FUNCTIONAL: extra saved register, arm scheduling; 120 decl orders tried; excluded: regalloc. |
| `main/model_tables` | `func_8002D9A0` | 125 lines, score 7712, 824/740 B | Unchanged FUNCTIONAL: regalloc and scheduling of GTE code; excluded: regalloc/scheduling, 16 forms tried. |
| `main/collide_moji_hud` | `func_8004EA10` | 134 lines, score 6250, 660/704 B | Unchanged FUNCTIONAL: clip-edge registers; excluded: regalloc dead end. |
| `main/collide_moji_hud` | `func_8005E144` | 135 lines, score 985, 2228/2228 B | Unchanged FUNCTIONAL: register choice only; excluded: regalloc dead end (12 forms retried). |
| `main/collide_moji_hud` | `func_8004F150` | 138 lines, score 5965, 700/764 B | Unchanged FUNCTIONAL: regalloc and hoisting; excluded: regalloc dead end. |
| `main/collide_moji_hud` | `func_80051BE4` | 147 lines, score 12694, 704/804 B | Unchanged FUNCTIONAL: dispatch and retry registers; excluded: regalloc dead end. |
| `main/effect_scale_radial` | `func_80047354` | 153 lines, score 9548, 768/848 B | Unchanged FUNCTIONAL: gcc merges three identical tails of second switch; excluded: tail merging, no ruling. |
| `main/model_tables` | `func_8002EE90` | 157 lines, score 1433, 1304/1304 B | Unchanged FUNCTIONAL: absolute scalar vs array, D1 gap; excluded: D1 absolute scalar access. |
| `main/collide_moji_hud` | `func_8004B6AC` | 168 lines, score 5278, 1824/1820 B | Unchanged FUNCTIONAL: cc1 keeps addresses of 0xC2/0xD2/0xC4 in registers; excluded: regalloc dead end. |
| `main/collide_moji_hud` | `Moji_cmd_E9_number_entry` | 178 lines, score 5963, 1832/1828 B | Unchanged FUNCTIONAL: frame 0x80 vs 0x90; excluded: regalloc dead end. |
| `main/collide_moji_hud` | `func_80050C2C` | 199 lines, score 1000, 2256/2256 B | Unchanged FUNCTIONAL: regalloc; permuter hit only inside do-while(0); excluded: regalloc/device (do-while(0)). |
| `main/model_tables` | `func_8002E3D0` | 214 lines, score 14197, 992/984 B | Unchanged FUNCTIONAL: regalloc, hoisted constants in saved regs; excluded: regalloc. |
| `main/collide_moji_hud` | `func_8004A060` | 343 lines, score 2170, 3112/3116 B | Unchanged FUNCTIONAL: 3116 B, regalloc, tails; excluded: regalloc, size. |
| `main/collide_moji_hud` | `func_8004BDC8` | 1707 lines, score 96888, 9064/9532 B | Unchanged FUNCTIONAL: giant rewrite and allocation; excluded: regalloc dead end (9.5 KB). |
