# m7-stagebig1: the biggest FUNCTIONAL stage families, 764 B to 1,328 B (lane3)

Range base: `b5adc16cc`. Figures are `tools/diff.py FUNC --unit UNIT/TEXT --nonmatching` on one copy (differing lines,
built/expected size, score) on the base tree after `make expected`. Rulings: the 2026-11-01/11-02 matching-form rulings in
`docs/lane-rules.md`. Members from `tools/families.py --json`.

## Step 0: census

Ranked by lines off.

| Family | Copy measured | Other copies | Lines | Size | Score | Earlier records | Ruling that may open a form |
|---|---|---|---|---|---|---|---|
| 836 B | st00 `func_8011085C` | st09 `func_80114A18` | 13 | 836/836 | 260 | families13:17 (5 → 13 lines after honest-form rework; prologue `addiu` order of the two `+0x14` pointers), stageasm13/19 | 11-02 duplicated if/else arms (the two `func_8002FEA4` calls); typed sub-record pointer for the `+0xBC` tail |
| 776 B | st00 `func_8010324C` | st09 `func_80104430`, st14 `func_80106E00`, st1a `func_80108318`, st1d `func_80106560` | 14 | 764/776 | 550 | families5:43 (`D_80098844` scalar in these units), farmhits7:40 (farm best 70) | 11-02 duplicated arms (the target repeats the `negu` abs tails per arm); the scalar-extern-for-array refusal (10-28) bars the scalar form |
| 820 B | st0e `func_8010A2A4` | st13 `func_80105F14`, st14 `func_801023E4` | 17 | 820/820 | 85 | devsweep2:258 (D7 pointer inlined: 29 lines, 808/820), farmhits23, stageasm39/47/49/53 | typed sub-record pointer (2+ field uses) may bring the pointer back honestly; the one-use `obj + 0x2C` pointer refused 11-02 |
| 920 B | st09 `func_801174E0` | st0e `func_8010E424`, st11 `func_801090A8`, st14 `func_80112868` | 42 | 892/920 | 985 | famport2/3, farmhits24, stageasm13 (42 lines, 904 B), stageasm34/37 | none named |
| 948 B | st05 `func_80115430`, `func_801157E4` (twins in one unit) | — | 57 each | 940/948 | 1663 | families9/10 (case labels inside if bodies), stageasm33, stagefam2:37 (typed row pointer: 57 lines) | 11-01 goto retry loops; duplicated arms |
| 772 B | st03 `func_801125F8` | st05 `func_8012478C`, st0e `func_8010714C`, st14 `func_801115E0`, st1a `func_80120950` | 75 | 728/772 | 4176 | stageasm17:11 (frame 0x30 vs 0x58; pad[6] device form 42 lines), farmhits24, stageasm45/49/51 | no: 11-01 allows frame gaps only via a sibling-shared slot |
| 1216 B | st00 `func_80111810` | st09 `func_801179AC`, st0e `func_8010918C`, st13 `func_80105088`, st14 `func_801012CC`, st1a `func_80124158`, st1d `func_801109A4` | 129 | 1228/1216 | 4406 | families5:36, emulator.md, stageasm47 | none named |
| 764 B | st0a `func_80110D60` | st0b `func_80110540`, st17 `func_80111780`, st19 `func_8010ABC0` | 175 | 712/764 | 12246 | families2, stageasm12/34/37/44 | none named |
| 864 B | st0e `func_8010DF54` | st14 `func_801059A8`, st1a `func_80128F2C` | 176 | 888/864 | 12689 | stageasm34/37/39/47 | none named |
| 932 B | st09 `func_8011A09C` | st0e `func_8010D448`, st13 `func_80108B70`, st14 `func_80104B38`, st1a `func_80125E80` | 186 | 860/932 | 9143 | families5, farmhits23, ptrorder, stageasm45/49 | none named |
| 1328 B | st0a `func_801099DC` | st0c `func_8010695C`, st10 `func_80106680`, st11 `func_80105298` | 239 | 1172/1328 | 10841 | families4/5/7, famport3; **stagebig2 r1: MATCH** (8e5e68651) | none named |
| 804 B | st0a `func_8010A02C` | st0c `func_80106FAC`, st10 `func_80106CD0`, st11 `func_801058E8` | 255 | 1248/804 | 16340 | families5/6/7, devsweep2:287; **stagebig2 r1: MATCH** (dabee1bae) | none named |

Order of work: 836 B, 776 B, 820 B (within reach of a by-hand pass and one farm run each), then 920 B and 948 B if time allows.
The other seven are 75 lines or more off and out of reach for this round.

## New attempts (stagebig1-r1, lane3)

### 836 B (st00 `func_8011085C`, st09 `func_80114A18`): no gain, FUNCTIONAL kept

The FUNCTIONAL body is kept (13 lines, 836/836, score 260). The difference is the order of the two prologue `addiu`
that build the `+0x14` pointers (`plpos`, `mypos`). By hand: `mypos = (StgFx *)&arg0->pos` in place of the byte view
gives the same 13 lines and score. Farm permuter `zvz2dugk` (30 min, 8 cores, white-box, 208,693 iterations): best
permuter score 70, no match. The score-70 outputs are the `D_801224CC` copy moved below `plpos =` (13 lines, 260 in
`tools/diff.py`: no gain), and three device forms, rejected: a `do { } while (0)` wrapper, and the `mypos =` assignment moved down with
`D_800B51CC` retyped `int[]` or `volatile u8[]`.

### 776 B (st00 `func_8010324C` and its four copies): MATCH

All five copies are MATCHING now (plain C, the functest kept: 324,636 checks, unchanged). Two changes made the
764 B FUNCTIONAL body match:
- the group at +0x328 is the typed `StgGrp328` (fields f00, f04, f06, f08, f14, f38, f48; used in every phase,
  case 0 included) in place of the raw `u8 *` with casts;
- each bounce is written as one expression per arm, `f44 = -(f44 < 0 ? -f44 : f44)` and `f44 = f44 < 0 ? -f44 : f44`
  (likewise f48), with no shared abs local. With a local cc1 cross-jumped the two arms' abs/negate tails into one,
  which cost the missing 12 bytes; the target repeats the `bgez`/`negu` tail in each arm. The abs-local sweep (s16
  or s32 locals, the negation first, the abs in a temporary) stayed between 594 and 1,765.
`D_80098844` stays an incomplete array read as `[0]` in st00 and a scalar `u32` in the four copies (families5:43),
as before. No farm run was needed.
r1fix: `func_80030150` indexes both its arguments `[0..2]`, so the five copies now pass the `fix.values` / `pos.values`
arrays of the new `StgMotionArr` view (`include/ovl/stgrec.h`: unions of `StgPos` / `StgPos32` with `s16` / `s32 [4]`,
as `Shl05Motion` in shl_05) in place of the `rec + 0x1C` / `rec + 0x14` casts. Same addresses, still MATCHING
(`make check` byte-identical), functest 324,636 checks.

### 920 B (st09 `func_801174E0`, st0e `func_8010E424`, st11 `func_801090A8`, st14 `func_80112868`): MATCH

All four copies are MATCHING now (plain C, the functest `st14_Stg_vram_strip_scroll` kept: it runs all four). Two changes
made the 892 B FUNCTIONAL body match:
- the scratchpad cursor word is read and written in place, `*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70))`, with no
  `u32 *` local; the target computes `0x1F800070` again after the first half (no common pointer across the two
  strip pairs);
- each packet is taken after the cursor moves, `cursor += sizeof(*move); move = PS1_P(DR_MOVE, cursor - sizeof(*move))`;
  the target loads the cursor into `v0` and copies it to the saved register. The read-then-advance forms (a `u32` or
  `s32` address local, assigned inline or not) stayed at 31 or 42 lines.
st0e and st14 took st09's indexed form (`D_xxx[row_index].x0` each time, as st11 already had) in place of a
`row` pointer, which was 152 bytes short (cc1 kept the row address in a register). No farm run was needed.

### 820 B (st0e `func_8010A2A4`, st13 `func_80105F14`, st14 `func_801023E4`): not reached, ruling question

The FUNCTIONAL body is kept. The target computes `obj + 0x2C` into `s2` in the prologue and reads it once
(`+6`, the halfword at `+0x32`) after a call. With that pointer the C matches (17 lines, all relocation form,
score 85); inlined it is 29 lines, 808/820 (devsweep2). `StgRec` has three separate words at `+0x2C`/`+0x30`/`+0x34`
(object addresses), so no sub-record type sits there honestly, and one field use is below the 2-field rule (10-26).
Ruling question in the report.
Ruling (user 2026-11-02): refused. A one-use pointer into a record kept across a call, with no honest sub-record
type, is the D7 device; all three copies stay FUNCTIONAL.

### 948 B (st05 `func_80115430`, `func_801157E4`, twins in one unit): closer FUNCTIONAL body

Both twins take one new FUNCTIONAL body (functest `st05_func_80115430` kept, 4,299 checks, both twins): 57 → 44 lines
(`func_80115430`, 944/948 B, score 948) and 57 → 46 lines (`func_801157E4`, score 958). Changes: no `next` row local
(the row is read again through `PS1_P(St05WalkRow, route->current)` after `current` moves, as the target reloads it)
and the heading read into a local before the `func_80031BEC` call. What is left is register allocation and the
order of the case 2 loads. Closer forms found, not adopted:
- 39 lines, score 218: a `no_link` local holding the "no link" constant across the case 2 test, plus an `old_dir`
  temporary carried across the `route->direction` store. The carry temp is refused (11-02 ruling).
- 43 lines, score 643: the `no_link` local alone. The named-const ruling (11-01) asks for a loop the constant is held
  across; this function has none there, so it needs a ruling. Question in the report.
Not within 8 lines, so no farm run.
r1fix (ruling 2026-11-02: the named const local is allowed without a loop, if declared `const`): measured again on
today's tree, where both twins' kept body is 46 lines, 944/948 B, score 958. `const s32 no_link = -1;` (case 0 compares
`!= no_link`) gives the same 46 lines and score: cc1 folds a `const` local with a constant initializer back to the
immediate. Only the plain `s32 no_link` reaches 43 lines, 948/948 B, score 643 (both twins), and it falls outside the
ruling as worded. Not adopted: both twins keep the 46-line body, FUNCTIONAL, functest 4,299 checks. Question in the report.

## Not reached (ranked, closest first)

Lines off on the base tree (census above); none had a by-hand pass this round.
1. 772 B (st03 `func_801125F8` + 4 copies): 75 lines, 728/772 (frame 0x30 vs 0x58, stageasm17:11).
   **stagebig2 r1:** 75 lines (unchanged, not committed). A dead `SVECTOR` filled from the `>> 16` values (the target
   stores them at sp+0x18) gives 56 lines, 752/772, score 2982, frame 0x38; question in the report. Adding a
   `PL_WORK *pl` at the top gives 51 lines, 764/772, but it is a D7 one-use pointer across a call (refused). Left: the s3
   prologue pointer (D7), and a 32 B frame gap at 0x20..0x3F that no sibling covers.
2. 1216 B (st00 `func_80111810` + 6 copies): 129 lines, 1228/1216.
   **stagebig2 r1:** 105 lines, 1216/1216, score 3746 in all seven copies (committed, functest 322 checks PASS):
   the entry address stays a `u32` (`w[1]` gets the stored KSEG0/KSEG1 form), `D_801224EC` is read in the ED test's
   comma, `s0 += 2` after the object call. A pointer walk (`ent++`, `w[1] = PS1_A(ent)`) reaches 82 lines but fails the
   functest's KSEG1 seed on PC (`PS1_A` gives KSEG0); question in the report. Tried with no gain: inlined or reordered
   `dx`/`dz`, s32 deltas, reversed compares, two induction variables, declaration order. Left: register allocation
   (s3/s4 swap, `o` in a1, cur/prev in v1/a0, the xor in the else-branch case delay slots). Permuter not eligible (>8 lines).
3. 764 B (st0a `func_80110D60` + 3 copies): 175 lines, 712/764.
   **stagebig2 r1:** 110 lines, 764/764, score 2340 in all four copies (committed, functests of `func_80110D60` 5121
   checks and of the sibling `func_80110AC4` 561 checks PASS): the table is `s16 D[][4]` (base, radius, angle, height;
   the per-access `lui/addu/lh` the asm shows, and the sibling's uses converted), `u8` row index, an `SVECTOR` on the
   stack for the three coordinates, the fade branch as two partial sums (`base * (h / 16)` then `+= delta * (h / 32)`),
   `blue` as its own variable (the asm's `move s7,s5`), and `green << 8 | 0x2E000000` ORed after `blue << 16`. Tried with
   no gain: angle first or last, declaration orders, s32 angle, s32/u32 index (153 lines), a flat `s16 D[]` (125), other
   OR orders. Left: frame 0x40 vs 0x48 (an 8 B gap at sp+0x18; the sibling only spills there, so it does not cover it),
   register allocation (obj s4 vs s3, row offset s0 vs s1, base kept in s1 vs a2), and `packet[2]` stored after the
   constants. Permuter not eligible (>8 lines).
4. 864 B (st0e `func_8010DF54` + 2 copies): 176 lines, 888/864.
   **stagebig2 r1:** st0e and st14 94 lines, 828/864, score 2736; st1a 92 lines, score 2726 (committed 85f740504;
   functest `st14_func_801059A8` 3481 checks PASS). Before: st0e 175, st14 127, st1a 134. Form: indexed `ents[i]`
   fields, two `SVECTOR` end points, the spawn byte `f2`/`b2` typed `s8` (the asm reads it with `lb`), st1a's table rows
   read through their own symbols in PS1 RAM (`D_80138D0A`/`D_80138D0C`, no memcpy helper). No honest MATCH: the
   target passes each SVECTOR's never-written `pad` as the upper half of the z word (`lhu 0x1E`/`0x26`). That needs a
   by-value `SVECTOR` callee (probe: 70 lines, 868/864; rejected: changes the 248 B family's signature) or an
   uninitialised read (rejected). Question in the report. Tried with no gain: five brightness forms (ternary, if/else,
   default-then-if, s16/s32 temp). Left: frame 0x58 vs 0x60, the scratchpad branch reusing the entry register where
   the target recomputes, the brightness branch shape, register allocation. Permuter not eligible (>8 lines).
5. 932 B (st09 `func_8011A09C` + 4 copies): 186 lines, 860/932.
   **stagebig2 r1:** st09, st0e, st14 151 lines, st13 152, st1a 149; 892/932, score 6557 (committed 2fb4e2e4d;
   functest `stg_spawn_pass` 1705 checks PASS). Before: 185/184/185/186. Form: the map search by index, the scratchpad
   map pointer read per tile, a row cursor walked from the entry's rows, f0C stored before f0D. A form with a pointer to
   the tile index (`STAGE_IDX`) set per tile and used once after the calls gave 142 (rejected: D7 one-use pointer across
   a call). No honest MATCH: the target keeps a dead 8-byte `lwl`/`lwr` copy of the tile's position at sp+0x10 (an unused
   frame local) and parks 1 in the rows slot at sp+0x50 before the search (a parked constant); it also reads
   D_800C1B61 as `lb 1(a3)` off the Game_stage base (no honest C form: a scalar extern read past its end).
   Questions in the report. Tried with no gain: the tile-index pointer hoisted to before the y loop (159) or the top of
   the y loop (149 with the device), a `u8` count (no change). Left: frame 0x78 vs 0x88, count kept in s8 where the
   target spills it to sp+0x40, the 0x8015C000 base computed in the loop where the target spills it once (sp+0x58),
   the slot order. Permuter not eligible (>8 lines).
6. 1328 B (st0a `func_801099DC` + 3 copies): 239 lines, 1172/1328.
   **stagebig2 r1: MATCH** in all four copies (committed 8e5e68651, naming 0cb894fbd; functest `st0a_func_801099DC`
   21145 checks PASS). What fixed it: the turn calls pass `(SVECTOR *)&actor->pos` and the player's `pos` straight to
   `func_80031BEC` (no helper), mode 1 sets `turn = 0` in an if/else, and `turn` / `side` are `s16` (the asm
   sign-extends each result). Permuter not needed.
7. 804 B (st0a `func_8010A02C` + 3 copies): 255 lines, 1248/804.
   **stagebig2 r1: MATCH** in all four copies (committed dabee1bae, lint fixes 944bbb804, naming b60a4d027; functest
   `st0a_Stg_turning_actor_fire_burst` 2305 checks PASS). What fixed it: no memcpy locals, the record fields go straight to the callees,
   and the +0x2E8 tail is typed as `StgBurstTail` (from the old st0c FUNCTIONAL). One NEEDED reread of `shot->pos`
   (cached in a local it is 39 differing lines). Permuter not needed.
