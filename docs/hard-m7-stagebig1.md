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
| 820 B | st0e `func_8010A2A4` | st13 `func_80105F14`, st14 `func_801023E4` | 17 | 820/820 | 85 | devsweep2:258 (D7 pointer inlined: 29 lines, 808/820), farmhits23, stageasm39/47/49/53 | typed sub-record pointer (2+ field uses) may bring the pointer back honestly |
| 920 B | st09 `func_801174E0` | st0e `func_8010E424`, st11 `func_801090A8`, st14 `func_80112868` | 42 | 892/920 | 985 | famport2/3, farmhits24, stageasm13 (42 lines, 904 B), stageasm34/37 | none named |
| 948 B | st05 `func_80115430`, `func_801157E4` (twins in one unit) | — | 57 each | 940/948 | 1663 | families9/10 (case labels inside if bodies), stageasm33, stagefam2:37 (typed row pointer: 57 lines) | 11-01 goto retry loops; duplicated arms |
| 772 B | st03 `func_801125F8` | st05 `func_8012478C`, st0e `func_8010714C`, st14 `func_801115E0`, st1a `func_80120950` | 75 | 728/772 | 4176 | stageasm17:11 (frame 0x30 vs 0x58; pad[6] device form 42 lines), farmhits24, stageasm45/49/51 | no: 11-01 allows frame gaps only via a sibling-shared slot |
| 1216 B | st00 `func_80111810` | st09 `func_801179AC`, st0e `func_8010918C`, st13 `func_80105088`, st14 `func_801012CC`, st1a `func_80124158`, st1d `func_801109A4` | 129 | 1228/1216 | 4406 | families5:36, emulator.md, stageasm47 | none named |
| 764 B | st0a `func_80110D60` | st0b `func_80110540`, st17 `func_80111780`, st19 `func_8010ABC0` | 175 | 712/764 | 12246 | families2, stageasm12/34/37/44 | none named |
| 864 B | st0e `func_8010DF54` | st14 `func_801059A8`, st1a `func_80128F2C` | 176 | 888/864 | 12689 | stageasm34/37/39/47 | none named |
| 932 B | st09 `func_8011A09C` | st0e `func_8010D448`, st13 `func_80108B70`, st14 `func_80104B38`, st1a `func_80125E80` | 186 | 860/932 | 9143 | families5, farmhits23, ptrorder, stageasm45/49 | none named |
| 1328 B | st0a `func_801099DC` | st0c `func_8010695C`, st10 `func_80106680`, st11 `func_80105298` | 239 | 1172/1328 | 10841 | families4/5/7, famport3 | none named |
| 804 B | st0a `func_8010A02C` | st0c `func_80106FAC`, st10 `func_80106CD0`, st11 `func_801058E8` | 255 | 1248/804 | 16340 | families5/6/7, devsweep2:287 | none named |

Order of work: 836 B, 776 B, 820 B (within reach of a by-hand pass and one farm run each), then 920 B and 948 B if time allows.
The other seven are 75 lines or more off and out of reach for this round.

## New attempts (stagebig1-r1, lane3)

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
