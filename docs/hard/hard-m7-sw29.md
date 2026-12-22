# Hard log: swarm wave 29 functions that needed a scheduling device (m7-sw29int)
Wave 29 (`sw29`, one function per commit) was integrated by `m7-sw29int1`. `tools/devicelint.py` flagged these functions: each had its
honest form tried (no device) and did not match, so each went back to `INCLUDE_ASM`. The figure is the best honest form's `tools/diff.py` result;
the device is what the swarm's version needed to match.
| Function | Unit | Best honest figure | Device it needed |
|---|---|---|---|
| `func_80110E1C` | st13/walker | sibling of st12 func_80105DA0: constant inlined 50 lines differ, 440 vs 472 B | D4 zero halfword local |
| `Stg_intro_step` | st1b/walker_talk_actor | sibling of st12 func_80105DA0: constant inlined 50 lines differ, 440 vs 472 B; plus D10 scheduler comment | D4 zero halfword local |
| `func_80100E5C` | st17/stage_entry_and_health_hits | constant inlined (author's measure): 12 lines differ, 172 vs 180 B | D4 constant 0x02000000 in a local, D9 s8 loop index (s32: 32 lines, 176 B) |
| `func_8010B68C` | st17/orbit_actor | constant -8 inline: 2 lines differ (same size) | D4 constant -8 in a local; also a cursor view and an in-test increment |
| `func_8012B948` | st05/trial_opening | pad removed: 4 lines differ (frame 8 B smaller) | D5 unused frame-pad local s32 pad[2] |
| `func_80122268` | st1a/boss_and_shots | pad removed: 6 lines differ (frame 0x18 vs 0x40) | D5 unused frame-pad local s32 pad[10] |
| `func_80122A24` | st1a/boss_and_shots | pad removed: 16 lines differ (frame 0x10 smaller) | D5 unused frame-pad local s32 pad[4] |
| `func_80107060` | st00/interactive_objects | address inlined at its use: 21 lines differ, 344 vs 352 B | D7 early-address pointer grp = obj + 0x308 formed before a call |
| `func_80100ACC` | st17/stage_entry_and_health_hits | address inlined at the call: 5 lines differ (store of f32E moves after the table load) | D7 early-address pointer sub = arg0 + 0x328 |
| `func_8010720C` | st19/near_actors_and_gun_foes | address inlined at its use: 20 lines differ, 424 vs 440 B | D7 early-address pointer sub = arg0 + 0x2E8 |
| `func_8011C790` | st1a/foe_combat | address inlined at its use: 2 lines differ (lh 0x4dc(s1) instead of 0x9c(s1) through the saved pointer) | D7 early-address pointer tail = r + 0x440 |
| `func_8010B77C` | st1d/gunner_and_patrol | address inlined at its use: 15 lines differ, 332 vs 340 B | D7 early-address pointer cntp = arg0 + 0x308 |
| `func_80113788` | st1d/interactive_object | address inlined at its use: 20 lines differ, 344 vs 352 B | D7 early-address pointer grp = arg0 + 0x308 |
| `func_80100F88` | st02/opening_flight_scene | 8 lines (score 190), plain f1C/f20/f24 field stores | raw word stores via an offset view to order stores |
| `func_801091F0` | st0a/woods_boss | 20 lines, 168 vs 164 B with p->fE read in place | a halfword read hoisted into a local to schedule ahead of the stores |
| `func_80108040` | st0d/near_actors_and_awards | 32 lines with a plain entry pointer a[4] | the entry address re-read through a word view before each field, to keep the loads behind the stores |
| `func_801006A8` | st16/flight_scene_cues | 20 lines (score 1075) with the stores in plain address order | the constant 2 stored first, out of order, to hold it in a register |
| `func_80107724` | st19/near_actors_and_gun_foes | 28 lines, 360 vs 372 B with the sub348 pointer taken at its first use | the pointer taken before the first call, to land in a saved register |
| `func_80111458` | st19/cutscene_cues | 11 lines, 12 B short with a plain rec->f10 read | the f10 read through a word view at +0x10 to keep it behind the D_800BC7D4 store |
| `func_801254E8` | st1a/quad_actors_shutters | 20 lines (score 895) with the packet words stored in index order | the packet words stored in a fixed non-index order (2,4,7,9,3,5,6,8) to match the schedule |
| `func_801082F0` | st08/walkers_and_painter | plain `&= ~2` clears: 3 lines differ (andi 0xFD instead of li -3 / and) | D4 constant ~2 parked in a non-const local `keep` |
| `func_80100A7C` | st16/flight_scene_cues | plain `&= ~2` clears: 11 lines differ (andi 0xFD, a0/a1 allocation) | D4 constant ~2 parked in a non-const local `mask` |
| `func_8010E8A0` | st0e/switches_and_objects | dead `i = 0` removed: 17 lines differ, 368 vs 372 B | D1 dead write `i = 0` before the entry test |
| `func_8010469C` | st02/flight_motion | ot read after the clut/tpage stores: 9 lines differ (score 870) | the ot address read before the clut/tpage stores to fix the schedule |
| `func_80106C5C` | st04/gate_tour_actors | dz computed inside the dx test: 23 lines differ (score 1360) | dz formed before the first bounds test to schedule the z load |
| `func_80104740` | st0a/near_actors | tgt->f56 read at the f56 store: 15 lines differ (score 895) | the target yaw read into a u16 local before the f110/f328/f32C stores |
| `func_80114BC8` | st13/tile_scripts_boss_trio | table halfword read at the pos.x store: 14 lines differ, 300 vs 296 B | the halfword hoisted into a local above the pos.y = -1 store |
| `func_8010CB98` | st14/boss_and_lake_group | g->f6 & 0xF taken after the f44 store: 15 lines differ, 540 vs 536 B (inline per test: 18 lines) | the f6 & 0xF read held in a local before the f44 store |
| `func_801022DC` | st1a/main_gate_scenes | flat `D_8012F710[arg1 * 7 + (rand() & 7)]` (either operand order): 6-7 lines differ, 344 vs 348 B (base address formed before the index add) | the out-of-bounds 2-D index `[arg1][rand() & 7]` (column 7 reads the next row) |
| `func_80100D84` | st1e/ending_scene | unused `StgPos pos` and its three stores removed: 10 lines differ, 204 vs 220 B | D5 write-only frame-pad local `StgPos pos` |
| `func_80101CE8` | st18/takeoff | `s32 sp10[4]` (the callee's real Word4): 6 lines differ, frame 0x28 vs 0x30 | D5 two padding words `sp10[6]` to size the frame |
| `func_8010160C` | st1a/main_gate_scenes | `&= ~2` literals: 5 lines differ (andi 0xFD instead of -3 in a register) | D4 constant `mask = ~2` parked in a local |
| `func_8010441C` | st1a/title_sequence | `&= ~2` literals: 7 lines differ (andi 0xFD instead of -3 in a register) | D4 constant `mask = ~2` parked in a local |
| `func_80100AE8` | st18/takeoff | `0x4210` literal in the loop store: 4 lines differ | D4 constant `bright = 0x4210` in a local |
| `func_80125628` | st1a/quad_actors_shutters | `else if (sub == 1 || sub == 2)` one body: 9 lines differ, 532 vs 536 B | identical arms for sub 1 and 2 kept apart to stop range folding |
| `func_801226E4` | st1a/boss_and_shots | one `if (t < 0x3C)` with an inner `if (t < 0xA)` and a common position tail: 15 lines differ, 824 vs 832 B | the position-update tail written in both arms to keep `t` out of a saved register |
| `func_8012A118` | st1a/effects | `if (t >= 7 || t < 4)` one body, no goto: 7 lines differ, 340 vs 344 B; with the table/f03 reads also moved to their uses: 28 lines, 336 vs 344 B | D8 goto into the second range test to stop folding; early reads of e46 and f03 held across the matrix init |
| `func_8011BA74` | st1a/foe_combat | `(D_800BBCF8[s->f04] >> 8) + y`: 6 lines differ, 528 vs 524 B (lhu, sll, sra instead of lh, sra) | the cancelling `* 0x100 >> 16` to select lh |
| `func_80103CB8` | st1a/title_sequence | `arg0->f24` translated inside the successful-allocation arm: 5 lines differ | the source address translated before the allocator call and held across it |
| `func_8010CF78` | st1d/gunner_and_patrol | plain locals: 9 lines differ, 260 vs 268 B (frame 0x18 vs 0x20, no spills; one or two locals alike) | local `StgRec *objs[2]` only to shape the stack frame and spills (review r1b P2 1) |
| `func_80111B1C` | st19/cutscene_cues | direct consecutive stores, tab[arg0].w at the last store: 21 lines differ (score 975) | D3 do-while(0) wrappers against load hoisting, early address `w_ptr = &tab[arg0].w` |
| `func_8010A7E4` | st17/orbit_actor | mask inlined (goto loop kept): 15 lines differ (score 720; loop counter and mask swap registers) | D4 constant parked in local `mask = (1u << 24) - 1` to keep it in a0 |
| `func_8011696C` | st17/air_battle_timeline | literal 0x200 and D_800C1C86[0] direct: 25 lines differ, 244 vs 248 B (score 645) | D4 constant parked in local `lim = 0x200`, pointer local `dec` for address formation |
| `func_80118578` | st17/air_battle_timeline | literal ~2 at each clear: 10 lines differ, 208 vs 212 B (score 780) | D4 constant `mask = ~2` parked in a local to share one register |
| `func_801033E4` | st17/air_battle_parts | table word and index read at the lookup: 5 lines differ (score 385) | statement order: `k = arg0->f02` and `tbl = D_80098844[0]` cached early before unrelated stores |
| `func_80114E60` | st19/group_actors | subrecord address `(u8 *)arg0 + 0x4E0` at each func_80114FC4 call: 27 lines differ, 344 vs 356 B (score 1394) | D7 early-address pointer `ent = arg0 + 0x4E0` held across func_800322A8 |
| `func_80101DFC` | st1d/stage_entry_and_path_actor | byte +0x43A written directly: 14 lines differ, 248 vs 268 B (score 989) | D7 early-address pointer `sub = arg0 + 0x3E0` before the animation calls |
| `func_80102864` | st1d/stage_entry_and_path_actor | `h->f0B = h->f0B + 1` at the store: 13 lines differ (score 965) | statement order: `next_act = h->f0B + 1` computed before unrelated stores |
| `func_80102B54` | st1d/stage_entry_and_path_actor | `h->state = h->state + 1` at the store: 12 lines differ (score 120) | statement order: `next = h->state + 1` computed before the flag-byte clear |
