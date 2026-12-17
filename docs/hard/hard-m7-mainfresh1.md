# m7-mainfresh1 r1 — main FUNCTIONAL retries

BASE `88f35106255c5ab0ecbad3fceaa7a30bc6f2bbb9` (master merged into decomp).
Measured each guarded C body with the normal per-unit compiler against the expected object with linked address
resolution. Figures give differing lines, score and built/expected bytes. Declared bytes come from the expected
function size. Scratch forms were compiled individually. The exact promotions also matched the normal linked build.

| Function | BASE lines / score / bytes | Best measured form and disposition |
| --- | --- | --- |
| `Moji_cmd_A5_aim_camera` | 0 / 0 / 528:528 | FUNCTIONAL. The exact guarded body reads stack residue in the fourth vector word and parks a request pointer for one use. Defining word 4 gives 2 / 260 / 528:528 with the other issues still present. Reading the request byte at its use gives 25 / 652 / 516:528. Dropping the dead yaw assignment as well gives 45 / 1309 / 524:528. The fourth word is copied to live camera state, so an unwritten-pad proof needs the downstream readers. [ubmisc1](hard-m7-ubmisc1.md) |
| `func_800137D4` | 8 / 250 / 188:188 | Excluded, `branch-changed`. Arithmetic on the two `0x1000`-word tables gives 0 / 0 / 188:188. This is the same solution as lane4 `998cd7c0161332f005c81665e7bce11c7a957dfe`. A prospective merge of the candidate commit with lane4 conflicts in `src/main/game.c`. The candidate was removed from the index and worktree. Typed rows and deriving the end from the following buffer also measured. [exclretry1](hard-m7-exclretry1.md) |
| `func_80026B04` | 198 / 7082 / 2000:1988 | FUNCTIONAL. The common four-depth GTE store helper gives 193 / 6457 / 2000:1988. Using masks for the high flag checks gives 231 lines. The packet and clipping paths still differ in register lifetimes and frame layout. [ubfree1](hard-m7-ubfree1.md) |
| `func_8002FA38` | 0 / 0 / 444:444 | FUNCTIONAL. Exact baseline has the refused literal fault store. Folding the four-byte header advance into the walk gives 16 / 440 / 440:444 and leaves that store. A PS1 break changes the exception and therefore cannot replace it. [retry33a](hard-m7-retry33a.md) |
| `func_80031AA4` | 42 / 1510 / 328:328 | FUNCTIONAL. Apply and clear one true pending lane at a time ties 42 / 1510 / 328:328. The remaining load/store sequence crosses separate globals. The R3 scalar-as-array form cannot establish their C extent. [cgenpat1](hard-m7-cgenpat1.md) |
| `Bearing_step_toward_angle` | 8 / 105 / 112:112 | FUNCTIONAL. Unsigned wrap for subtract, turn adjustment and negate ties BASE. F1 around the subtract gives 5 / 30 / 112:112. The result starts in `a3` and finishes in `a2`; the target holds the result in `v1`. Narrowing the delta early gives 15 lines. Wide branching, shared sign extension and F2 on the return also miss. [exclretry1](hard-m7-exclretry1.md) |
| `func_80045FE4` | 2 / 260 / 36:36 | FAKEMATCH(D12, edited body), `9d3192ceb`. Assign the single signed result of `func_8002FE74(record[1])`, then return that value in both arms of its sign test. F2 folds the arms and preserves the epilogue's result copy, giving 0 / 0 / 36:36. The narrow-result diagnostic gave 1 line and would require changing the actual interface. F1 and a duplicate call form missed. Registered fixture kept. [calleetype1](hard-m7-calleetype1.md) |
| `func_80046008` | 2 / 260 / 36:36 | FAKEMATCH(D12, edited body), `5a9e67c53`. Same single-call F2 shape as `func_80045FE4`, independently measured at 0 / 0 / 36:36 and linked MATCH. The two functions still have separate registrations in the shared fixture. [calleetype1](hard-m7-calleetype1.md) |
| `func_80057A24` | 11 / 520 / 120:112 | FUNCTIONAL. Snapshot the first selector before the depth-indexed store as the asm does, still reading the selector and table after the opaque call. 4 / 170 / 116:112. F1 around the final load or store and F2 tail forms also give four lines. Remaining difference is the table-result register and immediate return in the load-delay slot. The fixture includes depths beyond the named stack array and callee mutation of selector/table. [ubmisc1](hard-m7-ubmisc1.md) |
| `Cd_supervise` | 20 / 800 / 340:336 | FUNCTIONAL. A status snapshot, guard-first dispatch and a labeled dispatch tail tie 20 / 800 / 340:336. Retry reset forms also leave the result-buffer address shared across library calls. No change to the D1 compiler settings. [mainfm2](hard-m7-mainfm2.md) |
| `func_800133D8` | 8 / 340 / 52:64 | FUNCTIONAL. Clear the low half and two named pad bytes independently, 8 / 340 / 52:64. G0 diagnostic gives 9 / 45 / 64:64. The unit setting does not carry a ruling and a word cast would cross independently typed fields. [union1](hard-m7-union1.md) |
| `func_800177CC` | 2 / 105 / 24:20 | FUNCTIONAL. Typed endpoint in the loop ties BASE. Offset, preincrement, separate final store and explicit backedge trials retained a cursor copy or added an instruction. The last word is part of the fill. [cgenpat1](hard-m7-cgenpat1.md) |
| `func_800177E0` | 4 / 115 / 28:24 | FUNCTIONAL. Labeled backedge using the previous cursor from postincrement gives 2 / 115 / 28:24. The extra cursor copy still precedes the branch. Breaking before or after increment and a store in the condition also miss. [exclretry1](hard-m7-exclretry1.md) |
| `func_800177F8` | 3 / 210 / 40:40 | FUNCTIONAL. Negative test and explicit backedge give 3 / 170 / 36:40. Named sentinel, one return and F2 return retain the load/constant register split or change the branch sequence. No scan past the inclusive last word. [cgenpat1](hard-m7-cgenpat1.md) |
| `func_8001782C` | 7 / 65 / 52:52 | FUNCTIONAL. Postincrement at the loads or store gives the same seven register differences. The AND-complement rewrite changes code size and instruction choice. The source and destination still walk forward for overlapping inputs. [censusnear3](hard-m7-censusnear3.md) |
| `func_8001B33C` | 20 / 682 / 152:168 | FUNCTIONAL. Bounded typed cursor with early continues or switch on playback mode gives 15 / 233 / 164:168. A second cursor started four bytes into the table would advance to byte 0x24 beyond the 0x20-byte table. [mainretry3](hard-m7-mainretry3.md) |
| `func_800221E0` | 2 / 210 / 380:380 | FUNCTIONAL. Aggregate initialization, moving queue cursor and full-word selector were worse. Target has a nop where C writes `SVECTOR.pad`, and reverses the address add's operands. The GTE load reads a full word across that pad, so the initialized half stays. [ubfree1](hard-m7-ubfree1.md) |
| `func_80027678` | 2 / 205 / 500:500 | FUNCTIONAL. Narrowing the timer delta with `u16` ties BASE. Dropping the frame gap gives 12 lines and splitting the pair of masks gives 35. The residue is the address load of `Draw_timer_last`; the user ruled out replacing this game extern with a fixed address on 2026-11-04. [Function rulings](../lane-rules-functions.md) |
| `func_80031734` | 3 / 65 / 120:120 | FUNCTIONAL. Cursor with continue, compound mark store and shifted probe tie. Explicit mask-before-clear gave 11 / 80 / 120:120. The target schedules the bitmap load and mask before the word clear. Later byte writes must retain their order relative to the overlapping word store. [retry41m](hard-m7-retry41m.md) |
| `func_80037CD8` | 0 / 0 / 648:648 | FUNCTIONAL. Exact baseline holds the refused inner-loop record offset. Removing the frame gap gives 4 / 26 / 648:648 with that issue still present. Computing the offset once at selection gives 29 lines and computing at use gives 37. [heldmatch1](hard-m7-heldmatch1.md) |
| `func_80037FB4` | 106 / 6176 / 908:880 | FUNCTIONAL. Typed scratchpad matrix with named bytes 18 and 19 gives 97 / 5371 / 876:880. Reload the unsigned shift byte and apply PS1 variable-shift semantics, 97 / 4307 / 916:880. Separate pair stores, snapshots and keep-after-transpose variants still miss. [framesib4](hard-m7-framesib4.md) |
| `func_80060DB8` | 9 / 635 / 180:172 | FUNCTIONAL. Bytewise comparisons give 8 / 1000 / 196:172. Packing the two bytes explicitly gives 12 / 1220 / 196:172. The historical wider load cannot set an extent for the byte table. [bytepair3](hard-m7-bytepair3.md) |
| `func_8002196C` | 22 / 805 / 420:424 | FUNCTIONAL. Aggregate zero initialization with explicit vector lanes gives 50 / 1765 / 460:424. The GTE load needs a defined upper half and the distinct stack layout still misses. [mainninth1](hard-m7-mainninth1.md) |
| `func_8002466C` | 18 / 500 / 1352:1344 | FUNCTIONAL. Three independent stores to the initialized vector pad halves tie BASE. Zeroing the whole aggregate gives 49 / 3065 / 1444:1344. Keep the halfwords defined for the full-width GTE loads. The triangle packet register and UV averaging registers still differ. [ubfree1](hard-m7-ubfree1.md) |
| `func_80023EA8` | 183 / 5231 / 1992:1988 | FUNCTIONAL. Split the clipping gate into nested tests, tying BASE. Explicit individual GTE depth stores give 188 lines and conditional depth ordering gives 204. Frame allocation, packet lifetimes and join layout remain. [mainbig1](hard-m7-mainbig1.md) |

## Promotions

The 2026-11-18 F2 ruling covers the duplicate result arms. Both wrappers pass one zero-extended record byte to
the existing signed 32-bit callee, make exactly one call and return its result for every sign. Both promotion commits
passed `make check` and linked `tools/diff.py`. The `[sym]` pass `c3f39f84d` records the two wrappers with their existing
address names. The byte and the result have names, while the ownership of the record is still unverified.

## Farm permuter submissions

`tools/permute_farm.py --where any`, 1,800 seconds per BASE search and 1,500 seconds for the two alternate seeds. Jobs use the guarded BASE form except the explicitly
labeled seeds below. See the task report for scheduler exits or cancellation and any result remeasurement.

| Function or seed | Job |
| --- | --- |
| `func_800133D8` | `opji0arw` |
| `func_800137D4` | `opjj5jbr` |
| `func_800177CC` | `opjiqweg` |
| `func_800177E0` | `opjiz8nk` |
| `func_800177F8` | `opjj5pue` |
| `func_8001782C` | `opjii1x5` |
| `func_8001B33C` | `oprs2cir` |
| `Cd_supervise` | `oprs1wno` |
| `func_800221E0` | `oprssj79` |
| `func_8002466C` | `oprsqrd5` |
| `func_80027678` | `oprslvwa` |
| `func_80031734` | `opjhwm5t` |
| `Bearing_step_toward_angle` | `opji2v6m` |
| `Bearing_step_toward_angle`, unsigned subtraction with F1 | `oqoypc0a` |
| `func_80045FE4` | `opjixyyt` |
| `func_80046008` | `opjilnem` |
| `func_80057A24` | `opjj5x5v` |
| `func_80057A24`, early selector | `oqnfpbab` |
| `func_80060DB8` | `opjj21wj` |

## 2026-11-22 m7-mainretry6 r1

- `Boot_start_title_task` (64 B) remains FUNCTIONAL. The word clear establishes the first four TaskRec byte lanes. Naming them and using the R1 `PS1_SET_BYTE_QUAD` split left 9 changed diff lines, score 345, and 52 of 64 bytes in the guarded comparison. The normal linked trial left 10 differing words. A diagnostic `-G0` build reached score 45 at 64 bytes. Zero required new absolute externs at AA8/AAC/AB0, or an absolute AA8 plus three independent stores in `game.c` and its compiler configuration. Both paths depend on an unapproved D1 change. No dedicated fixture or farm run.
- `Tile_draw_by_depth` (424 B) remains FUNCTIONAL. Omitting the VZ padding input under ruling 13 and using typed `HedRecord.node` reached 15 changed diff lines, score 535, and 416 of 424 bytes from 24/820/420. Typed stage fields and an early scalar count read left the register move, absolute count reload and delay-slot differences. Jobs `rl04bqvt` and `rlccvzgc` both reached the 1,800-second limit. The first dropped the queue return and skipped two GTE control restores. The second also dropped the queue return, returned before the transform and draw, and scaled the stage offset incorrectly.
