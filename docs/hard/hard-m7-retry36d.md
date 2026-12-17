# m7-retry36d r1 FUNCTIONAL retries

Baseline `c5a87730557283edeea8206e7790b917f4182044`. MATCHING gained 2 functions and 684 B. FAKEMATCH gained 1 function and 36 B.

## The 472-byte family

All four bodies match in the normal linked PS1 build with the st13 parked `s16` zero and
each overlay’s local stage access. The combined four-body `make check` verified all 251 disc files
and the disc image. The FAKEMATCH rule requires the existing FUNCTIONAL body unchanged.
Each candidate adds the parked zero and changes the turn expression. All four stay FUNCTIONAL
with the shared fixture `src/pc/functest/st12_func_80105DA0.c` while that rule applies.

| Unit | Function | Unchanged | st13 form | Local stage access |
|---|---|---:|---:|---|
| st03 | `Stg_intro_step` | 50 / 1073, 440 B | MATCH, 472 B | `*(s8 *)&Game_stage` |
| st10 | `Stg_intro_step` | 50 / 1073, 440 B | MATCH, 472 B | `Game_stage[0]` |
| st12 | `func_80105DA0` | 50 / 1073, 440 B | MATCH, 472 B | `Game_stage[0]` |
| st1b | `Stg_intro_step` | 50 / 1073, 440 B | MATCH, 472 B | `Game_stage[0]` |

## Remaining codegen rows

The census returns 26 rows (38,780 target bytes) with class `codegen` and empty `retries_since` after
excluding the retry36a/b/c brief pools. The table uses the current name `Stage_effect_pickup_test`
for the census row `func_80046A0C`. Scores come from the normal address-resolved PS1 link.
Each result gives differing lines, diff score and candidate bytes. The two camera rows are MATCHING.

| Unit | Function | Target (B) | Unchanged | Alternate forms | Residue or ruling |
|---|---|---:|---:|---|---|
| st1a | `func_80118270` | 108 | 9 / 53, 108 B | Enum argument (tie). Implicit record conversions (tie). Initial actor argument (tie). Ordinary two call block (tie). Permuter zero MATCH, 108 B. Typed owner first (tie). | Call argument and actor reload ordering. The farm exact form adds a write-only temporary and a dummy do-while around two real calls. |
| st02 | `func_80100694` | 148 | 15 / 625, 148 B | Assembly store order 18 / 355, 148 B. Early scene guard (tie). Typed scene target (tie). | The scene guard and typed target pointer tie. Assembly-order stores lower the score but reorder stores solely for codegen. |
| main | `Stage_effect_pickup_test` | 296 | MATCH, 296 B | Bounded physical table labels 65 / 5775, 352 B. Halfword table products (tie). | The unchanged casts read halfwords from byte tables. The halfword-array alternative spans symbols with independent uses, including angle data at Stage_pickup_spray_angle_steps. A typed enclosing object would need independent layout evidence. |
| main | `func_8003A264` | 336 | 5 / 75, 336 B | Camera capture after defaults MATCH, 336 B. Camera capture after pitch MATCH, 336 B. Camera capture before defaults MATCH, 336 B. Camera default comma sequence (tie). Camera default read after height (tie). Camera default shared value (tie). Camera height before distance MATCH, 336 B. Camera height then distance defaults 9 / 495, 336 B. Common distance assignment (tie). Group distance and height (tie). Typed vector byte copy (tie). Vector component copy 57 / 3330, 352 B. | MATCHING. Copies the existing four-word camera vector with memcpy and groups the independent default stores before reading the tuning values. |
| main | `func_80039E50` | 348 | 8 / 140, 348 B | All typed camera members (tie). Camera capture after defaults MATCH, 348 B. Camera capture after pitch MATCH, 348 B. Camera capture before defaults MATCH, 348 B. Camera default comma sequence (tie). Camera default read after height (tie). Camera default shared value (tie). Camera height before distance MATCH, 348 B. Camera height then distance defaults 11 / 695, 348 B. Camera work members (tie). Common distance assignment (tie). Group distance and height (tie). | MATCHING. Uses existing CameraWork fields, copies the home vector as Vec16 and groups the independent default stores before reading the tuning fields. |
| main | `func_80019DE0` | 436 | 25 / 885, 436 B | Slot index loop 39 / 2290, 436 B. | Counting a slot index changes the actor-slot loop's allocation and stride scheduling. |
| main | `Moji_start_slot_message` | 476 | 11 / 63, 476 B | Named other slot (tie). Named stop mask (tie). Nonzero other slot stop (tie). Separate cd stop guards (tie). Switch for text offset (tie). Unsigned entry byte (tie). | Register allocation around the CD stop and slot flag store persists. |
| main | `Moji_cmd_EC_swap_answers` | 548 | 3 / 20, 548 B | Byte answer and typed pad 17 / 730, 540 B. Compose pad halfwords 23 / 622, 544 B. Direct selected byte sum 17 / 730, 540 B. Pad pair byte copy 16 / 192, 552 B. Selected byte sum operand order 16 / 725, 540 B. Typed pad and answer index 17 / 730, 540 B. Typed pad halfword 16 / 720, 540 B. | The baseline reads a word across hB8/hBA. The typed hBA mask and byte copy remove the cast read and leave branch and frame differences. |
| st08 | `func_8010F6C4` | 572 | 22 / 340, 572 B | Word direction mask 43 / 755, 568 B. | An explicit word mask fails to recover the direction dispatch and its operand scheduling. |
| main | `func_80019210` | 692 | 15 / 90, 692 B | Ordering table member (tie). Plain frame decrement 80 / 1272, 680 B. Pointer before dimensions (tie). Row pointer 73 / 2150, 688 B. | The ordering-table field and moving the existing pointer before dimensions tie. Direct decrement and a row pointer worsen scheduling. |
| main | `func_80058F18` | 996 | 20 / 605, 988 B | Local text index (tie). Typed pad difference 37 / 3780, 952 B. Typed pad pair 28 / 1085, 996 B. | Index changes tie. Pad pair fields recover size but widen the diff. The typed pad subtraction shortens the routine. |
| main | `func_80049C54` | 1036 | 13 / 310, 1028 B | Symmetric wrap magnitudes 20 / 1015, 1008 B. | Symmetric magnitude calculation worsens threshold scheduling and shortens the wrap path. |
| main | `func_8002A6E8` | 1152 | 137 / 3561, 1128 B | Native vertex count width (tie). | Changing vertex count width gives the same linked result. The vertex loop structure remains the next issue. |
| main | `func_8004441C` | 1296 | 99 / 1270, 1308 B | Direct step members 119 / 5685, 1228 B. Separate first threshold 112 / 1685, 1296 B. | A separate threshold recovers size only. Direct f44/f46 fields remove the adjacent-halfword pointer arithmetic but widen the scheduling gap. |
| main | `func_80029C18` | 1344 | 276 / 19571, 1480 B | Split depth guards (tie). Typed gte vertices 222 / 15080, 1416 B. | An SVECTOR array improves the score. Depth/GTE scheduling and the original unwritten vertex padding still need real-layout analysis. |
| main | `func_8001456C` | 1364 | 21 / 1095, 1360 B | Named first tab colour 54 / 2855, 1364 B. | Naming the initial tab colour increases the instruction differences in the colour setup. |
| main | `func_80052B04` | 1620 | 63 / 1046, 1620 B | Explicit sense bit (tie). | The explicit sense bit ties the menu input test and branch scheduling. |
| main | `func_80020BB4` | 1700 | 110 / 1932, 1708 B | Inline index sense (tie). | Inlining the index sense leaves the same extra two instructions. |
| main | `func_80021B14` | 1740 | 427 / 39153, 1384 B | Explicit group index (tie). | The explicit group index leaves substantial differences in group traversal and object size. |
| main | `func_8002C0C4` | 1744 | 279 / 7960, 1656 B | Signed face count (tie). | Changing face-count signedness ties stock. Face traversal and loop layout remain open. |
| main | `func_8002B644` | 1796 | 326 / 9390, 1728 B | Masked command byte 324 / 9128, 1728 B. | The explicit command-byte mask improves the score. Command dispatch remains 68 bytes short. |
| main | `func_8004B6AC` | 1820 | 165 / 5263, 1824 B | Counted cell traversal 166 / 5463, 1824 B. | The traversal count changes one more line and leaves size and traversal residue. |
| main | `Save_image_seal` | 1828 | 4 / 120, 1828 B | Composed seed halves 14 / 450, 1828 B. Explicit checksum initialization (tie). Initial sum index before final seed 166 / 1433, 1832 B. Initial sum index between seed halves 169 / 1413, 1832 B. Initial sum zero before final seed 5 / 720, 1828 B. Initialized first checksum 128 / 2087, 1828 B. Seed with defined byte copy 182 / 8179, 2004 B. Unsigned seed combine 21 / 140, 1828 B. | The unchanged body differs around the final random seed and initialization of the running sum. |
| main | `func_80038894` | 2616 | 170 / 1985, 2628 B | Guard held state (tie). | The camera consumer reads vec[3], which the original leaves unwritten. The defined fourth component remains necessary. |
| main | `func_8001BB4C` | 3236 | 209 / 3675, 3232 B | Explicit unsigned sentinel (tie). | The explicit unsigned sentinel ties stock. The larger actor dispatch still differs around its branch layout. |
| main | `func_8004BDC8` | 9532 | 1707 / 96888, 9064 B | Direct height rejection (tie). | Direct height rejection ties stock. The large collision walk needs smaller independently verified regions to isolate the remaining differences. |

## Bounded farm searches

Each job used eight cores and a 30-minute search limit. Exit 124 is the search time limit with results collected. Farm scores are for the permuter inputs. The linked table above uses the normal build.

| Function | Farm job / node | Exit / seconds | Last logged iteration | Farm base → best | Follow-up |
|---|---|---:|---:|---:|---|
| `func_80118270` | `m9eqsrtz` / newfarm | 0 / 5 | 81 | 45 → 0 | Normal linked MATCH. The body adds a write-only assignment and wraps two calls in a dummy loop. An ordinary block and a named enum both tie the linked baseline. |
| `func_80039E50` | `m9eqsfvg` / newfarm | 124 / 1801 | 43,008 | 605 → 200 | Best permuter body moves the height store and changes the target’s offset cast. Grouped the independent defaults before the tuning reads with typed camera members. Linked MATCH, 348 B. |
| `func_8003A264` | `m9eqv5oy` / big-box | 124 / 1801 | 193,717 | 235 → 160 | Best permuter body moves the height store before the distance. Grouped the independent defaults before the tuning reads with a defined vector copy. Linked MATCH, 336 B. |
| `Moji_start_slot_message` | `m9erm2gb` / big-box | 124 / 1800 | 186,868 | 85 → 30 | Best permuter body adds a redundant condition with the same stores on either arm. Retried a named slot pointer in the actual guard. |
| `Moji_cmd_EC_swap_answers` | `m9ermofj` / white-box | 124 / 1800 | 195,002 | 20 → 15 | Best permuter body keeps the refused word read across two halfwords and adds an empty loop. Byte calculation with a typed pad read gave 17 differing lines, score 730, 540 vs 548 B. |
| `Save_image_seal` | `m9eqsgik` / newfarm | 124 / 1801 | 15,988 | 180 → 180 | Retried independent checksum initialization around the last seed. The closest linked result remains stock. |

## Existing FUNCTIONAL bodies with a FAKEMATCH device

One clear row, 36 B. Main `func_80039B80` matches unchanged in the normal link with its parked
`one = 1` local (refused 2026-11-04). It is now FAKEMATCH(parked-const), with the registered
`main_func_80039B80` fixture kept. See `docs/hard/hard-m7-retry23e.md` and `docs/hard/hard-m7-retry19c.md`.

St0c `Stg_entry_setup` is 464 B and matches
unchanged in the normal link. It has the F354 pointer alongside the unused local `entry` (D5).
The F354 class covers the pointer only, and removing the local would change the FUNCTIONAL body.
The six D7 cast-screen rows remain ineligible. St06 `func_80108F6C` has the halfword-pair cast in
its historical match body. St05 `func_8011DE74` and st14 `func_8010ED0C`, `func_8010EE98`,
`func_8010EFF8` and `func_8010F268` have cast stores through record byte storage.
St13 `func_80107640` has an early address matching D7 R2 and the excluded word view over
the halfwords at +0x48. The st0e/st13/st14 820 B family (`func_8010A2A4`, `func_80105F14`,
`func_801023E4`) also matches unchanged and reads a halfword over the word at +0x30.
St0b `func_80104364` again matches unchanged at 160 B. It and st17 `func_8010B458` remain
FUNCTIONAL under the retry36a review because formlint asks for a token change even with
their D7 device marked. The other five st0b entries and two st17 entries from the retry23c
D7 shortlist are already marked. See `docs/hard/hard-m7-fakematch2.md`, `docs/hard/hard-m7-fakematch6.md`,
`docs/hard/hard-m7-retry23c.md`, `docs/hard/hard-m7-retry29a.md`, `docs/hard/hard-m7-retry34a.md` and
`docs/hard/hard-m7-retry36a.md`.

The historical ready records in retry34a are already FAKEMATCH (st0c `func_80103990`, st10
`func_80103010`, st11 `func_80101218`, st0a `func_801029CC`, st19 `func_80113548`).
The six in fakematch4 and the remaining three promotions in fakematch6 are also already
recorded in the current source with fixtures.

## Camera names

The naming sheet already proposes `Camera_start_player` and `Camera_reset_behind_player`.
The symbols retain their current names here. The renames reach 8 and 16 files respectively,
including shared configuration, and the second reaches a lane3 overlay. The typed bodies
update their comments to describe the fork-specific starting positions.
