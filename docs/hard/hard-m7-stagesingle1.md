# m7-stagesingle1: single (non-family) stage FUNCTIONALs, st00 and st02–st08 (decomp lane, r1, 2026-11-01)

Census of every FUNCTIONAL function in st00 and st02–st08 that belongs to no family of two or more copies (69 functions).
"Lines off" is the `tools/diff.py FUNC --nonmatching` figure at 6204ffb99. Where the current NON_MATCHING body is MATCH
only through a device, the column gives the honest (device-free) figure from the earlier records. Sorted by honest lines
off, then size. Rows whose plain form was never measured are ranked after the measured ones. Excluded rows are the ones
whose record leaves no new angle.

| # | overlay | function | bytes | lines off (`--nonmatching`) | earlier rounds | permuter run | in / excluded |
|---|---|---|---|---|---|---|---|
| 1 | st03 | `func_8010D3E4` | 28 | 1 (32 / 28 B) | shares its first `nop` with func_8010D400 (ptrorder:731) | n | excluded: splat/ABI boundary, not takeable in C |
| 2 | st06 | `func_80112C9C` | 284 | 0 with device; plain 1 | word store 0x21A over f15C/f15E then the halfword (devsweep2, repromote2) | y | excluded: the target writes overlapping word+halfword; every C form needs an overlapping view (farmhits25 search) |
| 3 | st00 | `func_80112E80` | 240 | 2 | unused frame locals (devsweep2/3, stageasm38/40/41/47) | n | excluded: frame device only, no sibling |
| 4 | st08 | `func_80105F1C` | 420 | 2 (r1: unchanged, best variant 6; r2 farm yjhwmfzt best 100 = alias locals, rejected) | register choice, missing 4 B (stageasm25, farmhits15 permuter ozc1lmwe best 100) | y | in |
| 5 | st06 | `func_80119B78` | 276 | 3 (score 65; r1 best 2/60, not kept; r2 farm yjl1rfy9 best 5 = alias pointer local, rejected) | link-word store order, K&R narrow args (stageasm39); farm uo02qeva best 80 | y | in |
| 6 | st08 | `func_80101604` | 404 | 2 (score 60; r2 farm yjkwo0g3 0 only with `do{}while(0)`, rejected) | reload after Pad_state_port1_now store; permuter 0 only with `do{}while(0)` (stageasm25) | y | in |
| 7 | st08 | `func_801082F0` | 464 | 3 (r1: MATCH only with s8 views; r2: the s8 retype of both fields changes st00, st0c, st10, st11, st1b: not kept) | `li -3; and` vs `andi 0xFD`; permuter 0 only with a parked `~2` (stageasm25/33) | y | in |
| 8 | st06 | `func_801067CC` | 176 | 3 (score 220, r1 remeasure) | loop/init scheduling; j427 best a device (stageasm39/47) | y | in |
| 9 | st05 | `func_80116A2C` | 324 | 5 (plain 1, repromote2) | same overlapping 0x21A word + halfword as st06 func_80112C9C; PS1_ORDER barrier | y | excluded: overlapping word+halfword, as func_80112C9C |
| 10 | st05 | `func_8011CE1C` | 368 | 5 with the raw-store device; honest 24 | D10 raw stores + read-back shifts (devsweep2/3) | n | in |
| 11 | st00 | `func_80119580` | 460 | 6 = frame only (needs its pad[2]; no sibling) | signed palette shifts; `(u32)` spellings change code (devsweep2) | n | in |
| 12 | st02 | `func_8010469C` | 468 | 7 (honest order 9) | early OT read before clut/tpage stores; farm txzkkcx5 hit only via an early read (stageasm19/45, sw29) | y | excluded: dead end: needs the early OT read device |
| 13 | st00 | `func_801129D4` | 224 | 2 (score 60; r2 farm yji4h10t best 30 moves the f08 increment, a read: rejected) | state-byte placement; j400/j428 best = reordered state increment (rejected) | y | in |
| 14 | st04 | `func_801076F0` | 248 | MATCHING (r1): table typed `u8 D_8010CA9C[][3]`, read `D_8010CA9C[idx][i]`, no base local | steering local + order (devsweep2, repromote2) | y | in |
| 15 | st06 | `func_80120968` | 164 | MATCHING (r2): `PS1_SLLV(1u, child->f03)`, `Stg_child_refresh_or_release` | constant / kind-byte allocation (stageasm39) | y | in |
| 16 | st05 | `func_80110214` | 304 | 0 with device; plain 12 (r1), permuter best 10 | `sub++; sub--;` (devsweep1) | y | in |
| 17 | st05 | `func_8010CE38` | 396 | 0 with D7; 10 inlined (384 / 396 B) | D7 single-use pointer; d7conv1 ruling 2026-10-26: stays | n | excluded: D7 ruling |
| 18 | st08 | `func_80105D54` | 456 | 10 (460 / 456 B); r2: a counter pointer local 4 (score 20), not kept (D7 question); r3: MATCHING (D7 ruling) | store order (devsweep2) | y | done r3 |
| 19 | st08 | `func_8010BECC` | 536 | 10; r2: a counter pointer local 4, not kept (D7 question); r3: MATCHING (D7 ruling) | early read + steering local (devsweep2) | y | done r3 |
| 20 | st02 | `func_80100B6C` | 292 | r1: device-free body 3 lines (committed cd529db09) | store order (devsweep2, repromote2) | n | in |
| 21 | st06 | `func_80114988` | 352 | 0 with pad; 11 without | stageasm39: without the private pad 11 lines | n | excluded: frame device only, no sibling |
| 22 | st06 | `func_80104344` | 176 | MATCHING (r1): `Stg_advance_player_entry1` | store order; plain asm-order 10 (repromote1) | y | in |
| 23 | st05 | `func_8012B948` | 204 | 13 = frame only (r1: body identical, 8 B slot) | two-call form; NFS search u4uw45j6 311k iterations (stageasm3/49) | y | excluded (r1): frame device only, no sibling |
| 24 | st00 | `func_80112F70` | 160 | 14 (score 601); r4: body identical, the 0x80 B frame needs unused locals (D5) | unused frame locals (stageasm47) | n | excluded: frame device only, no sibling (r4 rechecked) |
| 25 | st06 | `func_80105234` | 180 | MATCHING (r1): `Stg_advance_player_entry4` | twin of func_80104344, same store order | y | in |
| 26 | st02 | `func_801018DC` | 256 | MATCHING (r1): `Stg_scene_pair_start` | D4 parked constants removed (repromote3) | n | in |
| 27 | st02 | `func_80100694` | 148 | 16; r1 best 15 (chained stores, early return, inline casts); r4 8 (score 140; 4 of them relocation spelling) in the best independent-store order (committed) | D4 parked constants removed; plain 12 (repromote3) | n | in |
| 28 | st03 | `func_8010D400` | 192 | 16 (176 / 192 B) | shared delay-slot entry boundary, held tail address (ptrorder:734) | y | excluded: same boundary as func_8010D3E4 |
| 29 | st06 | `func_80117BF0` | 516 | 0 with D7; 19 inlined (504 / 516 B) | D7 single-use pointer; d7conv1 ruling: stays | n | excluded: D7 ruling |
| 30 | st03 | `func_8010B6D0` | 268 | 23 (292 / 268 B); r2 plain 6 (score 30, not committed: z loaded before y); r4: MATCHING (word stores, z before y per Q3) | early f2C pointer (devsweep2); plain x,y,z 6 (repromote2) | n | done r4 |
| 31 | st05 | `func_80125F34` | 136 | 24 (128 / 136 B); r2 if-chain 22 (score 1170), target looks unscheduled (D1 question); r3: MATCHING at the overlay settings (flag not needed) | smallasm1, stageasm21, stageasm33, sweep86 | y | done r3 |
| 32 | st04 | `func_80106C5C` | 552 | 24 (556 / 552 B); r2 best 552 B at 23/1360, HEAD stays 24/670; r4: MATCHING (fresh locals for the box test) | smallasm2, stageasm21, stageasm33, stageasm49, sw29 | y | done r4 |
| 33 | st05 | `func_8011B0B4` | 792 | 24 (788 / 792 B); r4 20 (score 440, was 460): case 5 stores f1C, f20, f24 in field order (committed) | farmhits7, farmperm4, hard, pc-card-t9, stageasm33, stageasm49 | y | in |
| 34 | st05 | `func_80106564` | 268 | MATCHING (r2, ruling Q3; `Title_intro_camera_request`) | store order, allowed by Q3 | y | in |
| 35 | st02 | `func_80101CC0` | 792 | 27 (804 / 792 B) | devsweep2, pc-card-t9, stageasm45, stageasm51, stageasm54, sweep63, sweep64, swe | y | in |
| 36 | st05 | `func_8011B534` | 956 | 27 (score 330); r4: most lines are the address shift, the real difference is the f56 load in case 1 hoisted above the 0x52F byte store; 11 spellings 27-29 (casts 29/205), none kept | farmhits7, farmperm4, hard, pc-card-t9, stageasm33, stageasm49 | y | in |
| 37 | st05 | `func_80101A70` | 372 | 28 (380 / 372 B); r4: MATCHING (typed tile pair, one block table) | dwaudit, pc-card-t9, smallasm2, stageasm30, stageasm33, stageasm49, stageasm53 | y | done r4 |
| 38 | st03 | `func_8010AB8C` | 368 | 29 (384 / 368 B); r4: 18 (364 / 368 B, score 839), position passed directly | devsweep2, stageasm26, stageasm40, stageasm45, stageasm51 | n | in |
| 39 | st07 | `func_801047E0` | 292 | 32; r4: MATCHING (`f1E += -1 - n / 3`, the 1 inline, no device) | devsweep2, stageasm20, stageasm46, stageasm51 | n | done r4 |
| 40 | st03 | `func_8010AA28` | 356 | 32 (352 / 356 B); r4: pos passed directly 32 (336 / 356 B, score 699); with a single-use `StgSub *sub` pointer MATCH (D7 question, as row 38) | devsweep2, stageasm26, stageasm43, stageasm45, stageasm51 | n | in |
| 41 | st08 | `func_8010C784` | 928 | 36 (916 / 928 B); r5: MATCHING (each branch aims on its own, the sound call split by f0C, `f0D++`) | ovlbig1, stageasm10, stageasm25, stageasm33, stageasm49, stageasm53, swarm31 | y | done r5 |
| 42 | st02 | `func_80100F88` | 332 | 10 (332 / 332 B, score 200; r4) | farmhits3, smallasm2, stageasm19, stageasm45, stageasm51, sw29, sweep88 | n | in |
| 43 | st03 | `func_80100BF8` | 724 | 37 (728 / 724 B; the 36-line `Stg_run_queued_obj_handlers(0)` form refused 2026-11-02) | card-t9zx, pc-card-t9, pc-port, stageasm45 | y | in |
| 44 | st02 | `func_80100524` | 360 | 10 (360 / 360 B, score 650; r4) | farmhits7, pc-card-t9, ptrorder, smallasm2, stageasm19, stageasm45, stageasm51,  | y | in |
| 45 | st05 | `func_801139EC` | 1152 | 0 with device; plain 38 (1140 / 1152 B); r5: MATCHING (no allocation locals; the f03 mask before f56 and the D_801380B8 store before D_80138080, both independent) | allocation locals + overlapping stores | y | done r5 |
| 46 | st05 | `func_8011CC64` | 440 | 1 with device; plain 39 | early flag pointer + steering local (devsweep2); stageasm49 plain 39 | n | in (far) |
| 47 | st06 | `func_80103438` | 728 | 47 (708 / 728 B) | farmhits17, stageasm27, stageasm39, stageasm41, stageasm47, stageasm48, stageasm | n | in |
| 48 | st05 | `func_801188C0` | 784 | 52 (788 / 784 B); r5: 24 (788 / 784 B; count block per branch, case 0 store order; frame 0x28 vs 0x20 is the ceiling) | stageasm3, stageasm30, stageasm33, stageasm49, stageasm53, sweep100, sweep97 | n | in |
| 49 | st08 | `func_80106254` | 468 | 0 with device; plain 54 (452 / 468 B); r5: MATCHING (the +0x348 block as a typed sub-record with four field uses, taken before rand(); one temporary per axis for each fix/fix2 copy) | early read + steering local | y | done r5 |
| 50 | st08 | `func_80108040` | 320 | 0 with device; r3: plain x, z, y chained stores MATCH | steering local + order (devsweep2) | y | done r3 |
| 51 | st00 | `func_8010606C` | 428 | 0 with device; r3: MATCHING with the StgScale / StgWave views, store order under Q3 | store order (devsweep2) | n | done r3 |
| 52 | st00 | `func_8010038C` | 524 | 0 with device; r4 plain 30 (score 520) | rect fields read interleaved (devsweep2) | y | in (far: the device reorders reads, not stores) |
| 53 | st00 | `func_801010C4` | 672 | 0 with device; r3: MATCHING as written under Q3 | state 7 stores D_800C356C first (devsweep2) | n | done r3 |
| 54 | st05 | `func_80101420` | 712 | 0 with device; r4 plain 30 (score 799); an interior pointer into the player record (one field + one pass; r4 called it a whole-record pointer, corrected r5) 2 (score 10); r5: no MATCH under the 2026-11-02 rulings | interior pointer + stack-residue word (devsweep2) | y | in (ruling question) |
| 55 | st04 | `func_801061D8` | 912 | 0 with device; r4: store order free (2026-11-01), with the pad 3 (score 120), without 13 (score 258) | early read in case 27 + pad (devsweep2) | y | in (needs the pad: D5) |
| 56 | st06 | `func_8011EEBC` | 760 | 65 (740 / 760 B); r6: 6 (756 / 760 B, score 320; s16 rand value) | ptrorder, stageasm27, stageasm39, stageasm41, stageasm47, stageasm48, stageasm50; r6 farm zh9thkqb best 10 = named 0xF constant, rejected | y | in (near) |
| 57 | st02 | `func_8010348C` | 360 | 66 (396 / 360 B); r6: 42 (356 / 360 B, score 3953; func_80102ADC's form) | ptrorder, smallasm2, stageasm19, stageasm45, stageasm51 | n | in |
| 58 | st03 | `func_8010AFC0` | 780 | 70 (828 / 780 B); r6: 56 (score 368; positions passed directly), only the frame 0x20 vs 0x30 and its stack offsets left | devsweep2, stageasm26, stageasm45, stageasm51 | n | in (frame gap: D5) |
| 59 | st05 | `func_8011D1E0` | 928 | 73 (920 / 928 B); r6: no angle | hard, ovlbig1, pc-card-t9, stageasm33, stageasm49, stageasm53 | y | in |
| 60 | st05 | `func_8012B788` | 372 | 74 (360 / 372 B); r6: 60 (368 / 372 B, score 1810; shared hit test after the band check) | farmhits24, smallasm2, stageasm21, stageasm3, stageasm33, stageasm49, stageasm53 | n | in |
| 61 | st00 | `func_8011917C` | 540 | 77 (544 / 540 B); r6: 27 (528 / 540 B, score 1240; union byte/word buffer, add folded once) | smallasm2, stageasm19, stageasm47, stageasm48, stageasm50, sweep100, sweep96 | y | in |
| 62 | st05 | `func_8011EFF8` | 1448 | 78 (1436 / 1448 B); r6: MATCHING (case 0 stores in the original order) | hard, pc-card-t9, stageasm33, stageasm49, stageasm53, sweep99 | y | done r6 |
| 63 | st04 | `func_80107264` | 744 | 87 (740 / 744 B); r6: 71 (740 / 744 B, score 4678 -> 2559; tail sub-record view, `[]` extern, case 3 restore arm first) | farmhits17, stageasm21, stageasm33, stageasm49, stageasm53 | n | in |
| 64 | st05 | `func_80125880` | 980 | 104 (920 / 980 B); r6: 69 (976 / 980 B, score 816; coordinate block view, player local); r6fix: 74 (960 / 980 B, score 1276; zero-radius form removed) | ovlbig1, ovlbig3, stageasm33, swarm31 | n | in (frame 0x58 vs 0x60) |
| 65 | st08 | `func_801018CC` | 1720 | 140; r6: not reached (time box) | farmhits24, ovlbig2, stageasm10, stageasm25, stageasm33, stageasm49, stageasm53 | y | in |
| 66 | st05 | `func_80113E6C` | 1388 | 253 (1164 / 1388 B); r6: 114 (1364 / 1388 B, score 2430; control block view, pair index, unrolled pair start) | ovlbig1, ovlbig2, pc-card-t9, stageasm33, stageasm49, stageasm53, sweep100, swee | n | in |
| 67 | st02 | `func_80105AB8` | 368 | 0 (needs its pad) | isolated unused frame local (devsweep2:108, stageasm45) | n | excluded: frame device only, no sibling |
| 68 | st00 | `func_801164A8` | 432 | 0 (needs its pad) | unused frame local area, no sibling (devsweep2) | n | excluded: frame device only, no sibling to share the slot |
| 69 | st06 | `func_80105D20` | 2296 | 0 (needs its pad) | unused frame local area, no sibling (devsweep2, stageasm47) | n | excluded: frame device only, no sibling |

## Round 1 results

Four MATCHING, one closer FUNCTIONAL body; the round stopped at 16:30 PST before rows 18, 19 and 30.

| # | function | result | what was tried |
|---|---|---|---|
| 14 | st04 `func_801076F0` | MATCHING, `Stg_pick_weighted_branch` (e686bd6c4, 6fe437e00, 45b4f83c0) | the weight table typed `u8 D_8010CA9C[][3]` and read by row, no base local |
| 22, 25 | st06 `func_80104344`, `func_80105234` | MATCHING, `Stg_advance_player_entry1` / `entry4` (8357848f3, 32aa2ec9a) | the request record stored in the order two other writers of it use (st06 func_80103438, text_80103438.c:85-90, and func_80103ED0, :447-456: 356C, 356E, 356F, 356D, 3571, 3570); not every writer: st06 St06_set_city_hall_entry_request (text_80106618.c:177-185) writes 356C, 356E, 3571, then 356F and later 356D. User ruling 2026-11-01 (Q3): the order of independent stores to distinct fields with no read or call between them is never a device, so both are honest MATCHING |
| 26 | st02 `func_801018DC` | MATCHING, `Stg_scene_pair_start` (4ebf854a7, d35f70383) | no pointer local; the masked byte read through an int |
| 20 | st02 `func_80100B6C` | FUNCTIONAL, device-free body 3 lines (was 11; cd529db09) | stores in the plain order with typed fields |
| 4 | st08 `func_80105F1C` | stays 2 | typed tail pointer (6, a1/a2 swap), init at declaration, declaration order, inverted if (13), typed pos pointer: all 6 or more |
| 5 | st06 `func_80119B78` | stays 3/65 | link store moved first or the operands swapped: 2/60, the `sw` still 9 slots late; not kept (order-only gain) |
| 6 | st08 `func_80101604` | 2/60 at HEAD | >200 and equality forms, pointer reads, an s16 local, else-if (25), OR order: all 2; only the f12E reload placement differs |
| 7 | st08 `func_801082F0` | stays 3 | s8 view of both records MATCHES; honest only as a retype of `PL_WORK.f00` and `StgRec.f00` to s8 (question) |
| 8 | st06 `func_801067CC` | 3/220 at HEAD | 10 loop forms (pointer, do/while, while, typed result, index forms): 3 to 10; the farm zeros need a non-void prototype for main's Camera_init_scene_motion or `do{}while(0)` |
| 10 | st05 `func_8011CE1C` | stays (5 with device) | the target stores raw and reloads; the honest typed view is 24 lines, too far for the permuter |
| 11 | st00 `func_80119580` | stays | without its pad[2] only the frame differs (0x18 vs 0x20); its palette-step siblings use a 48 B frame, not this slot |
| 13 | st00 `func_801129D4` | 2/60 at HEAD | struct table (6), f08++ (10), typed f1C..f34, u32 view, s16 tables: all 2; only the f08 load placement |
| 15 | st06 `func_80120968` | stays 9 | plain `1 << child->f03` (no `& 31`) MATCHES, but f03 has no proven bound: UB on PC for counts >= 32 (question: a PS1_SLLV macro) |
| 16 | st05 `func_80110214` | stays | pair removed: 12 lines; f372 typed store 13; count read as `rec->f36C` 6 (a second view = device); permuter already searched |
| 23 | st05 `func_8012B948` | excluded | body identical, frame 0x20 vs 0x18: only an unused 8 B slot closes it, no sibling (same class as rows 21 and 24) |
| 27 | st02 `func_80100694` | stays 16 | chained stores (both orders), u8 externs, early return, inline casts instead of the `rec` local: each 15; the target loads 3 in the branch delay slot and `f30` just before the call; not committed (one line) |
| 18, 19, 30 | st08 `func_80105D54`, `func_8010BECC`, st03 `func_8010B6D0` | not reached | 10, 10 and 23 lines (plain x,y,z 6) |

## Round 2 results

Two more MATCHING (rows 15 and 34); the four farm permuter runs gave only device results; the Q2 retype was measured and not kept. The round stopped at about 18:00 PST.

| # | function | result | what was tried |
|---|---|---|---|
| 15 | st06 `func_80120968` | MATCHING, `Stg_child_refresh_or_release` (6e2a3908c, cd38f1eb9) | `PS1_SLLV(1u, child->f03)` from `include/ps1ops.h` (user ruling Q1, dd8616c8d) |
| 34 | st05 `func_80106564` | MATCHING, `Title_intro_camera_request` (b74253d43, a55edd473) | user ruling Q3: case 2 holds only independent stores (globals and `h->f00`), no read or call between them, so the kept 0-line body is honest; functest kept (11,550 checks) |
| 22, 25 | st06 `func_80104344`, `func_80105234` | MATCHING confirmed | user ruling Q3; the r1 writer-order evidence above stays |
| 7 | st08 `func_801082F0` | stays 3 | user ruling Q2, measured: `PL_WORK.f00` and `StgRec.f00` as `s8` breaks st00, st0c, st10, st11 and st1b in `make check`; reverted, no commit |
| 4 | st08 `func_80105F1C` | stays 2 | farm permuter yjhwmfzt (big-box, 1,800 s): base 3050, best 100, only with two alias pointer locals (one assigned after its use): device |
| 6 | st08 `func_80101604` | stays 2 | farm permuter yjkwo0g3 (dl360): 0 only with `do { ... } while (0)` around the Pad_state_port1_edge store: device |
| 13 | st00 `func_801129D4` | stays 2 | farm permuter yji4h10t (big-box, 1,800 s): base 60, best 30 moves `obj->f08 += 1` (a read) before `obj->f0D = 100`: the statement-order device, not covered by Q3 |
| 5 | st06 `func_80119B78` | stays 3 | farm permuter yjl1rfy9 (aramis-farm, 1,800 s): base 60, best 5 with an alias pointer local for the 0x328 link word: device |
| 18, 19 | st08 `func_80105D54`, `func_8010BECC` | stay 10 | a pointer local for the counter gives 4 (score 20 for 80105D54); it is used only to shape the loads: not kept, a D7 question |
| 30 | st03 `func_8010B6D0` | stays 23 | plain x, y, z 6 (score 30); the target loads z before y, and no honest form found reorders it |
| 31 | st05 `func_80125F34` | stays 24 | if-chain 22 (score 1170); the target's code looks unscheduled (a `-fno-schedule-insns` D1 question) |
| 32 | st04 `func_80106C5C` | stays 24 | natural `&&` order right size (552 B) but 23/1360; locals, struct array, pos/delta orders, int compare, u16 widths: 670 to 1360; the target loads pos.z before the index shift |
| 51 | st00 `func_8010606C` | stays FUNCTIONAL, not tried | the scale store order is allowed by Q3, but the body also uses raw `(u8 *)rec + 0x158` / `+ 0x1E0` sub-pointers (they must first become typed StgRec fields: struct work) and a `u16 period` justified by codegen: not clear-cut, left for a later task |

## Round 3 results

Six more MATCHING (rows 18, 19 and 31 in step 0; rows 51, 50 and 53); the two already-MATCHING st08 z-before-y functions lost
their codegen-justified locals and comments; the st05/st06 z-before-y pair is a family and was not touched.

| # | function | result | what was tried |
|---|---|---|---|
| 31 | st05 `func_80125F34` | MATCHING, `Stg_route_point_reached` (7ddff61e1, 378f5d989) | D1 trial `-fno-schedule-insns` measured first: best 6 lines with the flag, reverted; the plain C (position fields read into locals before the first test, z delta inside the nested if, `(s16)` of the shifted table byte) matches at the overlay settings; functest kept |
| 18 | st08 `func_80105D54` | MATCHING, `Stg_react_or_slide_actor` (d11e41209, 78c1aa7cd) | user ruling D7: a local pointer to the scene event counter, z-before-y stores (Q3); functest kept; r5: the `StgSubHit *` hit block is passed to `func_80105B9C` without a cast (2026-11-02 ruling: one read plus one pass) |
| 19 | st08 `func_8010BECC` | MATCHING, `Stg_react_with_periodic_effect` (355fe7702, a7c35d209, 78c1aa7cd) | as row 18; two casts formlint showed unneeded dropped; functest kept |
| 51 | st00 `func_8010606C` | MATCHING, `Stg_init_bobbing_object` (fa21ac297, 52bc4597d, e8754dabf, 7cfa8b7c9, 95aab5195) | struct work first: `StgScale` (0x158..0x15F: scale x, y, z, colour) and `StgWave` (0x1E0..0x1E7: phase, period, step, amp) as views over the record (cc1 has no anonymous unions; f158 and pad1E0 stay as they are for the overlays outside st00-st08); nine st00-st08 halfword users moved to the views, PS1 codegen unchanged; two f158 word stores stay byte-offset (the field form moves the store: 6 lines): st00 `func_8010A844`, st02 `func_80102D54`. The period is read with `lhu` and sign-extended at the division: the asm shows the width. Scale stores z, y, x, colour (Q3) |
| 50 | st08 `func_80108040` | MATCHING, `Stg_init_animated_object` (82d1fa8b2, 9fbfc03f2) | the plain chained fix2/fix stores in the x, z, y order of the other st08 motion inits; the steering locals are gone |
| 53 | st00 `func_801010C4` | MATCHING (7c9332a13, 18c41581e; name kept) | ruling Q3: state 7 is a run of independent constant stores to globals, no read or call between them; the D10 comment is gone |
| — | st08 `func_801055A4` | stays MATCHING, plainer (c06673ee2, 72de5a3a3) | plain x, y, z 6 lines (score 30); fix2 stored first 8 (40); a copy of the position 19 lines (392 B); separate stores 20 lines (396 B); the x, z, y order matches (Q3, as in func_80108040); the f03 reread keeps a figure comment (a local: 14 lines, 372 -> 368 B) |
| — | st08 `func_80105718` | stays MATCHING, plainer (c06673ee2, 72de5a3a3) | the `u16 ang` local and both byte-sum locals removed: `*p += D_800C4C48[0xB] + 1` and `*p -= D_800C4C48[0xB] + 1` MATCH, in-place `rot.y += / -= 0x100 + ((rec->f03 ^ 1) * 0x30)` MATCH; measured: plain x, y, z 4 lines (score 20), `*p = *p + 1 + D[0xB]` 4 (score 220), `*p = *p - 1 - D[0xB]` 14 lines and 1100 vs 1096 B (the ST08 chunk overflows); f03 reread kept with a figure comment (a local: 31 lines, 1096 -> 1072 B) |
| — | st05 `func_8011A87C`, st06 `func_8011594C` | not touched | a `tools/families.py` family pair (both MATCHING): out of scope for this task |

## Round 4 results

Four more MATCHING (rows 30, 37, 32 and 39), three closer device-free bodies committed (rows 38, 27 and 33), the plain forms of rows
52, 54 and 55 measured; row 24 rechecked (frame device only), rows 36 and 40 tried and left. Rows 42 (37 -> 10) and 44 (38 -> 10) closer. Rows 41, 43 and 45-49 not reached in the time box.

| # | function | result | what was tried |
|---|---|---|---|
| 30 | st03 `func_8010B6D0` | MATCHING (000d4d7fe, 939440beb) | word stores, z before y (Q3); functest kept |
| 37 | st05 `func_80101A70` | MATCHING (534db70a4, 9f7877981) | a typed tile pair pointer and one block table: `D_8012E7E8` is a real 0x8C-byte symbol of seven 0x14-byte records in `config/symbols.us.ovl.st05.txt` (r5; splat's old `D_8012E7FC` was its second record, now `D_8012E7E8 + 0x14` in `func_801019DC`; the target indexes all through one base); functest kept |
| 32 | st04 `func_80106C5C` | MATCHING (e5a0f9b63, 77754bdd3; census fix 94366efc0) | fresh locals for the box test; functest kept |
| 38 | st03 `func_8010AB8C` | 29 -> 18 (364 / 368 B, score 839), committed 582f8a50c | the position passed directly; a single-use `StgSub *sub` s0 pointer gives 5 (score 25), not kept (devsweep2:220, D7 question) |
| 27 | st02 `func_80100694` | 16 -> 8 (score 140; 4 lines are relocation spelling), committed 3086921ac | random search over the order of the nine independent stores (2026-11-01 ruling) |
| 33 | st05 `func_8011B0B4` | 24 -> 20 (score 440), committed dcd80c74b | case 5 stores f1C, f20, f24 (pos << 16) in field order; statements that read fields, reordered under the store-order ruling (question) |
| 24 | st00 `func_80112F70` | stays 14 (score 601) | body identical; the frame is 0x80 B with 0x48 unused above `ang`: only unused locals (D5) |
| 52 | st00 `func_8010038C` | stays FUNCTIONAL (device body MATCH) | plain form 30 (score 520): the device is a read order, not a store order, so the 2026-11-01 ruling does not cover it |
| 54 | st05 `func_80101420` | stays FUNCTIONAL | plain 30 (score 799); a whole-record `player` pointer (one field read + one pass) 2 (score 10): ruling question |
| 55 | st04 `func_801061D8` | stays FUNCTIONAL | case 27 early read is now an allowed store order; with the pad 3 (score 120), without 13 (score 258): needs D5 |
| 36 | st05 `func_8011B534` | stays 27 (score 330) | case 1: the target stores the 0x52F byte, then loads f56; ours hoists the load. Two-statement, `cycle_block[0xEF] = 0xFF`, swapped statements, `turn_units = obj->f56; turn_units -= ...`, `(u16)` and `(s16)` casts on the bearing term: 27-29 lines (casts 29/205, fewer bytes off but more lines), none kept |
| 39 | st07 `func_801047E0` | MATCHING (2f30f4041, 0963e9cb8) | `f1E += -1 - (s8)f0E / 3` keeps the 1 inline (no parked local, D4 gone); the `f1E - 1 - x` spellings stay 4 (score 135); functest kept |
| 40 | st03 `func_8010AA28` | stays 32 | the position passed directly: 32 (336 / 356 B, score 699); the target keeps `&r->sub` in s1 early for its one store (case 1 `sub.f4 = 0x46`): with a single-use `StgSub *sub` pointer plus the direct position it MATCHes, the same D7 question as row 38; the pointer alone 19 (372 / 356 B), not kept |
| 42 | st02 `func_80100F88` | 37 -> 10 (332 / 332 B, score 200), committed in this round | s8 masks `&= ~2` through the reused `rec` local, `p = &D_800BBC02; *p -= 6` (as in the MATCHING `func_80101154`), the scene's 0x24 pointer read as a PS1-layout word (a field load is hoisted over the global stores). Left: the three `rec` word clears schedule 3 slots late; all nine orders of the five `rec` stores give the same 10. Variants: plain 35/1695, separate `s8 *q` 14/270 |
| 44 | st02 `func_80100524` | 38 -> 10 (360 / 360 B, score 650), committed in this round | the scene's 0x30 pointer read as a PS1-layout word (the field load is hoisted over the global stores, as in row 42), `p = &D_800BBA98; *p += ...` (the target walks it through an address register). Left: the D_8010A5DC load and add schedule two slots late. Variants: word read alone 27/795, pointer alone 22/1150, `phase` computed before the `*p` update 33/1220 (352 B), `phase = D_8010A5DC` early then `+=` 24/955 |

## Round 5 results

r4 review fixes first (c3901e7a0, 5cdfb39f0, 0162dc4db, ade0393dc), then the far rows under the 2026-11-02 rulings. Three more
MATCHING (rows 41, 45 and 49), row 48 closer, rows 43, 46, 47 and 54 tried and left. Rows 56-66 not reached in the time box.

| # | function | result | what was tried |
|---|---|---|---|
| 41 | st08 `func_8010C784` | MATCHING (f5790735e, 6f65ceb95) | functest kept |
| 45 | st05 `func_801139EC` | MATCHING (08c71f89c, 00c38ef54) | no allocation locals, two independent store reorders (2026-11-01 ruling); functest kept |
| 49 | st08 `func_80106254` | MATCHING (6603fabce, 1e0cbeb3f) | the +0x348 block as a typed `StgInward348` sub-record (four field uses, 10-26 ruling), taken before `rand()`; one temporary per axis for each copy. Variants: tail deferred to first use 48 (452 B), block-scope macro temporaries 34 (476 B); functest kept |
| 48 | st05 `func_801188C0` | 52 -> 24 (788 / 784 B), committed 9fafded19 | count block per branch, case 0 store order. Left: the frame is 0x28 against the target's 0x20 |
| 43 | st03 `func_80100BF8` | stays 36-37 | the target passes a0 = 0 to `Stg_run_queued_obj_handlers`: an empty-paren declaration plus `Stg_run_queued_obj_handlers(0)` gives 31, but the callee reads its argument, so the empty-paren ruling does not cover it (question). Ceiling: the target computes the case 4 address once (CSE) where ours recomputes it. Corrected in Round 6: the callee does not read a0, the form gives 36, and the CSE is ours, not the target's |
| 46 | st05 `func_8011CC64` | stays FUNCTIONAL (device body MATCH) | plain direct form 38; one shared tail for the branches 29 (score 266, 436 B). Ceiling: the target takes `rec + 0x440` early in s3 for later use, which only the device form gives |
| 47 | st06 `func_80103438` | stays 47 | a mixed view (some cases through a `player` pointer, others through `D_800B51B0` directly) 18 (720 B); all through the pointer 21 (744 B). The mixed form reads one record through two views, a likely device: not landed (question) |
| 54 | st05 `func_80101420` | stays FUNCTIONAL | rechecked: plain 30, player pointer before the call 30, after the call 30, variant A 12; the 2-line form (score 10) is an interior pointer into the player record (one field + one pass), not a whole-record pointer as Round 4 says. It is still 2 lines off, so the 2026-11-02 pointer ruling gives no MATCH |
| 33 | st05 `func_8011B0B4` | comment only, e73e08836 | the store-order comment the r4 review asked for |
| 38, 40, 42, 44 | | no change | the 2026-11-02 rulings change nothing for these rows |

## Round 6 results

Rows 56-66, nearest first. One more MATCHING (row 62), eight closer FUNCTIONAL bodies committed (rows 56, 57, 58, 60, 61, 63,
64, 66), row 59 no angle, row 65 not reached. Row 43 is answered (correction below). Row 48 was optional ("only if time is left") and was not reached; it is not off limits.

Row 43 correction: the Round 5 note is wrong twice. `Stg_run_queued_obj_handlers` never reads a0 (its first a0 access is a write at 80103BF8), and only `func_80100BF8` passes an argument (0, in the delay slot); its other callers pass nothing. A real `(s32)` prototype would change those callers, so the declaration is empty-paren (the callee does not read its params) and `func_80100BF8` calls `Stg_run_queued_obj_handlers(0)`. Measured: 37 -> 36 (score 932), not 31; dff03fe72. The case 4 ceiling: the target loads and stores `Scene_slot_actors` with a fresh `lui` each time (the scalar-extern form, refused by the 2026-10-28 ruling); `[0]`, `*p` and a cast all give the CSE form. User ruling 2026-11-02: passing an argument to a `(void)` callee through an unprototyped declaration is refused (UB, an extra argument; the empty-paren allowance covers only missing unread parameters). dff03fe72 is reverted: `Stg_run_queued_obj_handlers(void)` again, the call without an argument, 37 lines; the function stays FUNCTIONAL with its functest. Correction: an earlier skip of rows 48, 63
and 65 as "family members" was a name collision across overlays (families match on unit and name); none of them is in a family.

| # | function | result | what was tried |
|---|---|---|---|
| 56 | st06 `func_8011EEBC` | 65 -> 6 (756 / 760 B, score 320), 27bcf5072 | the rand value as `s16`. Left: the target shifts the signed short with `sll/sra` where ours uses `srl`. Farm permuter zh9thkqb (1800 s): best 10, a named `0xF` constant local (device), rejected |
| 57 | st02 `func_8010348C` | 69 -> 42 (356 / 360 B, score 3953), cad42af46 | the form of `func_80102ADC`. The commit subject says 39; the measured figure is 42 |
| 58 | st03 `func_8010AFC0` | 70 -> 56 (score 368), 3e03e5904 | positions passed directly. Left: only the frame (0x20 vs 0x30, a 16 B gap) and the stack offsets it moves (question) |
| 59 | st05 `func_8011D1E0` | stays 73 | no angle in the first 10 min |
| 60 | st05 `func_8012B788` | 74 -> 60 (368 / 372 B, score 1810), d26069fbc | one shared hit test after the band check |
| 61 | st00 `func_8011917C` | 77 -> 27 (528 / 540 B, score 1240), 06c32ae97 | union byte/word buffer, the add folded once |
| 62 | st05 `func_8011EFF8` | MATCHING (f11e84d0b, 06e971b87) | case 0 stores in the original order (independent store order, 2026-11-01 ruling); functest kept |
| 63 | st04 `func_80107264` | 87 -> 71 (740 / 744 B, score 4678 -> 2559), 8be7aef8c | the +0x348 tail as a typed `StgSub64` view (three field uses), `D_800A395A` as `[]`, case 3 with the restore arm first (its branch shape now matches). Variants: without the arm swap 69 lines but score 2999; `D_800A395A[1]` for `D_800A395B` no gain. Left: the case 0 and case 3 store schedules |
| 64 | st05 `func_80125880` | 106 -> 69 (976 / 980 B, score 816), 2f6f08dd7 | coordinate block view, `player` local. r6 review: the `* 0` radius form was refused (no radius exists in the function's inputs or state); r6fix restores the two standalone `rsin`/`rcos` calls: the original calls both at 0x80125BD8/0x80125BE8 and never uses their results (redundant original calls; the x load/store between them keeps x). Now 74 (960 / 980 B, score 1276). Left: the frame 0x58 vs 0x60 (8 B gap) |
| 65 | st08 `func_801018CC` | stays 140 | not reached (time box) |
| 66 | st05 `func_80113E6C` | 253 -> 114 (1364 / 1388 B, score 2430), c27b08784 | control block view, pair index, the pair start unrolled |
