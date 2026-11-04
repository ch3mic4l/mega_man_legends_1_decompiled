# m7-solsw8 r1: loader FUNCTIONAL retries

Base: `b056cb15b`. All 21 pool entries were measured with
`tools/diff.py FUNC --nonmatching`, using the file's configured **-G0** override.
No compiler settings, production source, fixtures, or symbol names are retained
as changes. No permuter, farm job, or local PC test was run.

## Fresh forms

- `func_800177F8`: tried a named `const u32` all-ones value with an unsigned
  word cursor (3 lines, 40/40 B, score 210); a named constant with an explicit
  retry label and early success return (3 lines, 36/40 B, score 170); and a
  common result/exit with a retry label (5 lines, 40/40 B, score 225).
  The goto forms differ from the earlier structured constant/result forms in
  `hard-m7-retry3a.md` and `hard-m7-swfix8.md`. The retry-loop and named-constant
  rulings permit the const form, but it still loads the constant inside the
  loop. The common-result form keeps an extra result move. No form matches;
  the mutable sentinel/result combination need not be ruled on for promotion.
  The unsigned cursor ties the original. Original FUNCTIONAL body restored.
- `func_80019DE0`: combined the previously tried default-volume constant with
  named `const` empty-access (-1) and empty-id (0xFF) values shared by the two
  slot-reset loops, scoped after `SsSetSerialVol`. This checks the 11-01 /
  11-02 named-constant rulings; the new empty-slot constants are used only
  by the reset loops, with no intervening opaque call.
  Result: 23 lines, 436/436 B, score 875 with `--by-name`; no exact match.
  This is the same residual recorded by `hard-m7-mainthird1.md`, rather than
  an improvement: the baseline's 39-line scratch diff includes relocation
  differences. Original FUNCTIONAL body restored.

## Closest-first inventory and history screening

Lines/scores below are the initial scratch measurements, including relocation
differences. Equal sizes are written once. "Untried" means measured and
screened, with no fresh source form compiled in this attempt. Earlier logged
forms were not rerun. Neither fresh miss was retained for a score-only gain.

| Function | Lines | C / expected B | Score | Outcome / reason |
|---|---:|---:|---:|---|
| `func_800177CC` | 2 | 24 / 20 | 105 | Untried: postincrement copy remains; direct/goto/recursive forms already logged in mainretry3, mainnineteenth1, swfix16, retry3a. |
| `func_800177F8` | 3 | 40 | 210 | Fresh miss above; constant/result registers and loop load placement. |
| `func_800177E0` | 4 | 28 / 24 | 115 | Untried: same postincrement-copy obstacle; mainretry3 and retry3a. |
| `func_8001782C` | 7 | 52 | 65 | Untried: register allocation; simpler complement already tried, redundant algebraic search form rejected in mainretry3. |
| `Cd_enqueue_4_id` | 11 | 188 | 55 | Untried: raw-word node device remains; field/range forms already tried in devsweep2, mainsecond3 (recorded there), retry3a. Independent-store ruling does not remove the word view. |
| `func_8001A6DC` | 11 | 96 / 104 | 549 | Untried: saved index/result lifetime; expression and increment forms already logged in swfix21, mainleast1, mainold1. Empty-do match remains refused. |
| `func_8001AA8C` | 13 | 460 | 455 | Untried: early one-use sound-state address across `SsSeqPlay` remains D7; mainretry3, maintenth1 (summarized in mainrule1), mainbig4. The slot already has an honest multi-field pointer. |
| `func_800176A4` | 18 | 80 / 56 | 930 | Untried: hand-copy load/store scheduling; explicit/aggregate/postincrement forms already logged in mainretry2, mainretry3, farmperm4. |
| `func_8001B33C` | 20 | 152 / 168 | 682 | Untried: matching sequence cursor goes beyond its object; retry3a's current extent analysis supersedes earlier 6-line forms. No scalar or oversized object substituted. |
| `func_80017B24` | 27 | 260 / 268 | 325 | Untried: full-frame-gap and OT/buffer register attempts already logged in mainrule1; swfix24 lists buffer-load/order variants. No new single-sibling frame form found. |
| `Cd_supervise` | 28 | 340 / 336 | 835 | Untried: scalar-for-array / compiler-setting obstacle, mainrule1 and d1lane1. Neither is reopened by the current rulings. |
| `func_800176DC` | 28 | 116 / 88 | 1150 | Untried: block snapshot and explicit load/store forms already tried in mainretry3; partial overlap must preserve whole-block loads. |
| `func_8001A968` | 35 | 288 / 292 | 1135 | Untried: voice/count loop registers; typed command, rotated loop, narrow voice and decode order already logged in mainretry3, swfix20, mainsecond4. |
| `func_80019210` | 36 | 692 | 205 | Untried: display/ring-offset register exchange; read and declaration reorder already tried in retry3a, mainninth2, ptrorder. |
| `func_80017734` | 38 | 120 / 152 | 4320 | Untried: inlined copy with hand-asm frame/t-register shape, mainretry2. No new applicable ruling. |
| `func_80019DE0` | 39 | 436 | 955 | Fresh miss above; volume/clear scheduling and second-loop setup remain. |
| `func_8001AEF0` | 41 | 1028 / 1024 | 350 | Untried: voice sequence cursor / reverb-store residual, recorded in the source and lane6 history; latest address-across-call exceptions do not legalize an out-of-object cursor. |
| `func_8001DA8C` | 50 | 584 / 580 | 1546 | Untried: nested mode tests and mask/store scheduling already logged in mainretry3, swfix21, mainrule1; unset-local search form remains rejected. |
| `func_8001B89C` | 93 | 676 / 688 | 4534 | Untried: argument-address CSE / saved-register hoist, maineleventh1, lane6gap1, d1lane1. Compiler changes are outside this task. |
| `func_80018BB8` | 170 | 1620 / 1624 | 2455 | Untried: large ring-draw loop/register residual, lane6 history summarized in mainrule1 and the source. |
| `func_8001BB4C` | 271 | 3232 / 3236 | 3990 | Untried: large CD state machine, already FUNCTIONAL with fixture; mainretry3 excludes its >1000 B retry, no focused new ruling lead. |

`tools/families.py --json` reports no family containing any pool function.
No out-of-pool copy requires a port. No promotion question remains from these
nonmatching candidates. The two fresh retries and the history screening leave
the complete pool unchanged.
