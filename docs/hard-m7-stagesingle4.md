# m7-stagesingle4 r1: single-copy stage FUNCTIONALs (st09/st0e/st13/st14/st1a/st1d)

Range base: `7cfc12d23` (merge of master `00e4d09f4`). No compiler flags or cuts changed.

## Census (step 0)

Every FUNCTIONAL of the six overlays that belongs to no family of 2+ copies (`tools/families.py --json`):
52 functions (st09 2, st0e 4, st13 3, st14 2, st1a 31, st1d 10). Lines off are from
`tools/diff.py FUNC --nonmatching --unit <unit>` at the base, measured on the current
`#ifdef NON_MATCHING` body, which may hold a device: a 0 means that body matches only with
its device. Sorted by lines off, then by size. "Earlier rounds" are the `docs/hard*.md`
records; "in" means a new angle is left, "far" means it is in but beyond this round's reach.

| overlay | function | bytes | lines off | earlier rounds | permuter run | in / excluded |
|---|---|---|---|---|---|---|
| st1a | `func_801146D8` | 932 | 0 | devsweep2:439, repromote2 | n | **MATCHING** (r1): the raw `u8 *scene` local became a typed `SceneRec *` (include/scene.h) used for 11 field reads across the calls (the 2026-10-26 typed-pointer ruling); the plain form (`D_800C4C48` at each use) is 64 lines off, 952 vs 932 B |
| st1a | `func_80119320` | 1012 | 0 | devsweep1:60, swfix26, sweep98 | y (func_80105118's run) | **MATCHING** (r1): the fill loop is a `static inline` helper `Foe_set_tint(rec, c)` shared with func_80119714; the parameter is set before the counter as the original has it |
| st1a | `func_8011BC80` | 136 | 1 | devsweep2:49, repromote3, farmhits25 | y (found only the parked `one`) | **MATCHING** (r1): the stores in rising field-offset order (`f00` first, as the sibling spawners write it) match with the plain constant 1; the old store order is 9 lines |
| st1a | `func_8012AD08` | 344 | 1 | devsweep2:444/679 | n | **r2: MATCHING** by the user ruling of 2026-11-01 (store order alone is never a device; reverses farmhits20): the r1 `(u8)` cast body, unchanged |
| st1a | `func_80117B0C` | 76 | 2 | stageasm1, farmhits12, stageasm42 | y (121k iterations, nothing) | excluded: the target reads `f08` through a0 after `move a0,s0`, an ABI/extra-argument shape (stageasm42); dead end |
| st1a | `func_8010693C` | 144 | 2 | devsweep2 (D4) | n | FUNCTIONAL (r1 MATCHING withdrawn by the r1 review): the helper `Stg_flags_clear(flags, ~2)` matched only because it moves the mask into a register, the D4 device in another form; the PC body uses the direct `&= ~2` clears (10 lines, 140 vs 144 B); Q3 is with the user |
| st1a | `func_80105DD8` | 152 | 2 | devsweep2 (D4) | y (score 0 only with `new_var`/`2 ^ 0` devices) | FUNCTIONAL (r1 MATCHING withdrawn by the r1 review, as `func_8010693C`): direct `&= ~2` clears in the PC body (13 lines, 148 vs 152 B); Q3 is with the user |
| st1a | `func_80119714` | 996 | 2 | devsweep1:61, stageasm42 | y (func_80105118's run) | **MATCHING** (r1): same helper as func_80119320 |
| st1a | `func_8012ABE0` | 296 | 3 | farmhits25 | y (2260, no output) | **MATCHING** (r1): the f18 word built by the signed weighted sum `Stg_rgb_code_sum(r, g, b, code)` (r + g * 0x100 + b * 0x10000 + code * 0x1000000; r1 name `Stg_rgb_code_word`, renamed by the r1 review: a negative shade borrows upward, -1 gives 0x2DFEFEFF) with r = g = b = the signed f0D and code 0x2E (as st02 `func_80104184`); `* 0x10101` stays 2 lines (score 25), `\|` in place of `+` 3 lines |
| st1a | `func_8011BA74` | 524 | 0 | swfixst1b | y (farm: parked-constant form, rejected) | **r2: MATCH** (user ruling Q5, 2026-11-01: `table[i] * 0x100 >> 16` is an honest amplitude scale, as in the MATCHING sibling `func_80119B18`) |
| st14 | `func_8010CDB0` | 1076 | 4 | ovlbig1, stageasm45, claims:346 | y (ontvz0xx, 1435) | r1: 4 lines, the product lands in t1 instead of v0 at the merge (the `mflo` placement at two sites); no honest form moved it. Stays FUNCTIONAL. r2: no permuter run, one is on record (stageasm45). singlerule1 r1: fresh 4 (20), 1076 B; product read/operand orders and consumed-local reuse best 4 (20), other direction/sum forms 8-68 lines. Existing body and prior farm search retained. |
| st1a | `func_801022DC` | 348 | 7 | stageasm42 | n | r1: `extern u8 D_8012F710[][7]` with `[row][rand() & 7]` matches exactly, but the column reaches 7 past the inner `[7]` (UB, the bounds sanitizer traps); row-pointer forms are 3 lines (score 20, a0/v1 swapped); the current 7-line body kept. Stays FUNCTIONAL, ruling question in the report. singlerule1 r1: **MATCHING**, fresh 7 (395), 344 B to MATCH, 348 B. The table pointer is initialized once after rand, the row pointer follows it, neither table pointer crosses a call; flat byte-array bounds are preserved. u8 *const stays 6 (130), 348 B, commented. Required 30-minute farm search zzwm0zw7/j545 completed (6 cores, 197,772 iterations): best 175 only by volatile char table retyping, rejected; hand MATCH retained. |
| st14 | `func_80105578` | 708 | 7 | stageasm45, stageasm55, sweep100:16 | y (r0c6flaq, 133k; improved only with a device) | excluded: the permuter's only gain is a device; recorded dead end (stageasm55) |
| st1a | `func_8011C260` | 868 | 7 | devsweep2:440, farmhits25:62 | y (junk devices) | excluded: register-steering and store-order devices; permuter output only devices |
| st13 | `func_80107D40` | 96 | 9 | farmhits1/5/7 | y (hit reads an unset local) | excluded: the only hit is UB (unset local); the honest form is 9 lines; dead end |
| st1d | `func_8010D27C` | 424 | 9 | stageasm42:92 | n | r1: with the D7 `sub = rec + 0x348` the 9 lines are relocation display only (code identical); the plain `rec + 0x350` store is 27 lines, 408 vs 424 B; the sub-record has one use after its definition (the 0x368 argument is formed from s0 before s1 is set), so the typed-pointer exemption does not apply. Stays FUNCTIONAL r3: D7 row checked again: stays FUNCTIONAL (one use of the sub-record after the call, so the typed-pointer ruling does not cover it). |
| st1a | `func_801254E8` | 228 | 12 | smallasm1:38, several | y | excluded: constants held in a1/a0 and the store order are devices (parked constants); dead end |
| st1d | `func_8010253C` | 216 | 13 | stageasm7 | n | excluded: D7 held pointer; 13 lines inlined, recorded |
| st1d | `func_80102864` | 400 | 13 | stageasm23, sw29 | y (305 after 62k) | excluded: statement-order device; permuter run |
| st1a | `func_80122268` | 480 | 13 | sw29 (D5 pad) | n | r1 (looked only): the code is identical, only the frame differs (0x40 vs 0x18: 40 B of unused locals, the `pad[10]` of sw29); no honest source for the slots found. Stays FUNCTIONAL. singlerule1 r1: fresh 13 (205), 480 B. Original same-table siblings cover sp+0x10..0x27 (80122448) and sp+0x18..0x37 (801226E4), only their union covers the whole 40-byte gap. Stopped for union-of-siblings ruling; no pad added. |
| st1d | `func_80101DFC` | 268 | 14 | stageasm7 | n | excluded: D7 single-use held pointer (recorded cause) |
| st13 | `func_80102280` | 628 | 15 | stageasm49 | n | excluded: store-order device; stageasm49 retained 15 |
| st1a | `func_8012C1C0` | 104 | 17 | stageasm42 | n | in: many forms tried, 17 unchanged; far. r2: the committed body already measures 15 lines (104 B, score 395), the 17 was stale; the mirrored comparison gives the same 15 (register choices only). Stays FUNCTIONAL r3: 45 min, about 25 more forms (operand order, temporaries, the compare as a local, if/else vs ternary): none below 15 lines (score 395). Stays FUNCTIONAL. r4: farm permuter 30 min (yugfa766, 142,770 iterations, base 395): best 150 only with one reused `unsigned int` temp for both axes (a steering-local device); the 230/240 outputs hold `rect->b[1]` in an `s8` local (device). A named cell local per axis gives 395 (the byte load still lands before the `lhu`). Recorded, not committed. singlerule1 r1: fresh 17 (405), 104 B; consumed cell-local reuse gives 18 (150), 104 B, masked variants 20 (355), 112 B. More differing lines, not retained; no repeat farm search. |
| st0e | `func_80102104` | 208 | 0 | farmhits6:28, smallasm1:25, stageasm8/22/39 | n | **r2: MATCH** (user ruling Q2, 2026-11-01: the one-argument call through an unprototyped declaration is honest, `func_801021D4` never reads a1/a2); the last line was the `f08`/`f15E` source order |
| st09 | `func_80105870` | 356 | 17 | stageasm49 | n | **r2: MATCH** (store order of the tail block, and the +0x35C/+0x360 words as fields of a typed view (r3 review fix: `StgWords35C` in `include/ovl/stgrec.h`, reached from the record at +0x35C (`(u8 *)actor + 0x35C`, PS1-layout: a cast of `&actor->f35C` reads past that s16, extentlint 3d); raw word stores 6 lines): gcc 2 lets the `D_80098844` load pass an in-struct store but not a raw word store) |
| st1d | `func_8010CF78` | 268 | 18 | stageasm23, sw29 | n | r2: the plain form (one `link` local, no record alias: the `u8 *` parameter the table calls it with, cast at each use; an `StgRec *rec` alias local costs the 9 lines back) is committed, 18 → 9 lines, 260 vs 268 B: the target spills both call results to write-only frame slots sp+0x10/0x14, which only a memory-resident local (the `objs[2]` array, 1 line, a device per sw29) gives. Stays FUNCTIONAL r3: inline-helper and memory-local forms tried (45 min): the write-only spills need an addressable local, none honest; 9 lines kept. Farm permuter (yql35tny, 30 min, 8 cores, 293,635 iterations): base score 200, best 5, but every result below 200 stores the call results into a write-only `[2]` frame array (the sw29 device); none taken, 9 lines kept. |
| st0e | `func_80104F10` | 400 | 20 | several rounds | n | r2: the C matches, but only with the early raw `tail` pointer (a D7 device, devicelint), so it **stays FUNCTIONAL** with that C under `#ifdef`; taking `tail` after the call or dropping it costs 25 lines (384 B). The motion block is saved as three whole-struct copies through the `StgMove` view, `pos2 = pos; fix2 = fix; rot2 = rot`: gcc 2 schedules the unaligned word copies of a struct assignment the target's way, while the field-wise and `Bytes8` copies of the earlier rounds left the f80 test 20 lines off **r3: MATCH** (D7 ruling: the chase record typed as `StgChase348`, used for the call argument and the result store, two field uses; 9cf3ecaea). |
| st1a | `func_80103CB8` | 532 | 21 | smallasm2 | n | excluded: needs the source address translated before the allocator call and held (5 lines with that device, 21 plain) |
| st1a | `func_80125628` | 536 | 21 | smallasm2 | n | excluded: identical arms kept apart (device) |
| st1a | `func_80121ED4` | 300 | 22 | smallasm2:12, stageasm1/24/42, swfixst1a | n | excluded: needs the held base `s1 = arg0 + 0x88` (D7); typed sub-record gives identical output |
| st1a | `func_80129BD8` | 336 | 22 | farmhits24, stageasm1/24/42 | y (farmhits24) | in: 22 lines; far. r2: the target reads `f0F` twice (two `lb`, the 4 B over the one-local body's 332 B), but every two-read form is 340 B and 21-28 lines (best 22, score 1360, vs the committed 22, score 1355); the `f0B` load after `sb f22` comes from `v0` reuse after allocation (sched2), no source order moved it. Stays FUNCTIONAL **r3: MATCH**: `f0F` read once per texture byte (the two `lb`), both table reads before the shade, the shade packed by shifts (`0x2E000000 | c << 16 | c << 8 | c`, `c = f0B << 3`); 6680f5aca. |
| st13 | `func_8010D928` | 208 | 23 | smallasm1:58, stageasm18/32/49, sweep90 | n | excluded: the symbol split cuts the function (shared tail entered from func_80106A9C); splat fix first |
| st1a | `func_8010441C` | 532 | 27 | smallasm2, sw29, swfixst1b | y (vay5xhed) | excluded: D4 `mask = ~2` parked; farm run done |
| st1a | `func_80122A24` | 420 | 30 | farmhits14, stageasm1/24/42, sw29 | n | excluded: D5 frame pad `pad[4]` (16 lines without it) |
| st0e | `func_8010E8A0` | 372 | 33 | smallasm2:34 | n | in: 33 lines; far **r3: MATCH** with the data-count shifts `PS1_SRAV(D_800C1C84, f0C) & 1` (new macro, ruling asked; `include/ps1ops.h`, 9122db8c1) and `s8 slot = 0` as its only init (sll 24/sra 24 pair); the masked `& 31` form is 376 B, so a rejected macro sends it back to FUNCTIONAL; 5c3e06289. |
| st0e | `func_801081AC` | 300 | 34 | farmhits24, stageasm8/22/39/41/47 | y (farmhits24) | excluded: recorded single-use +0xCC view and toggle scheduling (stageasm47) |
| st1a | `func_801066A0` | 668 | 36 | dwaudit, stageasm42, swfixst1b | y (dwaudit, best 170) | excluded: empty do/while around the stores (dwaudit) |
| st1a | `func_8011C080` | 480 | 37 | smallasm2, stageasm24/42/52 | y (several farm searches) | in: 48 lines; far. r3: the committed body measures 27 lines (score 260; the census 48 was stale). About 15 forms in 45 min (operand order, temporaries, branch shapes): the last differences are an ECC load scheduled after the compare and a t1/t2 swap; no gain. Stays FUNCTIONAL. r4: farm permuter 30 min (yuhq94k6, 103,095 iterations, base 240): best 120 and 140 both hoist `D_80132EC4` into a temp before the loop (hoisted-load device); not a match either. Recorded, not committed. |
| st1a | `func_80129714` | 252 | 44 | smallasm1, stageasm1/24/42, sweep90, swfixst1a | n | excluded: six packet constants parked in s1..s6 and a punned read (device, UB) |
| st1d | `func_8010B77C` | 340 | 44 | smallasm2:13, stageasm7, sw29 | n | excluded: D7 early-address `s2 = arg0 + 0x308` (15 lines inlined) |
| st1a | `func_8011CB80` | 716 | 45 | farmhits17, stageasm42/52 | y (farmhits17) | in: 45 lines; far. **r3: MATCH**: goto retry loops for modes 1 and 2 (as do/while, for or while gcc 2.7.2 hoists the state constants into s3/s4: 40 lines, 724 vs 716 B; a goto loop is not a loop to loop.c) and the record stores written in each mode-0 arm (the shared tail form keeps the `fB0` load before them); goto ruling asked; 3c7ab5919. |
| st1a | `func_80103ECC` | 876 | 46 | dwaudit, ovlbig1/3 | y (dwaudit, best 110) | excluded: the fog/colour stores match only with a device (dwaudit) |
| st1d | `func_80102B54` | 520 | 47 | smallasm2, stageasm7/23/42, sw29 | n | excluded: statement-order device (`next = state + 1` before the flag clear; 12 lines without) |
| st1a | `func_80121968` | 684 | 51 | farmhits17, stageasm42/52 | n | in: 51 lines; far |
| st1a | `func_80121C14` | 704 | 56 | farmhits17, stageasm42/52 | y (farmhits17) | in: 56 lines; far |
| st1a | `func_80129EC4` | 536 | 62 | smallasm2, stageasm42, swfixst1b, ptrorder | n | excluded: skipped-device group (smallasm2) |
| st1a | `func_801226E4` | 832 | 91 | ovlbig1/3, stageasm42, sw29 | n | excluded: position-update tail statement order (sw29) |
| st1a | `func_8011BDD8` | 680 | 112 | farmhits17, stageasm42/52 | n | in: 112 lines; far |
| st1d | `func_80100920` | 1304 | 117 | stageasm7/23/36/42 | n | excluded: unused frame locals (device, swarm31) |
| st1d | `func_80111D78` | 1248 | 142 | stageasm42/52, sweep74/99 | n | in: 142 lines; far |
| st09 | `func_801196C0` | 924 | 181 | farmhits23, ovlbig1, stageasm33/49/53 | n | in: 181 lines; far |
| st1d | `func_801113A4` | 936 | 182 | ovlbig1, stageasm42/52, sweep67/72 | n | in: 182 lines; far (spawner relatives non-identical) |

## Round result (r1)

Seven functions MATCHING at r1, five after the r1 review: `func_801146D8`, `func_80119320`, `func_80119714`, `func_8011BC80`,
`func_8012ABE0`. (`func_8010693C` and `func_80105DD8` went back to FUNCTIONAL: their `Stg_flags_clear(flags, ~2)` helper is the
D4 register-mask device in another form, review m7-stagesingle4 r1.) One device-free FUNCTIONAL body (`func_8012AD08`,
byte-identical but for the farmhits20 store order, no steering locals). Retried without a match: `func_8011BA74`, `func_8010CDB0`,
`func_801022DC`, `func_8010D27C`, `func_80122268` (looked only). Every row still marked "in"
without an r1 note was not reached. No permuter run in this round. No flags or cuts changed.

## Round result (r2)

Four more functions MATCHING at r2: by the user rulings of 2026-11-01 `func_8012AD08` (Q1), `func_80102104` (Q2) and
`func_8011BA74` (Q5); by a new form `func_80105870` (typed tail-word view, tail store order). `func_80104F10` matches with
whole-struct copies of the motion block but needs an early raw `tail` pointer (D7 device), so it stays FUNCTIONAL with that C
(25 lines without the device, 20 before r2). `func_8010CF78` got a closer device-free body (18 → 9 lines). Retried without a match:
`func_80129BD8` (22, unchanged), `func_8012C1C0` (15; the census 17 was stale). `func_80105118` is skipped: it exists only in
st0b, not st1a (r3: moved to lane1). No permuter run (`func_8010CDB0` has one on record, stageasm45). No flags or cuts changed.

## Round result (r3)

Four more functions MATCHING at r3: `func_80104F10` (D7 typed-pointer ruling: `StgChase348` with two field uses), `func_80129BD8`
(`f0F` read per texture byte, shade packed by shifts), st0e `func_8010E8A0` (data-count shifts as the new `PS1_SRAV` macro and
`s8 slot = 0` as its only init; both asked as rulings) and `func_8011CB80` (goto retry loops; ruling asked). `func_8010D27C`
stays FUNCTIONAL (one sub-record use after the call). Retried without a gain: `func_8010CF78` (9 lines; farm permuter run),
`func_8012C1C0` (15), `func_8011C080` (27; the census 48 was stale). `func_80105118` moved to lane1. No flags or cuts changed.

## Round result (r4)

No function changed tier at r4. Step 1: one 30 min farm permuter run each from the committed bodies. `func_8012C1C0` best 150
(base 395) and `func_8011C080` best 120 (base 240), both only with a steering temp (a reused temp across axes; a hoisted
`D_80132EC4` table address), so neither was committed and both stay FUNCTIONAL. Step 2 found nothing: st1a and st1d have no
ASM left; every st09/st0e ASM function is a family member (FUNCTIONAL copies in st13/st14), st13 `func_8010D9F8` is the standing
shared-tail exclusion and the st14 pair is never-touch. One r3 review fix (`PS1_SRAV` identity coverage). No flags or cuts changed.
