# m7-solsw40 r1: FUNCTIONAL-to-MATCHING retries

Base: `6b31b34032b59a3e7bab76ccc7247f6f6418111e`; branch `solsw40`.
Result: **0 promoted / 4 fresh misses / 13 untried**. All 17 pool functions
were freshly scored and screened against earlier reports and hard logs.
No production source, compiler setting, fixture, symbol or claims row changed.
No permuter, farm test or local PC test ran. Conversion work ended at 00:17 PST
on 2026-11-04, before the 03:30 cutoff; the identified new ruling paths were exhausted.

## Measurements

The inventory uses `tools/diff.py FUNC --unit UNIT --nonmatching`, with the
configured compiler: `game_80017618.c` and overlays at -G0, `game_8001DD88.c`
at -G32. Missing expected objects were generated with `make expected`.
The sandbox blocked the legacy compiler pipeline; successful measurements
used the authorized outside-sandbox execution path. Failed setup runs are not scores.

Fresh probes compile only the selected FUNCTIONAL block as plain C in a
scratch translation unit, leaving surrounding FUNCTIONAL bodies as assembly.
They use `configure.cc_stages` via `gprobe.compile_c`, the original source's
compiler settings, and `diff.diff_function` with the current linked addresses.
These plain figures remove surrounding NON_MATCHING section-offset drift;
that difference is not a source-form improvement. Mixer probes also make the
existing `extern u8 D_80098788` declaration visible outside its earlier guard.
The first mixer scratch run lacked that declaration and produced no score.

## Fresh misses

### func_8001A6DC (about 3 minutes)

Prior: `hard-m7-swfix21.md`, `hard-m7-mainleast1.md`, `hard-m7-mainold1.md`,
`hard-m7-mainretry3.md`, `hard-m7-retry3a.md`, prior `solsw8` and `solsw15`.
The previously refused empty `do` boundary was not tried again.
The 2026-11-02 consumed-local ruling permits reusing the pitch-step local
for the second call's result or for the interpolation delta after its index
has been consumed. The new probes combine this reuse with ordinary arithmetic;
no extra operation, dummy read, pad or empty block was introduced.

| Plain form | Lines | Score | Built / expected B |
| --- | ---: | ---: | ---: |
| Unchanged baseline | 9 | 539 | 96 / 104 |
| Increment index, then reuse it for weighted delta | 9 | 539 | 96 / 104 |
| Reuse fraction for product and index for quotient | 13 | 538 | 104 / 104 |
| Reuse incremented index for delta, second result for product | 8 | 303 | 104 / 104 |
| Reuse pitch-step local for second result, delta and product | 8 | 303 | 104 / 104 |
| Same with preincrement in second call | 8 | 303 | 104 / 104 |
| Reuse pitch-step for second result and fraction for product | 13 | 852 | 96 / 104 |
| Reuse pitch-step for the complete quotient expression | 11 | 508 | 104 / 104 |

The 104-byte forms recover the frame size but retain argument-register,
call-delay-slot and multiply-operand differences. No MATCH; retain the original.

### func_8001A968 (about 1 minute)

Prior: `hard-m7-swfix20.md`, `hard-m7-mainsecond4.md`,
`hard-m7-mainretry3.md`, prior `solsw8` and `solsw15`.
Earlier narrowed-voice, command-struct and rotated-loop trials were not repeated.
A typed cursor over actual 0x20-byte tone arrays uses the 2026-11-01 array-walk
ruling: `ToneBytes *tone`, incremented once per record, with `*tone` passed as
bytes to the existing callee. A separate probe reuses the bank index for the
remaining-tone count only after its address calculation and bank read finish
(2026-11-02 local reuse; independent read order). The combined probe does both.

| Plain form | Lines | Score | Built / expected B |
| --- | ---: | ---: | ---: |
| Unchanged baseline | 30 | 1110 | 288 / 292 |
| Typed tone-array cursor | 30 | 1110 | 288 / 292 |
| Consumed bank index reused for remaining count | 29 | 1170 | 288 / 292 |
| Both forms | 29 | 1170 | 288 / 292 |

No MATCH; the loop's saved registers and scheduling remain. Original retained.

### func_80019210 (about 1 minute)

Prior: `hard-m7-mainninth2.md`, `hard-ptrorder.md`, `hard-m7-retry3a.md`,
prior `solsw8` and `solsw15`. Earlier declaration/read ordering and row-pointer
forms were not repeated. The fresh 2026-11-02 local-reuse probe uses the completed
inner band counter for the other switch arm's edge height, rather than the outer
buffer counter. The state arms are exclusive; no value survives into the other arm.

Plain baseline: **15 lines / score 90 / 692 B**. Reusing the band counter:
**32 lines / score 195 / 692 B**. The display-buffer/ring-offset register swap
remains and additional register choices differ. No MATCH; original retained.

### func_8001AEF0 (about 4 minutes)

Prior: `hard-m7-lane6.md`, `hard-m7-mainfourteenth1.md`, prior `solsw8` and
`solsw15`. The new 2026-11-03 early-load form saves the actual `s->reverb` word
before the reverb switch and callbacks, uses it for translation/comparison,
and writes that same address to `reverbCur`. This is a memory load, with no
PS1_A/PS1_P round trip or early address calculation. It agrees with the original's
saved register through the callbacks. A second form gives the real three-byte
reverb record typed type/volume/depth fields with `PS1_LAYOUT(..., 3)`.

| Plain form | Lines | Score | Built / expected B |
| --- | ---: | ---: | ---: |
| Unchanged baseline | 19 | 235 | 1028 / 1024 |
| Loaded reverb-address snapshot | 13 | 110 | 1024 / 1024 |
| Snapshot plus typed reverb record | 13 | 110 | 1024 / 1024 |

The reverb tail matches, but the slot-loop registers and addressing still differ.
Three further probes keep the sequence cursor inside the actual 32-byte slot
object: a block-scope truthful `extern s16 Sound_player_slots[16]`, then a character
pointer into the complete array object (`(u8 *)&Sound_player_slots + 4`). The mode at
cursor[-2] and sequence at cursor[0] are within that object on every iteration.
Unlike the refused unconditional cursor step, these forms never advance to +0x24:
advance only when i != 3; advance before iterations 1..3; or break before the
last step. This does not enlarge the object into the unrelated Hud_drawn_gauges word.

| Bounded cursor form, with snapshot | Lines | Score | Built / expected B |
| --- | ---: | ---: | ---: |
| Conditional final advance | 76 | 1471 | 1032 / 1024 |
| Advance before iterations 1..3 | 73 | 986 | 1028 / 1024 |
| Explicit loop exit before advance | 30 | 1051 | 1024 / 1024 |

No MATCH. The bounded forms retain extra branch/frame/address differences;
no overrun, round trip or fake tail view was substituted. Original retained.

## Complete closest-first inventory

Untried means no fresh source form beyond scoring and history screening.
All entries remain FUNCTIONAL at the base source revision; a device MATCH is
not a promotion. Scores below are the requested NON_MATCHING census, not the
isolated plain figures above.

| Function | Lines | Score | Built / expected B | Result and earlier evidence |
| --- | ---: | ---: | ---: | --- |
| st05 `func_80101420` | 0 | 0 | 712 / 712 | Untried; interior f09 pointer / stack residue remain. Prior solsw2, solsw18; current source's defined-form note. |
| main `Cd_enqueue_4_id` | 11 | 55 | 188 / 188 | Untried; refused word-node view; typed node/current/range forms already tried. devsweep2, mainsecond4, retry3a, prior solsw15. |
| main `func_8001A6DC` | 11 | 549 | 96 / 104 | Fresh miss above; no empty reload boundary. |
| main `func_8001AA8C` | 13 | 455 | 460 / 460 | Untried; early one-use sound-state address across SsSeqPlay still D7. maintenth1, mainbig4, mainretry3, prior solsw8. |
| main `func_8001DD88` | 15 | 1275 | 56 / 56 | Untried; absolute stream access versus configured -G32 and alias-sensitive stores. mainrule1, retry4a, solsw30. No D1 approval for this function. |
| main `func_8001B33C` | 20 | 682 | 152 / 168 | Untried; matching sequence cursor overruns actual table; retry3a extent correction, prior solsw8. No oversized object supplied. |
| main `Cd_supervise` | 28 | 835 | 340 / 336 | Untried; scalar-for-array / D1 obstacle. mainrule1, prior solsw8 and solsw15. |
| main `func_8001A968` | 35 | 1135 | 288 / 292 | Fresh miss above. |
| main `func_80019210` | 36 | 205 | 692 / 692 | Fresh miss above. |
| main `func_80019DE0` | 39 | 955 | 436 / 436 | Untried; default-volume and reset-loop constants already combined in prior solsw8; mainthird1, retry3a. No repeated constant probe. |
| main `func_8001AEF0` | 41 | 350 | 1028 / 1024 | Fresh miss above. |
| st1b `Stg_intro_step` | 50 | 1073 | 440 / 472 | Untried; always-zero s16 arithmetic remains refused, explicitly outside constant ruling. retry10b, prior solsw21. |
| main `func_8001B89C` | 93 | 4534 | 676 / 688 | Untried; argument-address CSE / saved-register hoist, D1 closed. mainrule1 and prior solsw8/15 summarize maineleventh1, lane6gap1, d1lane1. |
| st0a `func_80110D60` | 110 | 2340 | 764 / 764 | Untried; defined vector/packet copies and call scheduling. stagebig1 follow-up, stagefam7, retry7b, prior solsw21. |
| st0a `func_80110AC4` | 164 | 11095 | 656 / 668 | Untried; shot-family loops and copy scheduling. stagefam7, stageasm50, retry7b, prior solsw21. |
| main `func_80018BB8` | 170 | 2455 | 1620 / 1624 | Untried; large ring-draw register residual. mainrule1 and prior solsw8/15 summarize lane6 history. |
| main `func_8001BB4C` | 271 | 3990 | 3232 / 3236 | Untried; large CD state-machine / record argument registers, D1 closed. mainrule1 and prior solsw8/15 summarize mainbig5, lane6, d1lane1. |

## Family boundary and questions

`tools/families.py --json` identifies these foreign copies; none is in the pool,
so none was touched and no form was ported:

- st1b `Stg_intro_step` (472 B): st03 `Stg_intro_step`, st08 `func_80108D18`,
  st10 `Stg_intro_step`, st12 `func_80105DA0`, st13 `func_80110E1C`.
- st0a `func_80110D60` (764 B): st0b `func_80110540`, st17 `func_80111780`,
  st19 `func_8010ABC0`.
- st0a `func_80110AC4` (668 B): st0b `func_801102A4`, st17 `func_801114E4`,
  st19 `func_8010A924`.

No promotion question remains; no ambiguous form was committed as MATCHING.
The brief's measure-first approvals for func_80018534 and func_8001246C do not
apply to this pool; neither function nor any compiler setting was changed.
Final check results and the exact review/tested revision are in the task report.
