# m7-retry9a: FUNCTIONAL retries in swfix's own and free stage files (r1)

Base `3b52d044e`. Pool: the brief's list (st1d `text.c` / `text_8010A570.c`, st08 `text_801077AC.c` / `text.c` /
`text_80102498.c`, st1a `text_80103CB8.c` / `text_80105278.c` / `text_8012B97C.c`, st05, st06, st19), minus the functions
`docs/hard/hard-m7-retry2a.md` already logs. Only the 2026-11-01..03 forms were tried; every file was free (`git diff --name-only`
against decomp, lane3, lane4, lane6, farmhits) at commit time.

## Results

| overlay | function | result | note |
|---|---|---|---|
| st1a | `func_80103CB8` | FUNCTIONAL (corrected in m7-earlyload1) | the whole-point copy `effect->f38 = *PS1_P(StgPos, f24 + 0x180 + slot * 8);` (one struct copy, `lwl/lwr` + `swl/swr`) MATCHES with `record->f24` read before `Pool_take_class80_object()`, but it is undefined behaviour when source and destination partly overlap (C 6.5.16.1; the functest fixtures at SOURCE+0x144/+0x14c do), so it is not a usable form (m7-retry9a review P1). The committed form copies through a local `StgPos` (30 lines, score 948; four scalar snapshots 29 lines, score 1918); FUNCTIONAL, functest PASS with the overlap fixtures |
| st1d | `func_80101DFC` | unchanged | the same field read twice through a held pointer (D7) |
| st1d | `func_8010253C` | unchanged | single-use pointer across a call (D7) |
| st1d | `func_80102864` | unchanged | statement order / carry temp across a store (11-02 refused) |
| st1d | `func_80102B54` | unchanged | index recompute (11-02 loop-invariant recompute refused) |
| st1d | `func_8010B77C` | unchanged | `arg0 + 0x308` held for one field (D7; sw29, smallasm2) |
| st1d | `func_8010E278` | unchanged | single-use pointer across a call (D7) |
| st1d | `func_8010CF78`, `func_8010D27C` | unchanged | frame-shaping local array; single-use sub-record (stagesingle4, stageasm42) |
| st05 | `func_8010A9EC` | unchanged | the remaining store depends on the read before it: no 11-01 store reorder applies |
| st05 | `func_8010E0D8` | unchanged | row family, single-use pointer (D7) |
| st05 | `func_8010E73C` (with st08 `func_80103ED0`) | unchanged | F18 family, demoted by ruling |
| st05 | `func_801090AC`, `func_8010CE38`, `func_8010B438` | unchanged | MATCH only through a single-use `StgSub *` (D7; 11-02 needs two distinct field uses) |
| st1a | `func_801066A0` | unchanged | empty `do {} while` device |
| st1a | `func_8012C1C0` | unchanged | 15 lines at best, every plain form logged |
| st06 | `func_8010DD70`, `func_8010E234`, `func_80112F34` | unchanged | overlapping-store device (devsweep2, farmhits25) |

The st06 / st08 / st19 rest of the pool (`func_8010A418`, `func_8010B0A0`, `func_80108D18`, `func_80103438`, `func_80105D20`,
`func_80112C9C`, `func_80101604`, `func_801018CC`, `func_8010386C`, `func_80105F1C`, `func_8010FCD4`, `func_80110630`, st1a
`func_80103ECC`, st1d `Stg_actor_reaction_begin`) is logged in `docs/hard/hard-m7-retry2a.md` and was not retried (brief).

## Question

st1a `func_80103CB8`: is `source_address = record->f24;` read before the allocator call `Pool_take_class80_object()` and used only after
it, inside the success arm, an allowed form? The read is a real memory read that the compiler cannot move across the opaque
call, so the asm order is the program order. But it is a value held across a call to land in a saved register (`lw s0,0x24(s0)`
before the `jal`), which looks like D7 or "statement order nothing in the logic explains". With a yes, the function is MATCHING
as committed (drop the `#ifdef`).

Answered (user 2026-11-03): yes, a plain memory load before an opaque call stays before it in C. The function still stays
FUNCTIONAL: the only form that matches is the whole-point struct copy, which is undefined on partial overlap (see the row
above; m7-earlyload1).
