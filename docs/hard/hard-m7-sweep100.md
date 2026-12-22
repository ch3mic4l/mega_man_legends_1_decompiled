# m7-sweep100 (decomp lane, r1): hard log

Range base: `5cce16ae8`. List: 62 pure `INCLUDE_ASM` overlay functions whose `docs/hard*.md` rows name them without an attempt figure. Scores are `tools/diff.py` figures (lower is closer).
Nothing on the list is in `.team/m7-farmhits24-list.txt` or changed on the farmhits/lane3/lane4/lane6 branches.

## Matched (rows elsewhere disproved)

- `func_80110AF0` (st06): MATCHING (`87fa5666d`). The old row `docs/hard/hard-m7-sweep86.md:28` ("FUNCTIONAL only") is disproved: it takes the record, both callers pass it, same code.
- `func_80118708` (st06): MATCHING (`63af6aaf8`). The old "unset registers" claim was a decompiler artifact; the declaration is unprototyped because two callers pass an ignored second argument.
  r2 review finding P2-1 (the unprototyped `()` is called with 2 args at `src/ovl/st06/flyers_and_routes.c:419,431`, UB on PC): giving it the second parameter changes the code. `(StgRec *rec, u8 *unused)` with `0` added at the
  one-argument callers matches the callee but grows `func_801177D0` 1056 -> 1060 B and leaves `func_8011837C` 20 lines off (the ST06 payload outgrows its chunk, 0x2c004 B, and the pack fails); `(StgRec *rec, ...)` changes the
  prologue (220 vs 204 B, 4 lines, score 400). No device added; left unprototyped, for the orchestrator.

## Attempted, not matched

### func_80105578 (`src/ovl/st14/stage_objects.c`, 708 B)
Size matches (708 B); the second branch (`f0C`/`p[3]` growth and the `func_80031618` spawn), the `RotMatrixYXZ`/`ScaleMatrix` tail and the frame all match. 9 differing lines remain (score 235), all in
the first branch (`f03 != 0`): the original keeps `a = f0B & 0xff` in `v1` and fills the `beqz` delay slot with `sll a1,v1,2` (the `a << 2` term of the `f40` packet colour), then `sll a0,v1,0x12`, `sll v0,v1,0xa`,
`lui v1,0x200`, `or v0,v0,v1`, `or a0,a0,v0`, `lh v0,0x2c(s1)`, `or a0,a0,a1`; mine puts `a` in `a1` (or `a0`) and computes `a << 2` last. Tried: `a` as `u32` and `u8`; the OR chain in 10 operand orders
(constant first, constant last, `(a<<2)` first or last, explicitly parenthesised tree matching the target's shape: 12 lines, score 465); `rot.vz` stored before and after `rot.vy` (the order after `rot.vy` removed 2 lines);
`p[3] <= 0` branch first and `p[5] -= 0x32` before the `p[1]` update (together they took the function from 724 B / 67 lines to 708 B / 11 lines).
m7-nearmiss2 r1: a full reconstruction (`a` as `u8`, `StgPos` copy for the spawn) is 700 B, 21 lines, score 540. One farm permuter run (45 min, 8 cores, job r0c6flaq, 133k iterations) reached 410 at best, and only by a device:
an extra `r->f40 = 0x02000000;` store that the OR chain then reads back. No plain-C form scored lower. Stays assembly.

### Stg_actor_shadow_step (`src/ovl/st06/near_actors.c`, 644 B)
Best plain C: 7 lines, 640 vs 644 B (score 285). The original leaves a `nop` in the load-delay slot after `lhu v0,0xe(s1)` and sets `a0=s1+0xC`, `a1=0x28`, `a3=0x8000` after the `sh v0,0xe(s1)`; mine hoists them.
A typed `pos` view of the 8-byte position lost the frame size (636 B, 19 lines, score 653). Sibling `func_8010A9EC` (st05, `docs/hard/hard-m7-swfix15.md:31-37`) tried a P8 copy, an `s16` halfword, a `volatile u16 *`, `+= -0x28` and a
permuter run; the permuter reached 240 only through a store reorder (a device). Twin `func_801007CC` (st11 `text.c`).
m7-nearmiss2 r1: one farm permuter run (45 min, job r06gxled) from the 7-line form. Score 0 appeared only as `do { if (obj) { *((u16 *)(sub + 0xE)) -= 0x28; } else { *((u16 *)(sub + 0xE)) -= 0x28; } } while (0);`
(a duplicated block inside a `do/while(0)`), 240 only through the store reorder of the `-= 0x28`, and 280 with an empty `do { } while (0);`. All are devices, so none counts. Stays assembly.

## Skipped: a real attempt with figures already exists

| Functions | Size | Row | Figure |
|---|---|---|---|
| `func_80106FCC`, `func_80107024`, `func_801086E8` | 88 B | `hard-m7-families8` section 2 | 84 vs 88 B, 8 lines, score 140; MATCHING in m7-famport3 (see hard-m7-famport3.md) |
| `func_80105D28`, `func_8010E2D4`, `func_801292AC` | 248 B | `hard-m7-families2:28` | 256 vs 248 B, 42 lines, score 3228 |
| `func_801110E8` | 304 B | `hard-m7-families3:56` | 2 lines, score 20 |
| `func_8011CEB4`, `func_80121770` | 308 B | `hard-m7-families3:51`, `hard-m7-walkstops1:32-34` | 292 vs 308 B, 19 lines, score 665; farm permuter best 760 of 1570 |
| `func_8010C4A4`, `func_80103CDC`, `func_8010DEF4`, `func_8010A5F8`, `func_80109C28` | 340 B | `hard-m7-families3:46` | 25 lines |
| `func_80121314`, `func_8011CA58`, `func_80109FBC` | 396 B | `hard-m7-families3:41` | 20 lines |
| `func_80123878`, `func_8011FC94`, `func_8010B0A0`, `func_80109974`, `func_80106F28`, `func_8010B64C` (and the rest of the 424 B family) | 424 B | `hard-m7-families3:36-38` | 61 lines, permuter best 2005 |
| `func_8010B548`, `func_801084C8`, `func_801081EC`, `func_80106E04` | 456 B | `hard-m7-families3:68` | 61 lines |
| `func_8011C890` | | `hard-m7-sweep95:6` | 26 lines, score 930 |
| `func_8011C080` | 476 B | `hard-m7-sweep95:10` | 476 vs 480 B, score 525 |
| `func_80114060` | | `hard-m7-sweep96:7` | 55 lines |
| `func_8010601C` | | `hard-m7-sweep96:12` | 36 lines |
| `func_8011917C` | 540 B | `hard-m7-sweep96:17` | plain form differs in the outer loop (counter strength-reduced); farm permuter best 740, no match |
| `func_80120F50` (x3) | 508 B | `hard-m7-families10:71-73` | 38 lines, 496 vs 508 B, score 975; permuter best 400 |
| `func_80105F88`, `func_80108F00`, `func_8010925C` | 556 B | `hard-m7-families10:51` | 25 lines, 564 vs 556 B, score 934; permuter best 255 by throwaway temporaries (`hard-m7-families4:22` is only "not attempted beyond reading") |
| `func_8010F6C4`, `func_8011A59C` | 572 B | `hard-m7-families12:29` | 572 B, 34 lines, score 405 |
| `func_8010A148`, `func_8011CBE4`, `func_801214A0` | 720 B | `hard-m7-families9:42` | 119 lines, 700 vs 720 B, score 3060; permuter best 2295 |
| `func_8010714C`, `func_801115E0`, `func_80120950`, `func_8012478C` | 772 B | `hard-m7-families4:17`; m7-sweep100 r2 (see "r2 attempts" below) | plain C 75 lines, 716 vs 772 B, score 4176; with the dead `SVECTOR` the target stores: 59 lines, 740 vs 772 B, score 3582 |
| `func_80117D80`, `Stg_actor_shadow_step` | 532 B, 644 B | `hard-m7-farmhits6:29`, `:24`; m7-sweep100 r2 | `func_80117D80`: 45 lines, 528 vs 532 B, score 2225. `Stg_actor_shadow_step`: 7 lines, 640 vs 644 B, score 285; farm permuter (10 min, 8 cores) best 240 by a store reorder, none at 0 |
| `func_8011EEBC` | 760 B | `hard-ptrorder:838` | 20 lines, 740 vs 760 B (frame 0x40 vs 0x48) |
| `func_80121418`, `func_80116728`, `func_801188C0` | 760, 772, 784 B | `hard-m7-sweep97:6, 13, 25` | 2 lines / score 10; 5 lines / score 95; 36 lines / score 1885 |
| `func_8010CDB0` | 1,076 B | `hard-m7-ovlbig1:36` | 91 lines, score 1435 |
| `func_80106964` (st11; the st0a `func_8010B0A8` family, also `func_80108028`, `func_80107D4C`; same 179 instructions and prologue) | 716 B | `hard-m7-families7:33`, `hard-m7-families5:51` (both measured on `func_8010B0A8`) | 29 lines, 720 vs 716 B, score 1380; permuter best 565 (duplicated tail, devices) or 1045 |
| `func_80115430`, `func_801157E4` | 948 B | m7-sweep100 r2 (`hard-m7-families9:54`, `hard-m7-families10:78` only say "gotos") | 184 lines, 944 vs 948 B, score 9993 (frame 0x30 vs 0x28, the `-1` hoisted before the switch, case 0 order) |
| `func_80105298`, `func_80113E6C` | 1,328 B, 1,388 B | `hard-m7-sweep99:18-19`, `hard-m7-sweep98`, `hard-m7-ovlbig1`; m7-sweep100 r2 | `func_80105298` (x4 with st0a `func_801099DC`): 150 lines, 1,260 vs 1,328 B, score 6571. `func_80113E6C`: 142 lines, 1,356 vs 1,388 B, score 7495 (and its jump table lands at LM91 instead of LM95) |

## r2 attempts (rows that had no compiled figure)

Each was drafted from the m2c output (`tools/decompile.py`), 30 min or less, built with `tools/diff.py`, then restored (`git checkout`); none reached MATCH, so the functions stay `INCLUDE_ASM`. Scores are `tools/diff.py` figures.

- **772 B family** (`func_8010714C` in `src/ovl/st0e/ruins_actors.c`; copies st05 `func_8012478C`, st14 `func_801115E0`, st1a `func_80120950`): plain C is 75 lines off, 716 vs 772 B, score 4176. A dead `SVECTOR v` local, which the target
  stores to, brings it to 59 lines, 740 vs 772 B, score 3582, and is a device, so it does not count. The frame and the order of the two vector copies differ.
- **948 B pair** (`func_80115430`, `func_801157E4`, `src/ovl/st05/leashed_route_actors.c`): 184 lines, 944 vs 948 B, score 9993. The frame is 0x30 against the original's 0x28, the `-1` is hoisted before the `switch`, and case 0 is ordered differently.
- **`func_80117D80`** (532 B, `src/ovl/st00/ruin_objects.c`): 45 lines, 528 vs 532 B, score 2225.
- **`func_80105298`** (1,328 B, `src/ovl/st11/npcs_and_shooters.c`; x4 with st0a `func_801099DC`): 150 lines, 1,260 vs 1,328 B, score 6571.
- **`func_80113E6C`** (1,388 B, `src/ovl/st05/leashed_route_actors.c`): 142 lines, 1,356 vs 1,388 B, score 7495; the `switch` jump table `jtbl_801004B8` (9 entries) is built at LM91 where the original has it at LM95.
- **`Stg_actor_shadow_step`** (644 B, `src/ovl/st0a/woods_scenes_and_hopper.c`): 7 lines, 640 vs 644 B, score 285. One farm permuter run (job r2l5wqla, 10 min, 8 cores) reached 240 only by moving the `p->y -= 0x28` store after the next statement (a device; st06 `Stg_actor_shadow_step` shows the same reorder), 280 otherwise; none at 0.
