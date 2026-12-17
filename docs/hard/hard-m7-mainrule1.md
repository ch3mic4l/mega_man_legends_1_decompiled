# m7-mainrule1: main FUNCTIONALs the 2026-11-01/11-02 rulings may re-open

Task m7-mainrule1 r1 (lane4). Census of every FUNCTIONAL function in `src/main/` outside the exclusions of the brief
(`func_80017618`/`func_80017668`, `func_8002DEEC`, `func_8002DE5C`, `func_8001FE38`, the 248 B frame family (overlays), and main
functions of a `tools/families.py` family with a copy outside main: `Frame_vsync_cb`). A function is **in** only when a 2026-11-01/11-02
ruling (`docs/lane-rules.md`, "Rulings") allows its recorded blocker. "Lines off" is the best earlier figure from the docs named in
"Earlier rounds", or `tools/diff.py FUNC --nonmatching` for the in rows (marked "measured"; that is the committed FUNCTIONAL body).
Sorted by lines off, then size; "?" (no figure recorded) last.

Counts: 209 FUNCTIONAL functions in the pool; **6 in**, 203 excluded (plus 3 excluded before the census).

r2 (rulings Q1/Q2/Q4 of 2026-11-02): the two held MATCHes committed. Of the 203 excluded rows, **5 re-opened "in (Q4)"** (80037CD8,
80035724, 80017B24, 8005D6E8, 8005CCF4), none for Q1/Q2; 2 Q4 candidates were mis-marks (800598C8, 80063C30: no frame gap) and 1 is
not proven (8002786C). None of the re-opened rows reached a MATCH.

## Census

| Function | File | Bytes | Lines off | Earlier rounds | Blocker | Re-opening ruling | Permuter run | In / excluded |
|---|---|---|---|---|---|---|---|---|
| `func_8002DD1C` | `game_8002D004.c` | 76 | 0 device form; 2 (honest Row8 copy, measured) | maineighteenth1,mainnear1,devsweep2 | frame addiu sp placement; t0/t1 two-local form scores 0 | - | y | excluded: local-pair copy device (devsweep2), no ruling covers it |
| `func_800433FC` | `game_800426F8.c` | 244 | 0 (mainfix1) | devsweep2,mainfix1,mainretry2,mainsmall1 | matches only with s32 pad[6] unused frame pad, no sibling | - | n | excluded: device (unused pad, D5) |
| `func_80038370` | `game_80037534.c` | 308 | 0 with u8 unused[0x60] (mainsecond1) | mainsecond1 | zero lines only with unused 0x60 frame pad, no sibling | - | n | excluded: device (unused pad, D5) |
| `func_80037CD8` | `game_80037534.c` | 648 | 0-8 (devsweep2) | devsweep2,mainretry3,mainfix1,mainnear1 | unused u8 pad[8] frame device plus 12*rec parked local | Q4 (pad[8] siblings Moji_cmd_87_wait_color, Moji_cmd_EC_swap_answers) | n | in (Q4): r2 best honest 34 lines; 0 only with `roff = rec * 12` set per iteration (ruling question); stays FUNCTIONAL |
| `Stage_choice_increment` | `game_80037534.c` | 132 | 1 (nearmiss1) | nearmiss1,mainfifteenth1,lane4g | operand order of address addu; only negated-index device matches | - | y | excluded: device (negated index) |
| `func_8003EEC0` | `game_8003BE40.c` | 712 | 1 (maintwentythird1) | nearmiss1,maintwentythird1,farmhits26,mainmid1 | delay-slot fill and a1/a0 operand order at call | - | y | excluded: scheduling, no ruling covers it |
| `StgFx_spray` | `game_80043F34.c` | 764 | 1 score 171 (mainbig2) | mainbig2 | prologue save order only | - | y | excluded: regalloc/prologue, permuter best 30 |
| `func_800177CC` | `game_80017618.c` | 20 | 2 (mainretry3) | mainretry3 | cc1 post-inc copy | - | y | excluded: cc1 codegen, no ruling |
| `func_80045FE4` | `game_80043F34.c` | 36 | 2 (mainbig4) | mainretry3,mainnineteenth1,mainbig4 | dead result copy and return delay slot; only empty branches match | - | y | excluded: device (redundant branch) |
| `func_80046008` | `game_80043F34.c` | 36 | 2 (mainbig4) | mainretry3,mainnineteenth1,mainbig4 | dead result copy and return delay slot; only empty branches match | - | y | excluded: device (redundant branch) |
| `func_800316BC` | `game_80031618.c` | 120 | 2 lines | mainold1,mainretry1,swfix19 | sw zero placement; extra pointer temp and dummy label | - | y | excluded: scheduling devices, D1 -G boundary |
| `func_80039B80` | `game_80037534.c` | 36 | 3 (devsweep1) | devsweep1,mainsecond1 | parked constant new_var, temp in v0 vs v1, no loop | - | n | excluded: parked constant outside R7 (no loop) |
| `func_800177F8` | `game_80017618.c` | 40 | 3-4 (mainretry3) | mainretry3 | constant/load registers; parked -1 | - | y | excluded: parked constant device |
| `Player_post_request` | `game_80063BA8.c` | 104 | 3 lines | mainseventh1,mainretry3 | negative subscript D_800987B1[-1] before array object | - | n | excluded: UB OOB indexing |
| `Moji_cmd_EC_swap_answers` | `game_800485E4.c` | 548 | 3 mainnear1 | mainnear1,nearmiss1,farmhits26 | needs do{}while(0)/new_var wrapper | - | y | excluded: device: do-while(0) wrapper |
| `func_800177E0` | `game_80017618.c` | 24 | 4 (mainretry3) | mainretry3 | post-inc copy plus parked -1 hoist | - | y | excluded: parked constant device |
| `func_80057A24` | `game_800485E4.c` | 112 | 4 mainbig4 | mainbig4,maintenth1,maintwentieth1 | parked constant and single-use pointer | - | y | excluded: device: parked constant, not a loop const |
| `func_800221E0` | `game_800203A8.c` | 380 | 4 (mainfourth1) | mainfourth1,lane6,farmhits26 | unset local read; aspsx patch declined | - | n | excluded: unset local read UB |
| `Actor_bone_pose_build` | `actor_anim.c` | 512 | 4 (mainsecond2) | devsweep2,mainsecond2 | unused 8-byte frame pad with no sibling | - | n | excluded: device (unused frame pad, D5) |
| `func_8005B5D8` | `game_800485E4.c` | 644 | 4 mainmid1 | mainmid1,mainnear1,farmhits26 | display pointer loaded once for two reads | - | y | excluded: two reads of one field, no R9/R10 fit |
| `Dbg_menu_step_headgear` | `game_80063058.c` | 720 | 4 lines | statefam1 | constant 2 parked (i = 2) after loops, not before a loop | - | y | excluded: parked constant outside R7 |
| `Camera_move_start_scene_hold` | `game_80037534.c` | 80 | 5 (devsweep1) | devsweep1,mainsecond1 | parked 0xFF constant int local plus address register sharing | - | n | excluded: parked constant outside R7 (no loop) |
| `func_8002D464` | `game_8002D004.c` | 84 | 5 lines | lane4b,maineighteenth1,mainretry3 | never-false branch scheduling device | - | n | excluded: scheduling device, no branch-free form |
| `Stage_choice_set` | `game_80037534.c` | 116 | 5 (nearmiss1) | nearmiss1,maineighteenth1,lane4h | same negated-index operand-order device | - | y | excluded: device (negated index / uninit local) |
| `func_80035508` | `game_8003545C.c` | 232 | 5 lines | mainnineteenth1,lane6,mainsmall1 | pad word sxy[2] no sibling shares | - | n | excluded: unused pad word |
| `func_8001AA8C` | `game_80017618.c` | 460 | 5 (maintenth1) | mainretry3,maintenth1,mainbig4,mainasm2,lane4g | needs early pointer into saved register | - | y | excluded: early address-taken device |
| `Actor_stage_reset` | `game_8003BE40.c` | 528 | 5 (mainsecond1) | mainsecond1 | callee-saved store order in prologue; match needs dead new_var copy | - | y | excluded: device (dead copy steering regalloc, D5) |
| `func_800133D8` | `game.c` | 64 | 6 (hard) | hard | D1 -G0 only | - | y | excluded: D1 compiler setting |
| `func_8002D4B8` | `game_8002D004.c` | 84 | 6 lines | compiler,mainsixteenth1,functd7 | array extern lui/addiu base sharing | - | y | excluded: D1 array extern addressing (scalar form UB) |
| `Title_toggle_stage` | `game.c` | 100 | 6-8 (mainsixteenth1) | mainsixteenth1 | scheduler lifts constant; R1 swap tried | - | y | excluded: ruling form tried mainsixteenth1 |
| `func_8001B33C` | `game_80017618.c` | 168 | 6-9 (mainsixteenth1) | mainsixteenth1 | hoisted -1 load order; device | - | y | excluded: parked constant device |
| `func_8005DE28` | `game_800485E4.c` | 276 | 6 mainsecond1 | mainsecond1,mainfix1,mainleast1 | Map_view_cell_size store scheduled after wrong load | - | y | excluded: scheduling, 13 store orders tried |
| `func_80031F84` | `game_80031618.c` | 308 | 6 lines | stops9 | prologue store order, result=0 place; permuter used unset local | - | y | excluded: UB/scheduling |
| `func_8001782C` | `game_80017618.c` | 52 | 7-8 (mainretry3) | mainretry3 | register allocation | - | y | excluded: regalloc dead end |
| `Moji_write_number` | `game_800485E4.c` | 176 | 7 (measured) | mainsecond1,lane4l,hard-ptrorder | li t2,1 hoisted above setup; parked const before loop | R7 named const local | y | in: **MATCH** (`c976ad3f7`) |
| `func_8001A6DC` | `game_80017618.c` | 104 | 8 (swfix21) | mainretry3,mainold1,mainleast1,swfix21,farmperm4 | missing moves; empty-do match is a device | - | n | excluded: empty do-while device |
| `func_800137D4` | `game.c` | 188 | 8 (mainninth1) | mainninth1 | a0/a1 register swap | - | y | excluded: regalloc dead end |
| `func_80015DB4` | `game_800155A4.c` | 308 | 8-18 (mainninth1) | mainninth1 | a0/a1 swap plus reload | - | n | excluded: regalloc dead end |
| `func_80039E50` | `game_80037534.c` | 348 | 8 (card-t9zy) | mainold1,mainretry3,mainninth1,mainnear1,card-t9zy | cc1 hoists CAMW(0xC) load above the 0x200 stores | - | y | excluded: scheduling, reorder already tried, not R10 |
| `Map_window_draw` | `game_800203A8.c` | 360 | 8 (mainfourth1) | mainretry3,mainfourth1,lane6 | stack-local store order and move s2,v0 | - | n | excluded: no ruling covers it |
| `func_80037FB4` | `game_80037534.c` | 880 | 8 not linkable (mainuntried3) | mainretry5,mainretry4,mainuntried3 | frame and vector/trig registers; 8-line form needs scalar extern for array | - | n | excluded: scalar extern for array (UB), regalloc |
| `Bearing_step_toward_angle` | `game_80031618.c` | 112 | 9 lines | mainold1,mainseventeenth1,mainsmall1 | result in v1 vs a2/a3 regalloc | - | y | excluded: regalloc |
| `func_80028DE0` | `game_800203A8.c` | 432 | 10 (mainuntried1) | mainretry3,mainuntried1,farmhits26 | do-while(0) wrapper and literal pointer, instruction order | - | n | excluded: device (do-while(0), C5) |
| `Contact_carry_position` | `game_800485E4.c` | 464 | 11 devsweep1 | devsweep1,mainthird1 | s32 i=0 parked constant, not loop constant | - | y | excluded: device: parked constant outside R7 |
| `Moji_start_slot_message` | `game_800485E4.c` | 476 | 11 swfix25 | swfix25,mainold1 | saved-register assignment s2/s3 | - | y | excluded: regalloc dead end |
| `func_80036C50` | `game_800358F0.c` | 240 | 12 (measured) | mainretry2,mainsmall1 | constant 1 parked in own register t1 before the loop; plain literal form 4 lines off | R7 named const local | y | in: **MATCH** (`26ecdfd93`), now `Nearobj_list_add` |
| `func_8002FA38` | `game_8002D004.c` | 444 | 12 lines | maineighth1,farmperm4 | prologue save order, dead alias pad local | - | y | excluded: scheduling device (alias pad) |
| `func_80012BC4` | `game.c` | 188 | 13 (mainretry3) | mainretry3 | gp/TCB register choice; cursor form tried | - | n | excluded: regalloc dead end; cursor tried |
| `func_80019210` | `game_80017618.c` | 692 | 13 (mainninth2) | mainninth2 | a1/a2 swap; parked constant device | - | y | excluded: parked constant device |
| `func_80037440` | `game_800358F0.c` | 244 | 14 lines | swfix25,hard | needs .sbss split per unit, D1 structural cut | - | n | excluded: D1 structural |
| `func_8001DA8C` | `game_80017618.c` | 580 | 14 (swfix21) | mainretry3,swfix21,functd7,card-t9zx,lane4c | mask/byte register roles | - | y | excluded: regalloc dead end |
| `func_80011C90` | `game.c` | 628 | 14 | hard | D1 volatile frame-count needs -G0 cut | - | n | excluded: D1 compiler setting |
| `func_80030D30` | `game_8002D004.c` | 440 | 15 lines | maintenth1,mainbig4 | unused frame slot, branch order | - | n | excluded: unused-frame-slot ruling |
| `func_800131FC` | `game.c` | 112 | 17-21 (mainretry1) | mainretry1,devsweep1 | parked zero-index constant; goto retry tried | - | y | excluded: ruling form tried mainretry1 |
| `func_80035724` | `game_8003545C.c` | 452 | 17 lines | mainsecond4,swfix24 | 0x38 frame needs unused pad local | Q4 (sibling func_800598C8, same 0x38 frame) | n | in (Q4): r2 15 lines, 432 vs 452 B (arm-tail cross-jump); searched before; stays FUNCTIONAL |
| `func_80049C54` | `game_800485E4.c` | 1036 | 17 mainsixteenth1 | mainsixteenth1,mainbig5,lane6 | s4/v1 allocation differs | - | n | excluded: regalloc dead end |
| `func_800176A4` | `game_80017618.c` | 56 | 18 (mainretry2) | mainretry2 | copy-loop shape | - | y | excluded: no ruling covers loop shape |
| `func_8002CB18` | `game_8002C794.c` | 196 | 18 (measured) | maineighteenth1,swfix24 | load order +6 before +8 | Q1 (local reused for a second value) | n | in (Q1): **MATCH** `4b107bdec`, `[sym]` `d2f281e52` |
| `func_80017B24` | `game_80017618.c` | 268 | 18-27 (mainretry1) | mainretry1 | frame gap / buf-mask swap; unused pad | Q4 (0x18 leaf-frame siblings func_80012E98, func_80012F78, Game_over_draw, func_80016FD4, func_80017094) | y | in (Q4): r2 9 lines (score 45) with `u8 pad[0x18]`, a2/a3 swap left; above 8, no permuter run; stays FUNCTIONAL |
| `func_8004B414` | `game_800485E4.c` | 440 | 18 mainretry3 | mainretry3,functd7,farmhits26 | volatile first read steers order | - | y | excluded: device (volatile) |
| `func_8002466C` | `game_800203A8.c` | 1344 | 18 (lane6) | lane6,farmhits26,mainbig3 | unset local read | - | n | excluded: unset local read UB |
| `func_80038648` | `game_80037534.c` | 588 | 19 with scalar asm alias (farmhits26) | mainfix1,mainuntried1,farmhits26 | scalar asm alias for array extern plus tail hoisting | - | n | excluded: scalar extern / duplicate asm alias (UB) |
| `func_80047354` | `game_80047318.c` | 848 | 19 not FUNCTIONAL (mainasm3) | mainretry4,mainretry3,mainbig4,mainasm3 | gcc merges three identical tails of second switch | - | n | excluded: tail merging, no ruling |
| `Moji_cmd_87_wait_color` | `game_800485E4.c` | 204 | 20 mainnineteenth1 | mainnineteenth1 | register numbering only | - | y | excluded: regalloc dead end |
| `func_8001E968` | `game_8001DDE4.c` | 384 | 20 lines | hard | do-while device | - | n | excluded: do-while device |
| `func_80058F18` | `game_800485E4.c` | 996 | 21 mainfifth1 | mainfifth1,mainretry3 | sll/sra operand placed in delay slot | - | y | excluded: scheduling, no ruling |
| `Stage_effect_pickup_test` | `game_80043F34.c` | 296 | 22 (mainold1) | mainold1,mainretry3,mainnineteenth1,mainnear1,farmhits26 | 2D table row pointers: honest forms farther, assigned-in-argument device | - | y | excluded: honest forms tried, device remains |
| `func_80024BAC` | `game_800203A8.c` | 416 | 22 (mainretry5) | mainretry5,mainretry3,farmhits26,mainuntried1 | relocations and loop registers | - | y | excluded: regalloc dead end |
| `func_800267AC` | `game_800203A8.c` | 416 | 22 (mainretry3) | mainretry3,mainfourth1,lane6,farmhits26,mainuntried1 | s5/s6 swapped, packed word a0 vs v1 | - | y | excluded: regalloc dead end |
| `func_80050400` | `game_800485E4.c` | 1032 | 22 mainbig5 | mainbig5 | baseline best, no form helps | - | n | excluded: regalloc dead end |
| `func_8002196C` | `game_800203A8.c` | 424 | 23 (mainninth1) | mainretry3,mainfix1,mainninth1,lane6 | unset pad read; negative offset; -G32 extern | - | n | excluded: unset local read UB |
| `func_80019DE0` | `game_80017618.c` | 436 | 23-25 (mainthird1) | mainthird1 | 0x7F/0xF load order; parked constants | - | y | excluded: parked constant device |
| `Light_fixed_models` | `game_80037534.c` | 468 | 23 (mainuntried2) | mainuntried2,swfix19 | +4+ item address needs a literal address | - | n | excluded: literal address (C5), no ruling |
| `func_800664BC` | `game_80064060.c` | 300 | 24 (measured, 296 vs 300 B) | mainretry1,hard | flag read order vs asm | Q2 (one-use pointer local, no call) | n | in (Q2): **MATCH** `25501f231`, `[sym]` `2cb345d08` |
| `Moji_cmd_A5_aim_camera` | `game_800485E4.c` | 528 | 24 devsweep2 | devsweep2 | stack-residue word needed (PS1_RESIDUE) | - | n | excluded: UB: stack residue |
| `func_800598C8` | `game_800485E4.c` | 636 | 24 swfix28 | swfix28,maintwentythird1 | s3/s0 slot and frame 0x38 vs 0x30 | - (r2 re-scan: not a gap, an extra saved s3) | y | excluded: regalloc dead end (r2: 22 lines in place, pad[4] 26) |
| `Light_stage_models` | `game_80037534.c` | 524 | 25 (mainretry5) | mainretry5,mainretry4,mainuntried2 | item/counter registers; 21-line form needs literal address | - | n | excluded: regalloc; literal address (C5) |
| `func_80031734` | `game_80031618.c` | 120 | 26 lines | swfix19,swfix23 | D1 -G boundary: in-use word absolute vs gp_rel | - | n | excluded: D1 boundary |
| `func_8001AEF0` | `game_80017618.c` | 1024 | 26 (mainfourteenth1) | mainfourteenth1 | voice-loop register roles | - | n | excluded: regalloc dead end |
| `Hud_draw_life_gauge` | `game_800485E4.c` | 824 | 27 mainninth2 | mainninth2 | move s5,zero solely for a delay slot | - | n | excluded: device: unset local / early reset |
| `func_800176DC` | `game_80017618.c` | 88 | 28 (mainretry3) | mainretry3 | load/store scheduling of 8-word copy | - | n | excluded: scheduling dead end |
| `func_8003A264` | `game_80037534.c` | 336 | 28 (mainretry5) | mainretry5,mainretry4,maintenth1 | source/global loads and copy registers | - | n | excluded: regalloc |
| `func_80042094` | `game_8003BE40.c` | 192 | 29 (measured, 184 vs 192 B) | mainninth1,swfix24,swfix22,farmperm4 | held-value store placement; permuter 1-line form with else-branch store never committed | R1 (store placement; check else store honest) | y | in: no MATCH, 27 lines (184 vs 192 B) |
| `func_8002D320` | `game_8002D004.c` | 228 | 29 lines | swfix27,swfix26,maineighteenth1 | order of record address computations plus 0x10 frame from inlined helper | R10 partial | y | excluded: read order plus frame size, permuter no near hit |
| `func_8001A968` | `game_80017618.c` | 292 | 29 device (swfix20) | mainretry3,mainsecond4,swfix20,swfix19,swfix23 | loop saved-register assignment | - | y | excluded: regalloc dead end |
| `func_80060618` | `game_8005ECE0.c` | 1256 | 29 lines | mainretry1 | regalloc swap plus do-while device | - | n | excluded: regalloc + device |
| `Cd_supervise` | `game_80017618.c` | 336 | 31 (d1lane1) | mainfix1,d1lane1,maineighth1,hard,compiler | scalar extern for array object is UB | - | y | excluded: scalar extern for array refused 10-28 |
| `func_8004AC8C` | `game_800485E4.c` | 508 | 31 mainretry3 | mainretry3,hard-ptrorder | tail and branch shape | - | y | excluded: tail/branch shape, no ruling |
| `Cd_enqueue_4_id` | `game_80017618.c` | 188 | 37 (devsweep2) | devsweep2,mainsecond4,mainretry3 | field forms schedule stores differently; word view fake | - | n | excluded: fake raw-word view |
| `func_8002786C` | `game_800203A8.c` | 884 | 37 (mainninth2) | mainninth2,mainmid1,lane6,hard | frame 0x68 vs 0x58; unused 16 B at sp+0x10 | Q4 not proven (r2) | n | excluded: Q4 not proven: Contact_carry_position has frame 0x68 / saved 0x50 and uses sp+0x10..0x2F as a live MATRIX; no main frame 0x68 / saved 0x40 has gaps 0x10-1F, 0x2C-2F, 0x34-3F |
| `func_80017734` | `game_80017618.c` | 152 | 38 (mainretry2) | mainretry2 | hand-written asm shape | - | n | excluded: hand asm |
| `func_80039630` | `game_80037534.c` | 440 | 38 (mainretry5) | mainretry5,mainretry4 | global references and final follow-player loads | - | n | excluded: regalloc/scheduling |
| `func_800414F0` | `game_8003BE40.c` | 604 | 39 (mainuntried2) | mainuntried2,mainmid1,ptrorder | loop regs a3/t0 and early loads; X,Z,Y read order tried | R10 tried | n | excluded: ruling form tried hard-m7-mainuntried2.md:63 |
| `func_8005BFC0` | `game_800485E4.c` | 292 | 40 mainretry3 | mainretry3,mainbig4 | quotient order and registers | - | n | excluded: regalloc dead end |
| `func_8005B85C` | `game_800485E4.c` | 304 | 40 mainretry1 | mainretry1,hard-ptrorder | slot kept in a1; b7D/w6C read twice | - | y | excluded: same field twice, D7 still applies |
| `func_80033F04` | `actor_anim.c` | 696 | 40 near-match (mainsecond4) | mainsecond4,lane6gap1 | single-member scalar view; gp_rel vs absolute extern | - | n | excluded: extern form / D1 |
| `func_80027678` | `game_800203A8.c` | 500 | 41 (mainretry5) | mainretry5,mainretry4,mainuntried2,swfix27 | frame, timer address load, relocations | - | n | excluded: no ruling covers it |
| `Map_cells_around_point` | `game_800485E4.c` | 480 | 42 (measured, 488 vs 480 B) | mainretry3,mainseventh1,functd7 | 13-line form uses unexplained store reorder plus do-while(0) around list assignment | R1 any-order independent stores (drop do-while) | y | in: **MATCH** (was `func_8004B1E0`) |
| `Stage_choice_setup` | `game_8003B5B4.c` | 764 | 43 lines | swfix20,mainmid1 | -G0 block absolute addressing, strength reduction | - | n | excluded: D1 -G0 |
| `func_800514FC` | `game_800485E4.c` | 1140 | 43 mainfifth1 | mainfifth1 | original passes a0 only, callee reads a1: R2 not allowed | R2 empty-paren call (rejected) | n | excluded: callee reads missing param, R2 fails |
| `func_80016E90` | `game_800155A4.c` | 324 | 44 (mainleast1) | mainleast1 | D1 scalar-vs-array lifetime | - | n | excluded: D1 compiler setting |
| `func_8005AB78` | `game_800485E4.c` | 304 | 46 mainretry3 | mainretry3,hard-ptrorder | repeated state/cursor loads (same field twice) | - | y | excluded: same field twice, D7 still applies |
| `func_8003AD14` | `game_80037534.c` | 1068 | 47 (mainfifth1) | mainfifth1,mainbig5,lane6 | outer/inner counter register pairing, slots at sp+0x58 | - | n | excluded: regalloc, no form left |
| `func_8005D6E8` | `game_800485E4.c` | 216 | 48 mainbig4 | mainbig4,maintwentieth1,maintenth1,lane4d | unused frame, byte-offset induction, cross-object index | Q4 (8 B frame: siblings func_80012988, Sce_flag_test, Stage_copy_halfwords, func_8002DD68, func_8005D39C) | n | in (Q4): r2 48 lines (124 vs 216 B); Q4 covers only the frame, the byte-offset induction, D_800BBD98 cross-object index and 8 stores for memset remain; stays FUNCTIONAL |
| `func_8005BCE4` | `game_800485E4.c` | 556 | 50 mainretry5 | mainretry5,mainretry4,mainsecond1 | gradient base scheduling and registers (pp++ form tried 10-31) | - | n | excluded: regalloc/scheduling, R5 form already tried |
| `func_8003450C` | `game_8003450C.c` | 416 | 51 lines | mainold1,mainfix1,mainthird1 | 2-arg call needs callee stale-stack read (UB) | R2 no: callee reads 3rd arg | n | excluded: UB stale stack |
| `Moji_cmd_CE_name_entry` | `game_800485E4.c` | 1316 | 51 mainbig2 | mainbig2 | register roles differ | - | y | excluded: regalloc dead end |
| `func_80031AA4` | `game_80031618.c` | 328 | 53 lines | mainold1,mainretry1,swfix19 | scalar extern for array object needed | - | n | excluded: UB scalar-for-array (user 2026-10-28) |
| `Actor_seek_target` | `game_8003BE40.c` | 788 | 56 (mainninth2) | mainninth2,lane6big16,farmhits26 | one-cursor form regalloc only; two-cursor match was steering device | - | y | excluded: regalloc, no form left |
| `func_8004F44C` | `game_800485E4.c` | 1136 | 57 mainuntried3 | mainuntried3,mainbig5 | tail sharing and store scheduling | - | n | excluded: scheduling, no ruling |
| `func_8004920C` | `game_800485E4.c` | 572 | 58 (mainretry4) | mainretry4,mainretry5,families3 | copy/loop registers and frame | - | n | excluded: regalloc |
| `func_8005ACA8` | `game_800485E4.c` | 1964 | 64 mainbig5 | mainbig5,lane6gap1 | absolute scalar vs gp-relative | - | n | excluded: D1 gp-relative gap |
| `func_80027BE0` | `game_800203A8.c` | 436 | 65 (mainretry5) | mainretry5,mainretry4,mainsecond2,hard | loop constants not hoisted, GTE masks | - | n | excluded: no ruling covers it |
| `func_80027D94` | `game_800203A8.c` | 484 | 65 (mainretry5) | mainretry5,mainretry4,mainsecond2,hard | primitive/GTE registers and tag-mask materialization | - | n | excluded: regalloc/GTE, no ruling |
| `func_800441CC` | `game_80043F34.c` | 592 | 65 (mainretry5) | mainretry5,mainsecond2,hard | kind branches, D5338 direct-symbol access, tails | - | n | excluded: regalloc/addressing |
| `func_8005CCF4` | `game_800485E4.c` | 520 | 66 mainretry3 | mainretry3,mainseventh1,functd7,hard-ptrorder | frame 0x38 vs 0x30, division and packet-store scheduling | Q4 (0x38 frame siblings func_8001BB4C, func_80033F04, func_80062118) | y | in (Q4): r2 50 lines (score 1708) with the pad, frame 0x38 matches, 504 vs 520 B (x kept in s6 + copy s3); searched before; stays FUNCTIONAL |
| `func_8001B89C` | `game_80017618.c` | 688 | 66-93 (mainretry4) | mainretry4,mainretry3,maineleventh1,lane6gap1,d1lane1 | D1 saved-register hoist | - | n | excluded: D1 compiler setting |
| `func_80048EA4` | `game_800485E4.c` | 872 | 66 (mainretry4) | mainretry4,mainretry3,lane6 | copy/loop registers and frame | - | n | excluded: regalloc |
| `func_800394AC` | `game_80037534.c` | 316 | 67 (mainretry5) | mainretry5,mainretry4,maineighth1 | gcc moves Vec16 copies, base registers, late loads | - | n | excluded: scheduling/regalloc, no ruling |
| `func_8004E490` | `game_800485E4.c` | 704 | 67 mainretry3 | mainretry3,mainretry4 | clip-edge registers | - | n | excluded: regalloc dead end |
| `func_80046B34` | `game_80043F34.c` | 1028 | 67 (mainbig5) | mainbig5,mainretry3,maintwentyfirst1,lane6 | register allocation only (product temp in t0) | - | n | excluded: regalloc |
| `func_8002EA50` | `game_8002D004.c` | 1088 | 68 lines | maintwentyfirst1,mainbig5 | regalloc, over 1000 B | - | n | excluded: regalloc/size |
| `func_8003606C` | `game_800358F0.c` | 552 | 69 lines | mainuntried1 | unreduced address vs strength reduction | - | n | excluded: strength reduction/address folding |
| `func_8004AF28` | `game_800485E4.c` | 696 | 69 mainretry5 | mainretry5,mainseventh1 | loop, callee and coordinate registers | - | n | excluded: regalloc dead end |
| `func_80039A60` | `game_80037534.c` | 288 | 70 (swfix24) | swfix24 | jump table at 4 mod 8 of .rodata | - | n | excluded: D1 rodata alignment |
| `func_8004E750` | `game_800485E4.c` | 704 | 71 mainretry4 | mainretry4,mainretry3 | clip-edge registers | - | n | excluded: regalloc dead end |
| `func_8002A6E8` | `game_800203A8.c` | 1152 | 71 parked form (mainsixth1) | mainsixth1,maintwelfth1,mainbig5,lane6 | hoisted link constants in saved registers | R7 partial | n | excluded: parked form tried, still 71 lines |
| `func_80063C30` | `game_80063BA8.c` | 704 | 72 lines | swfix27,mainseventh1,mainmid1 | frame 0x28 vs 0x20 | - (r2 re-scan: frame matches in place) | n | excluded: r2 12 lines (score 728), frame already 0x28; lui+lb of D_800987B0[0] before the prologue; pointers survive calls (no Q2) |
| `Moji_cmd_B8_answer_list_build` | `game_800485E4.c` | 928 | 72 mainretry5 | mainretry5,mainretry4,mainbig2 | extra callee-saved register s6 | - | y | excluded: regalloc dead end |
| `func_8002D50C` | `game_8002D004.c` | 1172 | 75 lines | mainthirteenth1,mainbig5,lane6 | unwritten vector halves; over 1000 B | - | n | excluded: size and setting gap |
| `func_80026B04` | `game_800203A8.c` | 1988 | 75 (mainthirteenth1) | mainthirteenth1,lane4k | unset v halves read by RTPT/LWC2 | - | n | excluded: unset local read UB |
| `func_8004ECD0` | `game_800485E4.c` | 704 | 77 mainretry4 | mainretry4,mainretry3 | clip-edge registers | - | n | excluded: regalloc dead end |
| `func_80052B04` | `game_800485E4.c` | 1620 | 79 mainuntried3 | mainuntried3,lane6 | cc1 keeps addresses of 0xC4/0xC2 in registers | - | n | excluded: regalloc dead end |
| `func_80035C90` | `game_800358F0.c` | 988 | 80 lines | lane4k,maintwelfth1,mainbig4 | frame 0xA8 vs 0x78 only with pad locals | - | n | excluded: pad locals device |
| `Effect_draw_radial_lines` | `game_80047318.c` | 928 | 81 (mainretry4) | mainretry4,mainbig4,mainasm3,lane4h | address and trig registers remain | - | y | excluded: regalloc |
| `func_80018BB8` | `game_80017618.c` | 1624 | 85-162 (lane6) | lane6 | register choice in draw loops | - | n | excluded: regalloc dead end |
| `func_8002AEE4` | `game_800203A8.c` | 996 | 86 device form (mainretry5) | mainretry5,maintwelfth1,mainbig4 | GTE loads, packet stores, hoisted constants, frame 0x18 vs 0x10 | - | n | excluded: parked constants / frame, no ruling |
| `func_8004EF90` | `game_800485E4.c` | 448 | 87 mainretry5 | mainretry5,mainretry4 | offsets hoisted up front (not R7), registers | - | y | excluded: scheduling/regalloc, not R7 |
| `func_800497CC` | `game_800485E4.c` | 1112 | 87 mainsixteenth1 | mainsixteenth1,mainbig5,lane6 | register roles differ | - | n | excluded: regalloc dead end |
| `func_80053B40` | `game_800485E4.c` | 1980 | 87 mainfifteenth1 | mainfifteenth1 | unused 8-byte frame slot (0x50 vs 0x48) plus scheduling | - | n | excluded: device: unused frame pad |
| `func_800501E8` | `game_800485E4.c` | 536 | 88 mainretry5 | mainretry5,mainclip1 | block layout and register rotation | - | n | excluded: regalloc dead end |
| `func_800477A0` | `game_80047318.c` | 1064 | 88 (stageasm48) | stageasm48,mainbig5,mainbig3,lane4l | register/branch differences after typed forms | - | n | excluded: regalloc |
| `func_80061E0C` | `game_8005ECE0.c` | 540 | 90 mainretry4 | mainretry5,mainretry4,mainsecond2 | tag/store registers; entry pointer in s1 vs a3 | - | n | excluded: regalloc dead end |
| `func_8002F420` | `game_8002D004.c` | 1124 | 93 lines | maintwentythird1,mainbig5 | regalloc, over 1000 B | - | y | excluded: regalloc |
| `func_8004441C` | `game_80043F34.c` | 1296 | 105 (mainfifteenth1) | mainbig5,mainfifteenth1,lane6 | f44 pointer a0 vs a2 register choice, kind 2 delay slot | - | n | excluded: regalloc |
| `func_80049470` | `game_800485E4.c` | 764 | 106 mainretry5 | mainretry5,mainretry4,maintwentyfirst1 | callback and result registers | - | n | excluded: regalloc dead end |
| `func_80061A2C` | `game_8005ECE0.c` | 548 | 111 mainretry4 | mainretry4,mainsecond2 | packet addresses folded into one base; frame 0x10 vs 8 | - | n | excluded: regalloc dead end |
| `func_8004FF14` | `game_800485E4.c` | 724 | 114 mainretry5 | mainretry5,lane6gap1 | multiply order and registers | - | n | excluded: scheduling, no ruling |
| `func_800238B4` | `game_800203A8.c` | 852 | 115 (mainretry5) | mainretry5,mainretry4,mainretry3,mainmid1 | load scheduling, frame, calls | - | n | excluded: no ruling covers it |
| `func_8002E7A8` | `game_8002D004.c` | 680 | 117 lines | mainretry5,swfix23 | needs record-array struct work (8 files) and [] extern for counters | - | n | excluded: struct work, not a ruling |
| `func_80027F78` | `game_800203A8.c` | 932 | 118 (mainuntried3) | mainretry5,mainretry3,mainuntried3,lane6 | typed fog/loop forms rejected; spill/reload | - | n | excluded: no ruling covers it |
| `func_80020BB4` | `game_800203A8.c` | 1700 | 118 (mainfourth1) | mainbig5,mainfourth1,lane6,lane6big16 | index shape, 12 B over | - | n | excluded: no ruling covers it |
| `Debug_draw_text` | `game_800203A8.c` | 1104 | 119 (mainsixth1) | mainretry3,mainsixth1,mainfix1,mainbig5,lane6 | D1 gp absolute vs array | - | n | excluded: D1 compiler setting |
| `func_8003A918` | `game_80037534.c` | 780 | 122 (mainretry5) | mainretry5,mainuntried2 | normal/scaling registers and frame | - | n | excluded: regalloc/frame |
| `func_80040818` | `game_8003BE40.c` | 724 | 125 (mainretry5) | mainretry5,mainninth2,lane6gap1 | extra saved register, arm scheduling; 120 decl orders tried | - | n | excluded: regalloc |
| `func_8002D9A0` | `game_8002D004.c` | 740 | 125 lines | mainretry4,mainbig4 | regalloc and scheduling of GTE code | - | n | excluded: regalloc/scheduling, 16 forms tried |
| `func_80029608` | `game_800203A8.c` | 1072 | 126 parked form (mainsixth1) | mainsixth1,mainbig5,lane6 | hoisted 0xFFFFFF and tag constants in saved registers | R7 partial | n | excluded: ruling form tried hard-m7-mainsixth1.md:10 still 126 lines |
| `StgFx_refill_spray_entries` | `game_80043F34.c` | 528 | 131 (mainseventh1) | mainretry3,mainseventh1,functd7 | loop form far off; unrolled forms need unexplained statement order | - | n | excluded: D1 -G boundary |
| `func_800289A0` | `game_800203A8.c` | 1088 | 133 (mainbig3) | maintwelfth1,mainbig5,mainbig3 | parked constants 0xFFFFFF/tags in saved regs, frame 0x38 vs 0x48 | - | n | excluded: parked constants; R7 form tried, sibling stays 126 lines |
| `func_8004EA10` | `game_800485E4.c` | 704 | 134 mainretry4 | mainretry4,mainretry3 | clip-edge registers | - | n | excluded: regalloc dead end |
| `func_8005C2B8` | `game_800485E4.c` | 1128 | 136 mainfifth1 | mainfifth1,mainbig5 | gp-relative scalar vs absolute array | - | n | excluded: D1 gp-relative gap |
| `func_8004F150` | `game_800485E4.c` | 764 | 138 mainretry5 | mainretry5,mainretry4 | regalloc and hoisting | - | y | excluded: regalloc dead end |
| `func_8005E144` | `game_800485E4.c` | 2228 | 141 lane6 | mainbig5,lane6,functd7 | register choice only | - | n | excluded: regalloc dead end (12 forms retried) |
| `func_80051BE4` | `game_800485E4.c` | 804 | 147 mainretry5 | mainretry5,mainretry4,mainuntried2 | dispatch and retry registers | - | n | excluded: regalloc dead end |
| `func_8002EE90` | `game_8002D004.c` | 1304 | 147 lines | lane6gap1,mainbig5 | absolute scalar vs array, D1 gap | - | n | excluded: D1 absolute scalar access |
| `func_8004B6AC` | `game_800485E4.c` | 1820 | 168 lane6 | lane6,mainbig5 | cc1 keeps addresses of 0xC2/0xD2/0xC4 in registers | - | n | excluded: regalloc dead end |
| `func_80024F30` | `game_800203A8.c` | 2072 | 176 (mainbig5) | mainbig5,maintwentyfourth1,mainbig3 | head-1 PC guard boundary | - | n | excluded: no ruling covers it |
| `func_80025900` | `game_800203A8.c` | 2412 | 177 (mainbig5) | mainbig5,maintwentyfifth1,mainbig3 | head-1 PC guard boundary | - | n | excluded: no ruling covers it |
| `func_80023144` | `game_800203A8.c` | 1320 | 179 (mainbig5) | mainbig5,lane6,g0-survey | 16 forms tried, baseline best | - | n | excluded: no ruling covers it |
| `Moji_cmd_E9_number_entry` | `game_800485E4.c` | 1828 | 179 mainbig2 | mainbig2,mainbig5 | frame 0x80 vs 0x90 | - | n | excluded: regalloc dead end |
| `func_80023EA8` | `game_800203A8.c` | 1988 | 185 (mainbig5) | mainbig5,mainfifteenth1,mainthirteenth1,mainbig3 | PC guard / unset v halves / regalloc cascade | - | n | excluded: unset local read UB |
| `func_800272D0` | `game_800203A8.c` | 936 | 209 (mainbig4) | mainretry4,mainretry3,mainbig4 | nested loop/register organisation | - | n | excluded: regalloc dead end |
| `func_80038894` | `game_80037534.c` | 2616 | 211 (maintwentysecond1) | maintwentysecond1,lane6 | unwritten 4-word blend vector (unset local) | - | n | excluded: unset-local read (UB) |
| `func_8002E3D0` | `game_8002D004.c` | 984 | 214 lines | mainretry5,mainretry4,mainasm3 | regalloc, hoisted constants in saved regs | - | n | excluded: regalloc |
| `func_8001BB4C` | `game_80017618.c` | 3236 | 227 (lane6) | mainbig5,lane6,d1lane1,hard | D1; a2/a3 swap of record pointer | - | n | excluded: D1 compiler setting |
| `func_80050C2C` | `game_800485E4.c` | 2256 | 228 lane6 | lane6 | regalloc; permuter hit only inside do-while(0) | - | y | excluded: regalloc/device (do-while(0)) |
| `func_80034EB8` | `game_8003450C.c` | 1444 | 241 lines | lane6 | SVECTOR unused pad frame device, regalloc | - | n | excluded: pad device + regalloc |
| `func_8002C0C4` | `game_800203A8.c` | 1744 | 279 (maintwentyfourth1) | maintwentyfourth1,mainbig5 | parked constants needed by original allocation | - | n | excluded: parked constants outside R7 |
| `func_80029C18` | `game_800203A8.c` | 1344 | 282 (mainsixth1) | mainsixth1,mainbig5 | hand-GTE family, 136 B too big | - | n | excluded: regalloc/size |
| `func_80022A94` | `game_800203A8.c` | 1344 | 284 (mainsixth1) | mainbig5,mainsixth1,mainbig3,mainasm1 | hand-scheduled GTE; no C near | - | y | excluded: hand-scheduled GTE |
| `func_8002B644` | `game_800203A8.c` | 1796 | 326 (maintwentyfourth1) | maintwentyfourth1,mainbig5 | parked constants needed by original allocation | - | n | excluded: parked constants outside R7 |
| `func_8004A060` | `game_800485E4.c` | 3116 | 343 (mainbig5) | mainbig5,lane6 | 3116 B, regalloc, tails | - | n | excluded: regalloc, size |
| `func_800346AC` | `game_8003450C.c` | 2060 | 368 lines | maintwentyfifth1,mainbig5 | over 1000 B, unset-local read UB | - | n | excluded: size/UB |
| `func_80021B14` | `game_800203A8.c` | 1740 | 385 (mainbig6) | mainbig6,mainbig5,maintwentysecond1 | shared Tile_faces body; frame differs | - | n | excluded: structural gap, large |
| `func_8002235C` | `game_800203A8.c` | 1848 | 415 (mainbig6) | mainbig6,mainbig5,maintwentysecond1 | shared Tile_faces body; frame differs | - | n | excluded: structural gap, large |
| `func_800329D4` | `actor_anim.c` | 1996 | 474 (mainbig6) | mainbig6,mainbig5,maintwentyfourth1 | unrolled in-place unpack, table dispatch, regalloc | - | n | excluded: regalloc, no ruling |
| `func_8004BDC8` | `game_800485E4.c` | 9532 | 1707 mainbig6 | mainbig6 | giant rewrite and allocation | - | n | excluded: regalloc dead end (9.5 KB) |
| `func_800175FC` | `game_800155A4.c` | 24 | ? | hard | stack-switch stub, not expressible in C | - | n | excluded: asm stub |
| `func_800175D8` | `game_800155A4.c` | 32 | ? | hard | stack-switch stub, not expressible in C | - | n | excluded: asm stub |
| `func_8001DD88` | `game_8001DD88.c` | 56 | ? | d1 | D1 -G setting | - | n | excluded: D1 setting |
| `func_8001E4C4` | `game_8001DDE4.c` | 140 | ? | mainretry1 | device/regalloc | - | n | excluded: device + regalloc |
| `func_8006227C` | `game_8005ECE0.c` | 236 | ? | mainretry1 | goto retry tried, divide constant differs | R6 tried | n | excluded: R6 form already tried, still differs |
| `func_80062028` | `game_8005ECE0.c` | 240 | ? | mainretry1 | goto retry tried, hoisting differs | R6 tried | n | excluded: R6 form already tried, still differs |
| `func_80067D10` | `game_80064060.c` | 264 | ? | mainretry1 | unused frame pad, no sibling slot | - | n | excluded: unused pad local device |
| `func_8002C794` | `game_8002C794.c` | 312 | ? | mainretry1 | regalloc | - | n | excluded: regalloc |
| `func_8002C8CC` | `game_8002C794.c` | 324 | ? | mainretry1 | regalloc | - | n | excluded: regalloc |
| `func_80062118` | `game_8005ECE0.c` | 356 | ? | mainretry1 | scheduling order | - | n | excluded: scheduling |
| `func_8001E550` | `game_8001DDE4.c` | 368 | ? | mainretry1 | UB form needed | - | n | excluded: UB |
| `func_80067E6C` | `game_80064060.c` | 396 | ? | mainretry1 | cursor form tried, regalloc | R5 tried | n | excluded: R5 form already tried, regalloc |
| `Contact_move_target` | `game_800485E4.c` | 404 | ? devsweep2 | devsweep2,mainsecond1 | unused frame pad, no sibling shares offsets | - | n | excluded: device: unused frame pad |
| `func_80067B7C` | `game_80064060.c` | 404 | ? | mainretry1 | regalloc | - | n | excluded: regalloc |
| `func_80061C50` | `game_8005ECE0.c` | 444 | ? | mainretry1 | regalloc and address folding | - | n | excluded: regalloc/address folding |
| `Game_format_play_time` | `game_80064060.c` | 452 | ? | mainretry1 | scheduling interleave | - | n | excluded: scheduling |
| `Shadow_draw_queued_quad` | `game_8002C794.c` | 968 | ? | mainretry1 | unset pad locals (UB) | - | n | excluded: UB unset pads |
| `func_8006430C` | `game_80064060.c` | 1040 | ? | mainretry1 | strength-reduced pointers | - | n | excluded: strength reduction |
| `func_8002626C` | `game_800203A8.c` | 1344 | ? (score 17739 mainasm1) | mainasm1 | hand-written GTE | - | y | excluded: hand-scheduled GTE |
| `Title_menu_tabs_draw` | `game_80014394.c` | 1364 | ? | mainretry1 | branch sense mixed with store order | R1 borderline | n | excluded: borderline R1, mixed with branch sense |
| `func_80051F08` | `game_800485E4.c` | 1568 | ? maintwentythird1 | maintwentythird1,mainbig5 | frame -0xF8 vs -0xF0, pad at other offset | - | n | excluded: device: unused frame pad |
| `Save_image_seal` | `game_80064060.c` | 1828 | ? | mainretry1 | dead-assignment device | - | n | excluded: dead-assignment device |

## Step 1 results

Three MATCH, two held MATCH forms waiting on a ruling, one no MATCH. No permuter run was needed: the three matches came by hand, and
none of the others was within 8 lines with an honest form not searched before.

- `Moji_write_number` (176 B): **MATCH**, `[main]` `c976ad3f7`, `[sym]` `60d6f78f3`. The constant 1 the asm holds in its own register
  before the loop is the named local `s32 written = 1;` (R7). devicelint D4 still reads it as a parked constant if it is not `const`;
  `const` changes the code, so it is a ruling question.
- `func_80036C50` (240 B): **MATCH**, `[main]` `26ecdfd93`, `[sym]` `808c80a20` (now `Nearobj_list_add`). The flag value 1 is the
  named local `s32 set = 1;` declared in the block where the search starts (R7).
- `func_8004B1E0` (480 B): **MATCH**, now `Map_cells_around_point`. The match needs no device: each axis' far offset is an if/else
  that stores the pair, the offsets are `u16` with 0x8000 (no casts; the signed compare `slti` comes from it), the count and the list
  pointer are set after the offsets (the list in the `for` init) and a corner outside the grid `break`s out of the loop (the
  FUNCTIONAL returned). formlint NEEDED: `pos->vx` / `pos->vz` reread (a cached `s16` costs 39 / 41 lines), commented at the sites.
- `func_8002CB18` (196 B): MATCH held, not committed. The asm reads +6 before +8 because one local holds +6 and is then reused for +8
  (`v = rec.f6; b = ...; c = ...; v = rec.f8;`). The committed FUNCTIONAL is 18 lines off; a dead var is allowed only as a loop
  counter, so the reuse needs a ruling.
- `func_800664BC` (300 B): MATCH held, not committed. It matches with `u8 *rec = Stage_request;` set at the top and used once at the end
  (`rec[0x15] = 1;`): a one-use pointer, though it survives no call (D7 covers the call case). The honest form (`Stage_request[0x15] = 1;`)
  is 11 lines off (score 635), the committed FUNCTIONAL 24.
- `func_80042094` (192 B): no MATCH, 27 lines (184 vs 192 B, score 752). Tried the plain form and a `register u16` for the held
  value. Not within 8 lines, so no permuter run.

## r2 results (Q1/Q2/Q4 rulings)

- `func_8002CB18` (196 B): **MATCH** under Q1, `[main]` `4b107bdec`, `[sym]` `d2f281e52`.
- `func_800664BC` (300 B): **MATCH** under Q2, `[main]` `25501f231`, `[sym]` `2cb345d08`.
- `func_8002786C` (884 B): Q4 **not proven**. `Contact_carry_position`'s original frame is 0x68 with 0x50 of saved registers and uses
  sp+0x10..0x2F as a live MATRIX (its only empty bytes are 0x46-0x47 and 0x4E-0x4F). No main function's asm has a 0x68 frame with
  0x40 saved and empty 0x10-0x1F, 0x2C-0x2F and 0x34-0x3F. Stays excluded.
- `func_80037CD8` (648 B), in (Q4: `u8 pad[8]` as in `Moji_cmd_87_wait_color`, `Moji_cmd_EC_swap_answers`): no row-offset local 39 lines; `roff` set once
  35 (score 485); `roff` set at the top 34 (640 B); pointer local 69. **0 lines** with `roff = rec * 12` assigned inside the loop each
  iteration (a loop-invariant value recomputed; ruling question). Stays FUNCTIONAL.
- `func_80035724` (452 B), in (Q4: the 0x38 frame of `func_800598C8`): 15 lines, 432 vs 452 B, about 40 variants; gcc cross-jumps the
  common tail of the two `side` arms and puts hp in v1 (`move a1,v1`). Searched by the permuter before. Stays FUNCTIONAL.
- `func_80017B24` (268 B), in (Q4: the 0x18 leaf frames of `func_80012E98`, `func_80012F78`, `Game_over_draw`, `func_80016FD4`,
  `func_80017094`): 9 lines in place (score 45) with `u8 pad[0x18]`, was 18 (15 `--nonmatching`). Left: buf and the 0xFF000000 mask
  swap a2/a3. About 13 variants (otptr, s16 pad, s32 pad: all 9). Above 8 lines: no permuter run. Stays FUNCTIONAL.
- `func_800598C8` (636 B): mis-marked as a gap; the 8 bytes are an extra saved s3 (text = slot->w44). 22 lines in place (628 vs 636),
  pad[4] 26, variants 22-51. Stays excluded.
- `func_8005CCF4` (520 B), in (Q4: the 0x38 frame of `func_8001BB4C`, `func_80033F04`, `func_80062118`): 61 lines without a pad
  (504 vs 520, frame 0x30); with the pad (4 forms) 50 lines (score 1708), frame 0x38 matches, still 504 vs 520. The original keeps x
  in s6 and a copy in s3 for every call but the last (ours merges both in s2) and loads the Weapon_slot_stat_tables table and 0x7FFF earlier.
  Searched by the permuter before. Stays FUNCTIONAL.
- `func_8005D6E8` (216 B), in (Q4: 8 B frames of `func_80012988`, `Sce_flag_test`, `Stage_copy_halfwords`, `func_8002DD68`,
  `func_8005D39C`): 48 lines, 124 vs 216 B. Q4 explains only the frame; the byte-offset induction (0x48, step 0x24, copied to v1),
  the separate symbol D_800BBD98 (cross-object index, UB) and 8 stores instead of memset remain. Not worked further. Stays FUNCTIONAL.
- `func_80063C30` (704 B): mis-marked as a frame-size blocker; in place the frame already matches, 12 lines (score 728). Left: a lui+lb
  of D_800987B0[0] scheduled before the prologue; its pointers survive calls, so Q2 does not apply. Stays FUNCTIONAL.

Q4 rows without a same-offset sibling (still excluded): 80038370, 800331A0, 800433FC, 80035508, 80030D30, 80035C90, 80053B40,
80034EB8, 80067D10, Contact_move_target, 80051F08, 8002AEE4, 800289A0. Q1/Q2 do not reach the other excluded rows (parked
constants, pointers that survive calls, scheduling).
