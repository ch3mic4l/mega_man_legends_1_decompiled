# m7-cgenpat1: the most common codegen blocker across the 168 `codegen` rows

Lane 6, 2026-11-18. Input: `functriage3.tsv` (`triage3_class` = `codegen`, 168 rows, 123,432 B). Each row's blocker was
read from the hard-doc line its `newest_row` names (or, when that line says only "unchanged", the function's other hard-doc
rows; main rows mostly `hard-m7-mainrule1.md` column 7). One main blocker per row; many rows have more than one.
Nothing in this task became byte-identical through an allowed form: no game C changed (measure-only edits, all reverted).

## 1. Clusters

| cluster | rows | bytes | examples (smallest first) |
|---|---|---|---|
| register allocation (saved-register roles, a0/a1, v0/v1, t-register choice) | 37 | 24,636 | main `func_8001782C` 52 (t0/t1/a3 against v0/v1), main `Bearing_step_toward_angle` 112, main `func_800137D4` 188 (a0/a1) |
| scheduling / load-store order | 21 | 12,440 | main `func_800176DC` 88 (8-word copy), st1a `func_8012C1C0` 104, st19 `func_80111458` 268 |
| an address kept in a register where the original rebuilds it (or copy-propagated, or held early) | 22 | 12,176 | st1a `func_80117B0C` 76, main `func_8003B540` 116, main `func_8001CC7C` 228 |
| a constant held in a register (parked, hoisted, `li` order) | 17 | 12,004 | main `func_800177F8` 40, st02 `func_80100694` 148, main `func_80062028` 240 |
| access form (-G / absolute at the D1 boundary, scalar against array extern, word/half views) | 14 | 9,536 | main `func_800316BC`, `func_80031734` 120, main `func_80031AA4` 328 |
| the original reads a value nobody writes (our extra zero store, a missing argument) | 10 | 9,308 | st1a `func_80129714` 252, st06 `func_8011CEB4` 308 |
| delay-slot fill / shared delay slot | 14 | 5,584 | main `func_800177CC` 20, `func_800177E0` 24, st03 `func_8010D3E4` 28, the 644 B family x5 |
| tail sharing / branch shape | 6 | 7,232 | main `func_8004AC8C` 508, `func_800441CC` 592, `func_80047354` 848 |
| frame size / stack slot | 6 | 6,064 | main `func_80030D30` 440, `func_80035724` 452, `func_800598C8` 636 |
| loop structure, cursors, strength reduction | 7 | 5,132 | main `func_8001E4C4` 140, `func_80067E6C` 396, st17 `func_8010B7A4` 452 |
| multiply / divide / shift sequence | 7 | 4,956 | main `func_8006227C` 236, st1a `func_80122DEC` / `func_80122FA0` 436 |
| hand-written GTE or full rewrite | 4 | 13,768 | support `func_801DA7DC` 892, main `func_80025900` 2,412, main `func_8004BDC8` 9,532 |
| unknown / device-only | 3 | 596 | st1a `func_80118270` 108, st14 `func_8010C39C` 128, main `func_80012A5C` 360 |

The register-allocation cluster is the largest, but it is an umbrella: 37 different register pairs, no shared source
cause, and the docs already call it a permuter dead end (e.g. `hard-m7-retry33a.md` `func_80050C2C`, 96,478 iterations).
So the task worked the two concrete mechanisms below instead: the "address rebuilt before each call" cluster (one named
compiler behaviour, 14 of its 22 rows under 400 B) and, across clusters, the construct the permuter keeps finding.

## 2. Hypothesis A, measured and rejected: `-fno-expensive-optimizations` (the address cluster)

Reduced case (`la` of the same array before two calls at `-O2 -G0`): cc1 CSEs the symbol address into `$16` across the
calls; with `-fno-expensive-optimizations` (or `-O1`) it emits `la` again before each call, as the original does in
main `func_8001CC7C`, `Cd_supervise`, `Cd_ring_read_start`, `func_8001B89C`. Twelve other cc1 flags (`-fno-rerun-cse-after-loop`,
`-fno-cse-follow-jumps`/`-skip-blocks`, `-fno-schedule-insns`, `-fno-caller-saves`, `-fforce-addr`, `-mgpopt`, `-G8`,
`-fno-defer-pop`, `-fno-function-cse`, ...) keep the CSE. This is the 2026-09-30 observation of `docs/compiler.md`
("-fno-expensive-optimizations, observed and not adopted"), whose decision says to revisit "if functions in other files
match only with the flag". This task did that revisit over every file holding a codegen row:

- Scratch compile of all 64 such files with the flag (each file whole, `-DNON_MATCHING` for the non-MATCHING tiers),
  every function scored against the expected object with `tools/diff.py`'s `diff_function` (scratch script
  `optprobe.py`, results `pall.json`, 4,355 rows). Two counts per function, kept apart below:
  - **filtered**: only listing lines marked `r` (register), `|` (opcode/operand), `<` or `>` (insert/delete). It omits
    `i` (immediate field) and `s` (stack offset) lines. Immediate lines are often relocation renderings of neighbours that
    moved, but the filter cannot tell a relocation from a real immediate change, and a stack-offset change is a real one;
    so a filtered count is a lower bound on instruction changes, not a confirmed figure.
  - **full**: `diff_function`'s differing-line count `n` (every non-boring line, immediates and stack offsets included);
    an upper bound (it includes relocation renderings).
  - MATCHING functions (all 0 lines at the stock flags, both counts): with the flag, **531 of 4,010 change (filtered)**,
    **2,114 of 4,010 have a nonzero full diff**. Neither figure is a count of confirmed instruction changes.
  - Of the 345 FUNCTIONAL functions there, one that is not a codegen row, st0c `func_801083C4`, goes from 6 filtered
    lines (8 full) to 0 filtered (2 full: immediate lines only; not checked further). No codegen row gets to 0 filtered.
  - 6 codegen rows get closer, none to zero (filtered, then full): `Cd_supervise` 13 → 5 (full 39 → 26),
    `func_8001CC7C` 17 → 7 (33 → 20), `func_8002E7A8` 104 → 69 (116 → 103), `func_80038894` 113 → 108 (208 → 204),
    `func_8002B644` 315 → 308 (326 → 320), `func_80021B14` 401 → 398 (427 → 426).
- In the loader file alone (`game_80017618.c`): 13 of 89 MATCHING functions change (filtered), 78 of 89 have a nonzero
  full diff; 0 FUNCTIONAL ones reach 0 either way.

So the flag is not this cluster's key: it disturbs at least 531 MATCHING functions, and even in the loader no function reaches zero (its residue in
`func_8001CC7C`: the LBA loaded into `v1` instead of `a0`, and one `lui a1` placement). The other members of the cluster
(st1a `func_80117B0C`: `lbu 8(a0)` through the argument register after `move a0,s0`) are copy-propagation, not CSE:
four plain forms (parameter typed `StgRec *`, increment inside the argument, a `static inline` helper, the cast at each
use) all stay at 2 lines. In the expected objects the same shape occurs only where the loaded value is itself an argument
of the next call (st09 `func_80111650`, st06 `func_80113EA0`, both MATCHING), which `func_80117B0C` does not have.

## 3. The pattern: a block boundary that cc1 removes after scheduling

Across the scheduling, delay-slot and register-allocation clusters the same construct keeps appearing in the
permuter's zero or near-zero forms. A **search tally** (a grep of the hard docs, not evidence): 44 codegen rows
(23,712 B) have a hard-doc line naming a `do { } while (0)` or a `new_var` form near their best result (scratch list
`dw.txt`, one line per row with its citations). Audited by unit and function (m7-cgenpat1fix), only rows where a measured
figure shows the block boundary itself improving that function's own codegen are kept:

| unit | function | bytes | evidence (the boundary's own effect) | source |
|---|---|---|---|---|
| st14 | `func_8010C39C` | 128 | 7 lines → MATCH, the block alone (`do { rec->state++; } while (0);`) | this task, measured below |
| st0a/st06/st0c/st10/st11 | the 644 B family (5 rows) | 3,220 | 7 → 5 lines, the block alone (MATCH needs D12, below) | this task, measured below |
| main | `func_8001E4C4` | 140 | permuter 30 → 20, only with `do { i++; tab_a++; } while (0)` | `hard-m7-retry23e.md:19`, `hard-m7-frc2.md:18` |
| main | `func_8001E968` | 384 | 20 lines (every plain form) → score 0, only with a nested block | `hard-m7-mainninth1.md:14` |
| st05 | `func_80121314` | 396 | 23 → 15 lines with a block after both stores; here 910 → 610 (23 lines) with an empty block after them | `hard-m7-retry33b.md:24`, below |
| st0b | `func_80117B14` | 316 | permuter 120 → 90 with a `do { } while (0)` output | `hard-m7-cgen1d.md:16` |
| main | `func_80049C54` | 1,036 | score 160 → 50, only with a block around the box loop | `hard-m7-lane6.md:46` |
| main | `func_80060618` | 1,256 | 16 lines with a one-iteration `do`, 46 without it on the same body | `hard-dwaudit.md:102` |
| main | `func_80050C2C` | 2,256 | permuter 235 → 180, only inside a `do { } while (0)` | `hard-m7-lane6.md:94` |

**Supported subset: 13 rows, 9,132 B** (of the tally's 44 rows, 23,712 B). Only the first two lines are this task's own
measurements; only st14 reaches MATCH through the boundary alone.

The other 31 rows of the tally are dropped as evidence for this mechanism:
- the zero or best needs other devices as well, so the boundary's own share is not measured (9): main `Moji_cmd_EC_swap_answers`
  (`new_var` sum + block), `func_8002C8CC` (block + scalar probe seed), `Bearing_step_toward_angle` (block + `short r`),
  `func_8001CC7C` (a zero temp + `do {} while (new_var)`), `func_80038894` (block + dead copy); st1a `func_80118270`
  (`new_var` copy, parked constant, block), `func_80122DEC` (changed callee return type + block), `func_801066A0`
  (`new_var` copies + block); st13 `func_8010D928` (the cited row is its caller `func_8010DEF4`, block + statement
  expression);
- the cited `do` belongs to another function (4): main `func_800176DC` (`hard.md:726`: the enclosing palette function's
  block; `func_800176DC` is its callee), `func_80015DB4` (`hard.md:780`: `Actor_action_step_ledge`'s block), `func_80048EA4`
  (`hard-m7-stops9.md:57`: the tail block of `func_80046438`, `hard-dwaudit.md:94`); st19 `func_80104124`
  (`hard-ptrorder.md:865`: st0a `func_80111C3C`);
- no block boundary in the cited form (13): main `func_800177CC` (the recorded best assigns an indeterminate pointer,
  `hard-m7-mainretry3.md:293`; the other citations are real loops with a delay-slot miss), `func_800177F8` (parked
  constant + stale pointer, `hard-m7-mainretry3.md:295`), `func_80031734`, `func_80062028`, `func_800598C8`; st19
  `func_80113460`, `func_80110630`; st02 `func_80100694`, `func_80101CC0`; st03 `func_8011137C`; st05 `func_8012114C`,
  `func_801188C0`; st1a `func_80129EC4` (`new_var` copies, unset locals, pads or real loops);
- measured without gain or without a figure (3): st17 `func_8010B7A4` (a `do/while` hand form, no gain,
  `hard-m7-retry9b.md:16`); st05 `func_8011B534` (the block changes the order but does not fix it, `hard.md:855`); main
  `Moji_start_slot_message` (the block moves the constant load; no figure, `hard-ptrorder.md:294`);
- identical copies whose figure was measured on another unit (2): st06 `func_8011CA58`, st08 `func_80109FBC` (792 B;
  the st05 `func_80121314` figure, `hard-m7-retry33b.md:24`).

Mechanism, measured on reduced cases with this cc1 (`-O2 -G0`, the project flags):
- Plain C `t->s = *p; t->s.y -= 0x28; g(&t->s, 0x28, 0, 0x8000);`: the scheduler moves the argument setup (`li $5`,
  `move $6`, `li $7`) above the `lhu` of the decrement, into its load delay.
- The same with the copy and the decrement inside `do { } while (0)`: `lhu; nop; addu; sh` first, then the argument setup:
  the original's order. The loop notes are a scheduling barrier; a plain `{ }` block, a label, a `static inline`
  helper and an extra call are not.
- A branch is the other barrier: an `if`/`else` whose arms cc1 cross-jumps after scheduling leaves the same order and no
  branch in the output.
- The docs' register-allocation cases (`func_80060618`) are the second effect of the same notes: references inside a
  loop count more in cc1's allocation priority.

So the original source may have had statement groups inside loop notes (for example multi-statement macros in the
usual `do { ... } while (0)` idiom) or real branches that later folded; a hypothesis only: on the real rows the block
alone matches st14 only, and the 644 B family needs the branch (below). The 11-03 ruling refuses `do { } while (0)`
as a reload boundary; D12 refuses arms cc1 merges and tests it drops. No allowed form produces a barrier: the plain and
inline forms above do not, and a redundant inner test (`if (actor->f00 & 1)` inside the arm that tested it, or the same
for `control.flags & 2`) is kept by cc1 (9 and 11 lines, 664 B).

### Rows measured with the pattern (measure only, reverted)

Measured in m7-cgenpat1fix with `tools/diff.py FUNC --nonmatching --by-name [--unit U]` on the committed
`#ifdef NON_MATCHING` body with one fragment swapped (scratch `meas.py`; restored and rebuilt after each), and for st14
and st0a again as the PS1 body (`#ifdef NON_MATCHING` → `#if 1` for that one function, `ninja`, `tools/diff.py FUNC`
by address). Forms on the 644 B family, inside `if ((actor->f00 & 1) && (tail->control.flags & 2))`:
- **block**: `do { tail->shadow = actor->pos; tail->shadow.y = (u16)tail->shadow.y - 0x28; } while (0);`
- **D12**: `if (actor->f01) { <the same two statements> } else { <the same two statements> }` (identical arms on the
  call's fifth argument; cc1 merges them after scheduling)
- **D12 in block**: the D12 form inside `do { } while (0)`.

| row | bytes | committed form | block | D12 | D12 in block |
|---|---|---|---|---|---|
| st0a `Stg_actor_shadow_step` | 644 | 7 lines, 640 B (285) | 5 lines (481); PS1 body: 5 lines (481) | MATCH; PS1 body: MATCH | MATCH |
| st06 `Stg_actor_shadow_step` | 644 | 7 lines, 640 B (285) | 5 lines (481) | MATCH | MATCH |
| st0c `func_80101E90` | 644 | 7 lines, 640 B (285) | 5 lines (481) | MATCH | MATCH |
| st10 `Stg_actor_shadow_step` | 644 | 7 lines, 640 B (285) | 5 lines (481) | MATCH | MATCH |
| st11 `func_801007CC` | 644 | 7 lines, 640 B (285) | 5 lines (481) | MATCH | MATCH |
| st14 `func_8010C39C` | 128 | 8 lines, 124 B (185); PS1 body 7 lines (180) | `do { rec->state++; } while (0);`: 3 lines (15) in the NON_MATCHING object, all three immediate-only (`jal` targets, a `j` target: the function starts 8 B earlier there because earlier NON_MATCHING bodies in the file differ in size); **PS1 body: MATCH** | - | - |
| st05 `func_80121314` | 396 | 23 lines (910) | 32 lines (block around the two stores), 23 (610) empty block after them (m7-cgenpat1, not remeasured) | - | - |

So the plain block alone reaches MATCH on **one** row (st14 `func_8010C39C`; no pointer copy needed: the earlier farm
zero `m1ukho9i`, `hard-m7-retry36b.md:9`, used a pass-through pointer copy and the block, a separate historical result).
The five 644 B rows reach MATCH **only with the D12 duplicate arms**, with or without an enclosing block; the block alone
leaves 5 lines: the position of the `lbu f01` (argument 5) relative to the register arguments. st05's copy of the same
function (`func_8010A9EC`, MATCHING) has the ordinary schedule: those five overlays were built from a slightly different
source of the same function. `func_80121314`'s blocker is a different one (cc1 forwards the stored `f1C`/`f24` into each
arm instead of reloading).

Rows that could convert with a ruling: st14 `func_8010C39C` (128 B) through the block, and the 644 B family (5 rows,
3,220 B) through D12 only. No measured form converts any other row of the census.

### Not fixed by anything here

- main `func_800177CC` (20 B), `func_800177E0` (24 B): the target tests `a1 != a0` before the increment and puts it in the
  delay slot. Eight loop forms (`do`/`while (p++ != end)`, `goto` retry, `for (;;)` with `break`, `while (1)` with
  `return`, `p++ < end`, a `done` flag) give a `move` copy, a rotated loop or an `xor` test, never the target.
- The other clusters (constants, access form, unwritten reads, frame, tail sharing) wait on existing rulings
  (`hard-m7-mainrule1.md` etc.); this task did not reopen them.

## 4. Questions for the user (rule conflict: nothing committed)

Each question asks only about a form measured to MATCH above.
1. st14 `func_8010C39C` (128 B): may the one-statement block `do { rec->state++; } while (0);` (refused in MATCHING by
   the 11-03 ruling; not FAKEMATCH `reload-block`, which needs the FUNCTIONAL body unchanged) carry it, as MATCHING or as
   FAKEMATCH `reload-block` on an edited body? Otherwise it stays FUNCTIONAL.
2. The 644 B family (st0a `Stg_actor_shadow_step`, st06 `Stg_actor_shadow_step`, st0c `func_80101E90`, st10 `Stg_actor_shadow_step`, st11
   `func_801007CC`; 3,220 B): may the D12 duplicate-arm form `if (actor->f01) { S } else { S }` (S = the shadow copy and
   its -0x28; refused by D12 as arms cc1 merges) carry them, as MATCHING or FAKEMATCH on an edited body? The block alone
   does not match them, so no statement-macro question is asked for them. Otherwise they stay FUNCTIONAL.

## Side finding (not this task's scope)

The same sweep found 32 FUNCTIONAL functions in these 64 files whose `-DNON_MATCHING` body is already byte-identical
(0 differing lines, immediates included) at the current flags, e.g. main `func_80035508`, `func_8002DD1C`,
`func_80037CD8`, st05 `func_80116668`, `func_80117380`, `func_8011ADB4`, st0d `func_80109944`, `func_8010BB48`, support
`func_801D9388`. They are presumably held by refused forms (D14, carry temp, frame); the FAKEMATCH sweep may want the list.
