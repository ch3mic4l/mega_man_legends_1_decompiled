# hard.md continued: m7-families3

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families3 (lane 3): families that did not convert

Figures are the plain `tools/diff.py` on the built tree, measured in place (temporary edit, `nice ninja -j16`, `tools/diff.py FUNC`,
then restored with `git checkout`). Nothing from these attempts is committed.

- **128 B x 3, st09 `func_8010E248` (with st14 `func_8010C39C`, st1a `func_8010E470`; st00 `func_8010E248`... and st10 stay ASM).** The state step
  of a handler pair: `func_8010E33C`, then when `(s8)f74 == 0` `f44 = 0x40`, `f46` = -0xE0 (`f09 == 6`) or -0xA0, `f4E = 0x20`, `state += 1`, then
  `func_8010E360`. families2 converted it with `do { arg0->f4E = 0x20; } while (0);` (the review, P2 3, forbids that scheduling device) and the
  three copies went back to ASM. The target keeps the `lbu` of `state` after the `sh` of `f4E` (`li v0,0x20; sh v0,0x4e; lbu v0,0xa; nop;
  addiu; sb`); every plain form lets cc1 hoist the load above the `li` (`lbu v0,0xa; li v1,0x20; sh; addiu; sb`: 7 differing lines, 124 vs 128 B,
  score 180): `arg0->state++`, `state += 1`, a `u8 st` temporary (`st = arg0->state; arg0->state = st + 1`) all gave that; routing the 0x20
  through `var_v0` gave 10 lines (score 195). Left as ASM.

## Addendum 2: the one-iteration `do { } while (0)` blocks of the families1 conversions go back to ASM

Orchestrator ruling: the same forbidden device as the 128 B family. Reverted (copies only): `7562a030` + `e7facf17` (116 B family: st18 `func_80101644`,
st1e `func_8010227C`, `func_80102A88`), `52b362bf` + `05f7d346` (88 B family: st0c `func_80108690`, `func_801086E8`, st11 `func_80106FCC`,
`func_80107024`), and st15's own `func_80100FF0` (the swarm's `67701b90`, source of the 116 B family) went back to `INCLUDE_ASM`.

- **116 B x 4, st15 `func_80100FF0`** (with st18 `func_80101644`, st1e `func_8010227C`, `func_80102A88`). `func_8002F9C4(rec, 0)`, then `f158 = 0x02000200`,
  the word at 0x15C = 0x42100200, `D_x = &tbl1`, `D_y = &tbl2`, `f08 += 1`. The target loads the 0x02000200 constant (`lui; ori`) ahead of the two
  address loads but stores it after the first of them (`sw 0x15C`, `lui/addiu D_x`, `sw v1,0x158`); the plain forms leave the `ori` in the `lbu` delay
  slot: 112 vs 116 B, 6 differing lines (score 230). Store orders 0x15C/f158/D_x (400), 0x15C/D_x/f158 (400), D_x/0x15C/f158 (730) and a local holding
  the constant (230) are no better.
- **88 B x 3, st0a `func_8010B710` / `func_8010B768`** (twins; copies in st0c, st11). The target copies `target` unextended into `a3` before sign-extending
  it in place (`move a3,a1; sll a1; sra a1`) and stores the raw copy; every plain form (`s32 d = target - cur;`, an `s32 t = target` local) extends into a
  fresh register: 84 vs 88 B, 8 differing lines (score 140). The st0a sources themselves are still the swarm's MATCHING with the one-pass loop
  (`67701b90`-era swarm wave); they are not family copies and are left for the orchestrator's ruling.

## Match-class families tried in families3 that stay ASM

Figures as above (plain `tools/diff.py`, measured in place, restored afterwards; the permuter is `tools/permute_farm.py`, 8 cores, the time in brackets).

- **424 B x 8, st05 `func_80123878`** (with st06 `func_8011FC94`, st08 `func_8010B0A0`, st0c `func_80109974`, st12 `func_80106F28`, st19 `func_8010B64C`, st1b
  `func_8010A380`; st03 skipped). m2c's goto form with `void func_80123A20(StgRec *)` declared ahead: 61 differing lines, 408 vs 424 B. Permuter (20 min)
  best 2005, nothing that is plain C. Left as ASM.
- **396 B x 3, st05 `func_80121314`** (st06 `func_8011CA58`, st08 `func_80109FBC`). A direction-dependent step of `f1C`/`f24` by `sign * cos << 13` /
  `sin << 13` (`sign` from bit 4 of the table byte at `fCC + fDA * 8 + 2`), `func_80030150` on the result and `f56` from the sub block. The best
  form (an `if`/`else if` chain on `dir`, `temp_a0 = sinv << 0xD`): 20 differing lines, 392 vs 396 B (score 665): the target keeps `sinv << 0xD` in one
  register and loads `f24` before `f1C` in the `dir == 0` arm. Permuter (12 min) best 395, and only with a `do { } while (0)` around the first five
  statements plus an `s8` copy of `sign`. Left as ASM.
- **340 B x 5, st09 `func_8010C4A4`** (st0e `func_80103CDC`, st13 `func_8010DEF4`, st14 `func_8010A5F8`, st1d `func_80109C28`). The same colour-fade shape as the
  236 B family of families2 followed by `fA7 == -1` and the 0xC4 block flags. Best form: 25 differing lines, 336 vs 340 B (score 524). The permuter's
  score-310 variant needs `do { } while (0)` around the `f03 != 2` arm and a statement-expression temporary; not accepted. Left as ASM.
- **316 B x 4, st0a `func_8010AC9C`** (st0c `func_80107C1C`, st10 `func_80107940`, st11 `func_80106558`). 3 differing lines (score 65) in the word stores over
  adjacent halfwords; the permuter (10 min) found nothing better than the start. Left as ASM.
- **308 B x 3, st05 `func_80121770`** (st06 `func_8011CEB4`, st08 `func_8010A418`). The terrain probe: a position copy in a `u16 sp[3]` on the stack, two
  `func_8004920C` calls half a step apart, `f54 += sign * 3 * (h2 - h1)`, then a damping step by `f4C`. Best form (a `short bits`, `3 * (...)`): 19
  differing lines, 292 vs 308 B (score 665): the target shares one `jal func_8004920C` after the arms (the `addiu a0,sp,0x10` sits in each arm) and
  sign-extends the new result before the old. A pointer local for the probe made it worse (29 lines). Permuter (15 min) best 535, with a `do { } while (0)`.
  Left as ASM.
- **304 B x 2, st00 `func_80108C18`** (st09 `func_801110E8`). The two-phase turn handler (`/ 12` of the angle to the player, absolute value into `f66`; then
  the counter at 0x4E4 counts down, flag at 0x4E0, `f56` turn by `Bearing_step_yaw`, sound 0xC8 on `fA4 & 1`). With `PL_WORK *pl` declared after the group pointer and
  `s32 turn = (s16)(... / 12)` the best form is 2 differing lines (score 20): the two halfword stores at 0x4E4 and 0x4E8 come out in the opposite order
  (the target stores 0x4E4 first). Storing 0x4E4 first sinks the 0x4E8 store into the `bgez` delay slot (300 vs 304 B, 3 lines); a `?:` for the absolute value,
  a `u16` store type and a constant local do not change that. Permuter (8 min): nothing better. Left as ASM.
- **300 B x 3, st09 `func_8010D5C0`** (st14 `func_8010B714`, st1a `func_8010D7E8`). The object initialiser (`f158..f15C` halfwords 0x200, `f15E = 0x4210`, `func_8002F9C4`, `func_80036478(rec + 0x348, 4, -0x60)`,
  `f78 = &D_x`, `fB0`/`f6E` from `D_80098844[f02][8] * 16`, the four zero words at 0x358/0x35C/0x368/0x36C, `f37C`/`f37E`, a word at 0x378 from `[0xB] | 0x01000000`). 11 differing
  lines (score 255): the four zero stores must land between the `fB2` store and the second `D_80098844` lookup's `sll`; cc1 puts them either ahead of the
  second lookup (12 lines) or after the `lui 0x100` (11 lines). Permuter (10 min) best 240 (a chained `a = b = 0`). Left as ASM.

## More families tried in families3 that stay ASM

- **456 B x 4, st0a `func_8010B548`** (st0c `func_801084C8`, st10 `func_801081EC`, st11 `func_80106E04`). The two-arm turn step (`f348 == f80`: compare the masked `f368` and `f328`, call
  the `func_8010B710`/`func_8010B768` pair; else copy the player's position, `func_80030D30`, call the `func_8010B7C0`/`func_8010B804` pair). The m2c form with the gotos
  removed, `pl = D_800B51B0` initialised at the declaration, `p = arg0 + 0x308` for the closing `p[0x40]` store and `s16 temp_a2`: 61 differing lines, 440 vs 456 B
  (score 1664). The target does not reload `a0` for the first call of each arm and keeps the masked halves in `s3`/`s1` apart from the argument registers; no
  honest form found. Farm permuter (15 min) best 885, with an extra `new_var = arg0` copy that is assigned in one arm only. Left as ASM.
- **448 B x 3, st0e `func_8010A5D8`** (two copies in other overlays). m2c's shape with `StgRec` fields: 28 differing lines (score 1020), the `f3A` load and add are scheduled one
  slot off and `temp_v1` takes `v1` where the target uses `a1`. Farm permuter (12 min) best 480, using an unset `StgRec *new_var` in the first arm (UB; not accepted). Left as ASM.
- **260 B x 4, st0a `func_8010B444`** (st0c `func_801083C4`, st10 `func_801080E8`, st11 `func_80106D00`). The effect spawn plus the 0x190 position copy: 6 differing lines (score 30), all
  one thing: the three `f180[2]` halfword loads for `f1C`/`f20`/`f24` use `a0` (the copy made for the call) where the target uses `s0`. All six orders of the three stores,
  a pointer local and `s32` locals do not change it; farm permuter (8 min) found nothing below 30. Left as ASM.
- **372 B x 2, st0b `func_80111E90`** (st0d `func_801042D0`). Its call of `Stg_rowtab_create` passes six words (`a0`, 2, and `fp + 0x14` as `a2`, `a3` and twice on the stack) to the
  three-parameter function the overlay defines; the matching call needs a declaration that disagrees with the defining file's (xdeclcheck), so it stays ASM.
- **312 B x 2, st00 `func_8010D9A8`** (`func_8010E6E0`, same unit). The same two-cursor sequence stepper as the FUNCTIONAL `func_8010C6B8` (a cursor of 0 is read through; matching stopped at 39 lines and permuter 1940
  there), so it is left for the FUNCTIONAL lane.
- **304 B x 2, st00 `func_80108C18`**, second pass: five more store spellings (halfword stores in the other order, unsigned types, the count loaded first, a combined clear, a byte pair) give 13, 3 (300 vs 304 B), 7 and 4 differing lines; none is better than the 2-line near-miss above.
