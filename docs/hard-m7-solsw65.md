# m7-solsw65 r1: bounded matching retries

0 promoted / 4 misses / 12 untried beyond measurement and history screening.
Base: `3c69430867bcdab6420bfcbf159948317a40d3cb`, branch `solsw65`.
Every production body, FUNCTIONAL guard, fixture, symbol, declaration and compiler
setting remains identical to the base. No permuter, farm test or local pc-test ran.
The two measure-first D1 exceptions in the brief are outside this pool.

## Measurements

All sixteen pool entries were measured with `tools/diff.py FUNC --unit UNIT
--nonmatching`. The configured pipeline is -O2/-G0 for every assigned overlay and
for main/game_8003B5B4 (its existing per-file override). `make expected` supplied
the missing expected objects. Sandboxed cc1 produced no assembly; MASPSX's missing
-G0 input error is not a score. The same configured tools succeeded outside the
sandbox. No compiler-setting workaround was introduced.

Scratch trials activate only the selected guarded body as ordinary C, leaving its
neighboring FUNCTIONAL bodies as assembly. They compile under /tmp with
`gprobe.compile_c` and compare through `diff.diff_function`, using the current
linked ELF and original symbol map. No candidate was written into src/.
Whole-unit NON_MATCHING and isolated counts below are separate measurements.

## Misses

- **st0b func_80117B14**, about 1 active minute. Prior: stageasm44/48/50/55,
  stagesingle2, retry7b and prior solsw4/18/35/41. Reuse the eventual return
  value for the consumed x/z comparison results, eliminating the separate hit
  local without adding coordinate snapshots or changing the comparison loads.
  Isolated control 7 lines / score 255, 316/316 B; reused result 23 / 735,
  308/316 B. The 11-02 consumed-local-reuse rule permits the form, but it
  regresses. Original FUNCTIONAL body retained.
- **st1a func_80122DEC**, about 1 active minute. Prior: stageasm42 r1/r2,
  stageasm52, swfixst1b and prior solsw28/49. Four completed quotient values
  supplied to the real void callee and an immutable step snapshot both remain
  8 / 40, 436/436 B, equal to the isolated control. These are diagnostic
  confirmations within the earlier component-local/width search, not a newly
  opened ruling or improvement. No return-type change, empty block or product
  scheduling device was attempted. No successful form exists to port to FA0.
- **st1a func_80121968**, about 1 active minute. Prior: swfixst1b,
  stageasm42/52 and prior solsw28/49. A local pointer to a real full MATRIX/word
  union at +0x8C supplies the five initialization words and both typed library
  passes. It remains 45 / 2325, 680/684 B, equal to the isolated control.
  The multi-access subrecord rule is the relevant opening; the compiler still
  forms +0x8C directly while the original forms +0x88 then adds four.
  No fabricated prefix view or early one-use pointer was added to force that.
- **st1a func_80121C14**, about 1 active minute. Same prior matrix investigation
  and same real matrix-pointer trial: 47 / 2306, 704/704 B, equal to the isolated
  control. Position/clamp scheduling and the original larger frame remain.
  No frame local, dead low-halfword store or unsupported sibling proof was used.

No source-form result is an exact match; no fixture retirement or naming commit
is due. The existing FUNCTIONAL implementations and tests remain untouched.

## Complete whole-unit NON_MATCHING census

Untried means measured and history-screened without a new candidate compilation.
The per-function unchanged source revision is the full base SHA above. Screening
was under one active minute each, excluding shared setup/history and measurement.

| Function | Lines / score; C/target B | Result / prior boundary |
| --- | --- | --- |
| st00 func_80110070 | MATCH; 244/244 | Untried: position self-stores remain D2; stagefam4, stagerule1, prior solsw4/36. |
| st06 func_8010C0F4 | 2 / 10; 280/280 | Untried: overlapping word/halfword stores remain a width device; stagefam6/stagerule1, prior solsw38/44. |
| st06 Stg_hopper_chase_player | 3 / 15; 388/388 | Untried: one masked halfword is one field; D7 and explicit solsw34 refusal; stagefam3, prior solsw38. |
| st0b func_80117B14 | 7 / 255; 316/316 | Miss above. |
| st1a func_80122DEC | 8 / 40; 436/436 | Miss/diagnostic controls above. |
| st1a func_80122FA0 | 8 / 40; 436/436 | Untried: unchanged fade twin; stageasm42 r2, prior solsw28/49; no form to port. |
| st1a func_80122268 | 13 / 205; 480/480 | Untried: single-sibling ruling explicitly refuses union coverage of sp+0x10..0x37; singlerule1, prior solsw28/49. |
| main Stage_choice_setup | 13 / 710; 764/764 | Untried: scalar-byte extern contradicts canonical array storage; retry10a/mainrule1, prior solsw2/41. Compatible bounded-array trial already logged. |
| st1e Stg_reset_linked_records | 23 / 512; 204/220 | Untried: write-only vector is D5, not cured by mask ruling; retry10b, prior solsw26/44. |
| st06 Stg_wander_pick | 38 / 714; 540/552 | Untried: wait-table address across calls is explicitly refused; retry7c/stagerule1, prior solsw38. Loads-only rule does not apply. |
| st00 func_8010C6B8 | 40 / 3943; 356/360 | Untried: earlier closest path also needs volatile cursor; typed cursor/width trials exhausted; stagefam6/swfix14/stagerule1, prior solsw36. |
| st1a func_80121968 | 52 / 2370; 680/684 | Miss above. |
| st1a func_80121C14 | 56 / 2356; 704/704 | Miss above. |
| st05 func_8012B788 | 60 / 1810; 368/372 | Untried: shared hit gate already retained; earlier counter/control-flow/second-view trials exhausted; stagesingle1 r6/retry4a/farmhits24, prior solsw32/44. |
| st1a func_80120950 | 75 / 4176; 728/772 | Untried: 44-byte frame deficit with no complete related-sibling proof; stagefam5/stagebig1, prior solsw28/49. |
| st0b func_80117F30 | 100 / 3053; 1204/1228 | Untried: strip/OT allocation; prior solsw35/41 already tried packet reuse and independent store grouping; old copy/call-order devices remain refused. |

## Families

Fresh `tools/families.py --json` gives the following exact groups. Other copies
are outside this pool and untouched. No successful form was available to port.

| B | Pool members | Other members |
| ---: | --- | --- |
| 244 | st00 func_80110070 | st05 func_80122764; st06 func_8011DEA8; st09 func_80113878; st0a func_80112638; st0b func_80111558; st13 func_80102C7C; st14 func_801107AC; shl_05 func_800D935C |
| 280 | st06 func_8010C0F4 | st06 func_8010DD70; st06 func_8010E234; st06 func_80112F34 |
| 360 | st00 func_8010C6B8 | st02 func_80102ADC |
| 388 | st06 Stg_hopper_chase_player | st05 Stg_hopper_chase_player; st0a Stg_hopper_chase_player; st0c Stg_hopper_chase_player; st10 Stg_hopper_chase_player; st11 Stg_hopper_chase_player |
| 436 | st1a func_80122DEC; st1a func_80122FA0 | none |
| 552 | st06 Stg_wander_pick | st03 Stg_wander_pick; st04 Stg_wander_pick; st05 Stg_wander_pick; st08 Stg_wander_pick; st12 Stg_wander_pick |
| 772 | st1a func_80120950 | st03 func_801125F8; st05 func_8012478C; st0e func_8010714C; st14 func_801115E0 |

Questions: none. No uncertain form is proposed for MATCHING. Final checks and
exact tested revision are in `.team/m7-solsw65-report.md`.
