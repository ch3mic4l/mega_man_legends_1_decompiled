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
| 4 | st08 | `func_80105F1C` | 420 | 2 | register choice, missing 4 B (stageasm25, farmhits15 permuter ozc1lmwe best 100) | y | in |
| 5 | st06 | `func_80119B78` | 276 | 3 | link-word store order, K&R narrow args (stageasm39); farm uo02qeva best 80 | y | in |
| 6 | st08 | `func_80101604` | 404 | 3 | reload after D_800C0C26 store; permuter 0 only with `do{}while(0)` (stageasm25) | y | in |
| 7 | st08 | `func_801082F0` | 464 | 3 | `li -3; and` vs `andi 0xFD`; permuter 0 only with a parked `~2` (stageasm25/33) | y | in |
| 8 | st06 | `func_801067CC` | 176 | 5 (180 / 176 B) | loop/init scheduling; j427 best a device (stageasm39/47) | y | in |
| 9 | st05 | `func_80116A2C` | 324 | 5 (plain 1, repromote2) | same overlapping 0x21A word + halfword as st06 func_80112C9C; PS1_ORDER barrier | y | excluded: overlapping word+halfword, as func_80112C9C |
| 10 | st05 | `func_8011CE1C` | 368 | 5 | D10 raw stores + read-back shifts (devsweep2/3) | n | in |
| 11 | st00 | `func_80119580` | 460 | 6 | signed palette shifts; `(u32)` spellings change code (devsweep2) | n | in |
| 12 | st02 | `func_8010469C` | 468 | 7 (honest order 9) | early OT read before clut/tpage stores; farm txzkkcx5 hit only via an early read (stageasm19/45, sw29) | y | excluded: dead end: needs the early OT read device |
| 13 | st00 | `func_801129D4` | 224 | 8 | state-byte placement; j400/j428 best = reordered state increment (rejected) | y | in |
| 14 | st04 | `func_801076F0` | 248 | MATCHING (r1): table typed `u8 D_8010CA9C[][3]`, read `D_8010CA9C[idx][i]`, no base local | steering local + order (devsweep2, repromote2) | y | in |
| 15 | st06 | `func_80120968` | 164 | 9 | constant / kind-byte allocation (stageasm39) | y | in |
| 16 | st05 | `func_80110214` | 304 | 0 with device; plain, permuter best 10 | `sub++; sub--;` (devsweep1) | y | in |
| 17 | st05 | `func_8010CE38` | 396 | 0 with D7; 10 inlined (384 / 396 B) | D7 single-use pointer; d7conv1 ruling 2026-10-26: stays | n | excluded: D7 ruling |
| 18 | st08 | `func_80105D54` | 456 | 10 (460 / 456 B) | store order (devsweep2) | y | in |
| 19 | st08 | `func_8010BECC` | 536 | 10 | early read + steering local (devsweep2) | y | in |
| 20 | st02 | `func_80100B6C` | 292 | 0 with device; plain 11 (296 / 292 B) | store order (devsweep2, repromote2) | n | in |
| 21 | st06 | `func_80114988` | 352 | 0 with pad; 11 without | stageasm39: without the private pad 11 lines | n | excluded: frame device only, no sibling |
| 22 | st06 | `func_80104344` | 176 | 13 | store order; plain asm-order 10 (repromote1) | y | in |
| 23 | st05 | `func_8012B948` | 204 | 13 | two-call form; NFS search u4uw45j6 311k iterations (stageasm3/49) | y | in |
| 24 | st00 | `func_80112F70` | 160 | 14 | unused frame locals (stageasm47) | n | excluded: frame device only, no sibling |
| 25 | st06 | `func_80105234` | 180 | 14 | twin of func_80104344, same store order | y | in |
| 26 | st02 | `func_801018DC` | 256 | 14 | D4 parked constants removed (repromote3) | n | in |
| 27 | st02 | `func_80100694` | 148 | 16 | D4 parked constants removed; plain 12 (repromote3) | n | in |
| 28 | st03 | `func_8010D400` | 192 | 16 (176 / 192 B) | shared delay-slot entry boundary, held tail address (ptrorder:734) | y | excluded: same boundary as func_8010D3E4 |
| 29 | st06 | `func_80117BF0` | 516 | 0 with D7; 19 inlined (504 / 516 B) | D7 single-use pointer; d7conv1 ruling: stays | n | excluded: D7 ruling |
| 30 | st03 | `func_8010B6D0` | 268 | 23 (292 / 268 B) | early f2C pointer (devsweep2); plain x,y,z 6 (repromote2) | n | in |
| 31 | st05 | `func_80125F34` | 136 | 24 (128 / 136 B) | smallasm1, stageasm21, stageasm33, sweep86 | y | in |
| 32 | st04 | `func_80106C5C` | 552 | 24 (556 / 552 B) | smallasm2, stageasm21, stageasm33, stageasm49, sw29 | y | in |
| 33 | st05 | `func_8011B0B4` | 792 | 24 (788 / 792 B) | farmhits7, farmperm4, hard, pc-card-t9, stageasm33, stageasm49 | y | in |
| 34 | st05 | `func_80106564` | 268 | 0 with device; plain 25 (score 830) | store order (devsweep2, repromote2) | y | in |
| 35 | st02 | `func_80101CC0` | 792 | 27 (804 / 792 B) | devsweep2, pc-card-t9, stageasm45, stageasm51, stageasm54, sweep63, sweep64, swe | y | in |
| 36 | st05 | `func_8011B534` | 956 | 27 | farmhits7, farmperm4, hard, pc-card-t9, stageasm33, stageasm49 | y | in |
| 37 | st05 | `func_80101A70` | 372 | 28 (380 / 372 B) | dwaudit, pc-card-t9, smallasm2, stageasm30, stageasm33, stageasm49, stageasm53 | y | in |
| 38 | st03 | `func_8010AB8C` | 368 | 29 (384 / 368 B) | devsweep2, stageasm26, stageasm40, stageasm45, stageasm51 | n | in |
| 39 | st07 | `func_801047E0` | 292 | 32 | devsweep2, stageasm20, stageasm46, stageasm51 | n | in |
| 40 | st03 | `func_8010AA28` | 356 | 32 (352 / 356 B) | devsweep2, stageasm26, stageasm43, stageasm45, stageasm51 | n | in |
| 41 | st08 | `func_8010C784` | 928 | 36 (916 / 928 B) | ovlbig1, stageasm10, stageasm25, stageasm33, stageasm49, stageasm53, swarm31 | y | in |
| 42 | st02 | `func_80100F88` | 332 | 37 (328 / 332 B) | farmhits3, smallasm2, stageasm19, stageasm45, stageasm51, sw29, sweep88 | n | in |
| 43 | st03 | `func_80100BF8` | 724 | 37 (728 / 724 B) | card-t9zx, pc-card-t9, pc-port, stageasm45 | y | in |
| 44 | st02 | `func_80100524` | 360 | 38 | farmhits7, pc-card-t9, ptrorder, smallasm2, stageasm19, stageasm45, stageasm51,  | y | in |
| 45 | st05 | `func_801139EC` | 1152 | 0 with device; plain 38 (1140 / 1152 B) | allocation locals + overlapping stores | y | in |
| 46 | st05 | `func_8011CC64` | 440 | 1 with device; plain 39 | early flag pointer + steering local (devsweep2); stageasm49 plain 39 | n | in (far) |
| 47 | st06 | `func_80103438` | 728 | 47 (708 / 728 B) | farmhits17, stageasm27, stageasm39, stageasm41, stageasm47, stageasm48, stageasm | n | in |
| 48 | st05 | `func_801188C0` | 784 | 52 (788 / 784 B) | stageasm3, stageasm30, stageasm33, stageasm49, stageasm53, sweep100, sweep97 | n | in |
| 49 | st08 | `func_80106254` | 468 | 0 with device; plain 54 (452 / 468 B) | early read + steering local | y | in |
| 50 | st08 | `func_80108040` | 320 | 0 with device; plain not measured | steering local + order (devsweep2) | y | in (plain form unmeasured) |
| 51 | st00 | `func_8010606C` | 428 | 0 with device; plain not measured | store order (devsweep2) | n | in (plain form unmeasured) |
| 52 | st00 | `func_8010038C` | 524 | 0 with device; plain not measured | rect fields read interleaved (devsweep2) | y | in (plain form unmeasured) |
| 53 | st00 | `func_801010C4` | 672 | 0 with device; plain not measured | state 7 stores D_800C356C first (devsweep2) | n | in (plain form unmeasured) |
| 54 | st05 | `func_80101420` | 712 | 0 with device; plain not measured | interior pointer + stack-residue word (devsweep2) | y | in (plain form unmeasured) |
| 55 | st04 | `func_801061D8` | 912 | 0 with device; plain not measured | early read in case 27 + pad (devsweep2) | y | in (plain form unmeasured) |
| 56 | st06 | `func_8011EEBC` | 760 | 65 (740 / 760 B) | ptrorder, stageasm27, stageasm39, stageasm41, stageasm47, stageasm48, stageasm50 | n | in |
| 57 | st02 | `func_8010348C` | 360 | 66 (396 / 360 B) | ptrorder, smallasm2, stageasm19, stageasm45, stageasm51 | n | in |
| 58 | st03 | `func_8010AFC0` | 780 | 70 (828 / 780 B) | devsweep2, stageasm26, stageasm45, stageasm51 | n | in |
| 59 | st05 | `func_8011D1E0` | 928 | 73 (920 / 928 B) | hard, ovlbig1, pc-card-t9, stageasm33, stageasm49, stageasm53 | y | in |
| 60 | st05 | `func_8012B788` | 372 | 74 (360 / 372 B) | farmhits24, smallasm2, stageasm21, stageasm3, stageasm33, stageasm49, stageasm53 | n | in |
| 61 | st00 | `func_8011917C` | 540 | 77 (544 / 540 B) | smallasm2, stageasm19, stageasm47, stageasm48, stageasm50, sweep100, sweep96 | y | in |
| 62 | st05 | `func_8011EFF8` | 1448 | 78 (1436 / 1448 B) | hard, pc-card-t9, stageasm33, stageasm49, stageasm53, sweep99 | y | in |
| 63 | st04 | `func_80107264` | 744 | 87 (740 / 744 B) | farmhits17, stageasm21, stageasm33, stageasm49, stageasm53 | n | in |
| 64 | st05 | `func_80125880` | 980 | 104 (920 / 980 B) | ovlbig1, ovlbig3, stageasm33, swarm31 | n | in |
| 65 | st08 | `func_801018CC` | 1720 | 140 | farmhits24, ovlbig2, stageasm10, stageasm25, stageasm33, stageasm49, stageasm53 | y | in |
| 66 | st05 | `func_80113E6C` | 1388 | 253 (1164 / 1388 B) | ovlbig1, ovlbig2, pc-card-t9, stageasm33, stageasm49, stageasm53, sweep100, swee | n | in |
| 67 | st02 | `func_80105AB8` | 368 | 0 (needs its pad) | isolated unused frame local (devsweep2:108, stageasm45) | n | excluded: frame device only, no sibling |
| 68 | st00 | `func_801164A8` | 432 | 0 (needs its pad) | unused frame local area, no sibling (devsweep2) | n | excluded: frame device only, no sibling to share the slot |
| 69 | st06 | `func_80105D20` | 2296 | 0 (needs its pad) | unused frame local area, no sibling (devsweep2, stageasm47) | n | excluded: frame device only, no sibling |

## Round 1 results

(filled in as the round goes)
