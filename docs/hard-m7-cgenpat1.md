# m7-cgenpat1: the most common codegen blocker across the 168 `codegen` rows

Lane 6, 2026-11-18. Input: `functriage3.tsv` (`triage3_class` = `codegen`, 168 rows, 123,432 B). Each row's blocker was
read from the hard-doc line its `newest_row` names (or, when that line says only "unchanged", the function's other hard-doc
rows; main rows mostly `hard-m7-mainrule1.md` column 7). One main blocker per row; many rows have more than one.
Nothing in this task became byte-identical through an allowed form: no game C changed (measure-only edits, all reverted).

## 1. Clusters

| cluster | rows | bytes | examples (smallest first) |
|---|---|---|---|
| register allocation (saved-register roles, a0/a1, v0/v1, t-register choice) | 37 | 24,636 | main `func_8001782C` 52 (t0/t1/a3 against v0/v1), main `func_80031D5C` 112, main `func_800137D4` 188 (a0/a1) |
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
main `func_8001CC7C`, `Cd_supervise`, `func_8001CF98`, `func_8001B89C`. Twelve other cc1 flags (`-fno-rerun-cse-after-loop`,
`-fno-cse-follow-jumps`/`-skip-blocks`, `-fno-schedule-insns`, `-fno-caller-saves`, `-fforce-addr`, `-mgpopt`, `-G8`,
`-fno-defer-pop`, `-fno-function-cse`, ...) keep the CSE. This is the 2026-09-30 observation of `docs/compiler.md`
("-fno-expensive-optimizations, observed and not adopted"), whose decision says to revisit "if functions in other files
match only with the flag". This task did that revisit over every file holding a codegen row:

- Scratch compile of all 64 such files with the flag (each file whole, `-DNON_MATCHING` for the non-MATCHING tiers),
  every function scored against the expected object, counting only register/opcode/insert lines (immediate-only lines
  are relocation renderings of neighbours that moved):
  - 531 of the 4,010 MATCHING functions in those files change.
  - Of the 345 FUNCTIONAL functions there, one that is not a codegen row, st0c `func_801083C4`, goes from 6 real lines
    to immediates only (2 lines; not checked further). No codegen row gets there.
  - 6 codegen rows get closer, none to zero: `Cd_supervise` 13 → 5 lines, `func_8001CC7C` 17 → 7, `func_8002E7A8`
    104 → 69, `func_80038894` 113 → 108, `func_8002B644` 315 → 308, `func_80021B14` 401 → 398.
- In the loader file alone (`game_80017618.c`): 13 of 89 MATCHING functions change, 0 FUNCTIONAL ones match.

So the flag is not this cluster's key: only the loader wants it, and even there no function reaches zero (its residue in
`func_8001CC7C`: the LBA loaded into `v1` instead of `a0`, and one `lui a1` placement). The other members of the cluster
(st1a `func_80117B0C`: `lbu 8(a0)` through the argument register after `move a0,s0`) are copy-propagation, not CSE:
four plain forms (parameter typed `StgRec *`, increment inside the argument, a `static inline` helper, the cast at each
use) all stay at 2 lines. In the expected objects the same shape occurs only where the loaded value is itself an argument
of the next call (st09 `func_80111650`, st06 `func_80113EA0`, both MATCHING), which `func_80117B0C` does not have.

## 3. The pattern: a block boundary that cc1 removes after scheduling

Across the scheduling, delay-slot and register-allocation clusters the same construct keeps appearing as the permuter's
zero or near-zero form: **44 codegen rows (23,712 B) have a hard-doc line that records a `do { } while (0)` (or
`new_var`) form as the closest**, among them main `func_80060618` ("the loop weight raises player's priority"),
`func_8001E968`, `func_8005A634`, `func_80050C2C`, st14 `func_8010C39C`, st1a `func_80118270`, st13 `func_8010D928`, the
644 B family and the 396 B family.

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

So the original source most likely had statement groups inside loop notes (for example multi-statement macros written in
the usual `do { ... } while (0)` idiom) or real branches that later folded. The 11-03 ruling refuses `do { } while (0)`
as a reload boundary; D12 refuses arms cc1 merges and tests it drops. No allowed form produces a barrier: the plain and
inline forms above do not, and a redundant inner test (`if (actor->f00 & 1)` inside the arm that tested it, or the same
for `control.flags & 2`) is kept by cc1 (9 and 11 lines, 664 B).

### Rows measured with the pattern (measure only, reverted)

| row | bytes | committed form | `do { }` around the decrement / increment | `if (x) {S} else {S}` (D12) | either inside `do { }` |
|---|---|---|---|---|---|
| st0a `func_80101F80` | 644 | 7 lines, 640 B (285) | 5 lines (481) | MATCH | MATCH |
| st06 `func_80108520` | 644 | 7 lines, 640 B (285) | 5 lines (481) | MATCH | MATCH |
| st0c `func_80101E90` | 644 | 7 lines, 640 B (285) | 5 lines (481) | MATCH | MATCH |
| st10 `func_80101510` | 644 | 7 lines, 640 B (285) | 5 lines (481) | MATCH | MATCH |
| st11 `func_801007CC` | 644 | 7 lines, 640 B (285) | 5 lines (481) | MATCH | MATCH |
| st14 `func_8010C39C` | 128 | 8 lines, 124 B (185) | **3 lines, immediates only** (score 15: the function starts 8 B earlier in the NON_MATCHING scratch object; sizes equal) | - | - |
| st05 `func_80121314` | 396 | 23 lines (910) | 32 lines (block around the two stores), 23 (610) empty block after them | - | - |

The 644 B family's remaining 5 lines with `do { }` alone are the position of the `lbu f01` (argument 5) relative to
the register arguments; the `if`/`else` form also fixes that. st05's copy of the same function (`func_8010A9EC`, MATCHING)
has the ordinary schedule: those five overlays were built from a slightly different source of the same function.
`func_80121314`'s blocker is a different one (cc1 forwards the stored `f1C`/`f24` into each arm instead of reloading).

Rows that could convert with a ruling: the 644 B family (5 rows, 3,220 B) and st14 `func_8010C39C` (128 B): 6 rows,
3,348 B. The other rows of the 44 need their own measurement (their recorded zero forms also carry other devices:
`new_var` copies, parked constants).

### Not fixed by anything here

- main `func_800177CC` (20 B), `func_800177E0` (24 B): the target tests `a1 != a0` before the increment and puts it in the
  delay slot. Eight loop forms (`do`/`while (p++ != end)`, `goto` retry, `for (;;)` with `break`, `while (1)` with
  `return`, `p++ < end`, a `done` flag) give a `move` copy, a rotated loop or an `xor` test, never the target.
- The other clusters (constants, access form, unwritten reads, frame, tail sharing) wait on existing rulings
  (`hard-m7-mainrule1.md` etc.); this task did not reopen them.

## 4. Question for the user (rule conflict: nothing committed)

Allowing the pattern needs a ruling; options as I see them:
1. A named statement macro in the standard `do { ... } while (0)` form, grouping real statements the asm keeps
   together (here the shadow copy and its -0x28), allowed in MATCHING or as FAKEMATCH class `reload-block` on an edited
   body. It would convert the 644 B family (5 rows) at once; st14 `func_8010C39C` with a one-statement block.
2. Keep the 11-03 / D12 refusals: the six rows stay FUNCTIONAL, logged here.

## Side finding (not this task's scope)

The same sweep found 32 FUNCTIONAL functions in these 64 files whose `-DNON_MATCHING` body is already byte-identical
(0 differing lines, immediates included) at the current flags, e.g. main `func_80035508`, `func_8002DD1C`,
`func_80037CD8`, st05 `func_80116668`, `func_80117380`, `func_8011ADB4`, st0d `func_80109944`, `func_8010BB48`, support
`func_801D9388`. They are presumably held by refused forms (D14, carry temp, frame); the FAKEMATCH sweep may want the list.
