# walkmask1 (m7-walkmask1): Map_walk_models_mode01 / Map_walk_models_mode23 (F035 / F036), the mask and the group end together

BASE `9aec08ca19` (Step 0 merge of mml1-1.0). Coder: Claude Fable 5.2, 2026-12-16/17. The experiment is tail-census lever 1
(`docs/hard/tail-census.md`, "### 1. Order the mask and group end together"; m7-tailcensus1). Read first, not repeated:
[the 22 prologue forms and 11 scope/order variants](hard-m7-fbmain1.md#the-forms-measured-both-copies-every-value-the-same-verdict-for-f035-and-f036), [the four searches](hard-m7-fbmain1.md#permuter-step-3) (the
bitmap-pointer reuse breaks the walk) and [the older shared limit](hard-m7-nearretry4.md#near-row-retries-d) (15 lines).
"Lines" is the `tools/diff.py --nonmatching` count of the body linked in its unit, score after the slash. Every build, dump and
comparison ran in MJS on off-branch scratch commits that hold every form behind one selector (`#define FBM N`, on both copies) and a
scratch driver; nothing of that tree is on the branch.

## Forms

The prologue is one of: **P2** = the committed FBM 2 (`bits[0] &= 0x7FFFFFFF;` then `fns = &handlers[mode * 4];`), **P12** = FBM 12
(`u32 first = bits[0] & 0x7FFFFFFF;` after `bits`, `fns = ...; bits[0] = first;`), **L2** = the parked constant
(`u32 keep_bits = 0x7FFFFFFF;` before the mask; a [P3] device at best, measured only as a diagnostic).
The loop is one of: **in** = `group_end = rec + 32` declared inside the nonempty path (committed), **do-after** = declared at the
outer loop's scope after `word`, **do-before** = the same before `word`; the empty path is `rec += 32` or `rec = group_end`
(the group end consumed by both paths, as the census asks).


## Grids 1 to 3 (the census experiment as written)

Old selector (scratch `2f18b61b42`, `4c6f62cca8`, `e763834eef`): FBM 2 = P2 + in; FBM 12 = P12 + in; FBM 30 = P12 + do-after +
`rec = group_end`; 31 = P12 + do-after + `rec += 32`; 32 / 33 = P2 with the same two loops; 34 / 35 = P12 / P2 + do-before +
`rec = group_end`; 40 / 41 = L2 (row first / `&=` first) + in.

| MJS | Scratch | What | Result |
|---|---|---|---|
| `261216-213445-9b2c71` | `2f18b61b42` | counts, mode01 (home route, linked) | FBM 2: 9 / 115; 12: 11 / 68; 30, 31, 34: 4 / 215; 32, 33, 35: 10 / 315. The dumps did not run (the driver named `cpp-12`; fixed in grid 3) |
| `261216-214012-bf6dba` | `4c6f62cca8` | L2 diagnostic, both copies | FBM 40 and 41: 11 / 68 on both, the listing of FBM 12 line for line (mask in s5, group end in s6). The parked constant buys the order of the two constants and nothing else |
| `261216-234313-27e07b` | `e763834eef` | cc1 `-da` dumps of 2, 12, 30, 32 on mode01; counts with listings on both copies (code-portable route, compared by name: one `%lo` line fewer than the linked count) | FBM 30 and 34: 3 / 210 on both; FBM 32: 9 / 310 on both |

### What the dumps say (mode01; pseudo numbers of that build)

Global allocation orders the pseudos by `floor_log2(refs) * refs / live length`, and the saved registers go out in that order
(s0 first). Uses are weighted 1 outside the loops, 2 in the group loop, 3 in the record loop.

| Form | 24-bit mask: refs / live at flow / at lreg | group end: refs / flow / lreg | Priority mask : group end | greg order (tail) | Registers |
|---|---|---|---|---|---|
| FBM 2 (P2, in) | 7 / 66 / 64 | 5 / 48 / 45 | 14/64 = 0.2188 : 10/45 = 0.2222 | `... 75 88 76 80 81` (group end first) | mask s6, group end s5 (the original's) |
| FBM 12 (P12, in) | 7 / 63 / 62 | 5 / 48 / 45 | 14/62 = 0.2258 : 0.2222 | `... 75 79 88 83 84` (mask first) | mask s5, group end s6 (swapped) |
| FBM 30 (P12, do-after, `rec = group_end`) | 7 / 63 / 62 | 7 / 50 / 47 | 0.2258 : 14/47 = 0.2979 | `... 75 88 79 83 84` (group end first) | mask s6, group end s5 (the original's) |
| FBM 32 (P2, do-after, `rec = group_end`) | 7 / 66 / 64 | 7 / 50 / 47 | 0.2188 : 0.2979 | group end first | the original's; the constants in FBM 2's order |

- **First schedulable point of the 31-bit clear.** With P2 the constant 0x7FFFFFFF is made at the `&=` statement, after the mask's
  two instructions, and neither scheduler pass moves it ahead of them: the mask is live 64 instructions at local allocation. With
  P12 the constant is made at `first`'s declaration, ahead of the mask; the mask's life is then two instructions shorter (62), and
  that is the whole swap: 14/62 passes 10/45. The conflicts are the same in every form (the two pseudos conflict with each other
  and with every other saved pseudo), so only the order decides.
- **FBM 12 does reverse the priority**, so the census's combination was run: FBM 30 (and 34) give the group end two more weighted
  uses (the empty path at the group loop's depth), which puts it first again whatever the mask's life. Every prologue line then
  matches: the constants' order, s5 / s6 and the saves.
- **What is left in FBM 30 / 34 (3 lines: two jump-target lines of the by-name comparison and one instruction).** The empty path is
  `move s0,s5` where the original has `addiu s0,s0,0x180`. cse folds the empty path's `rec + 32` into the group end as soon as the
  group end is computed ahead of the test, also when the source says `rec += 32` (FBM 31 = FBM 30, FBM 33 = FBM 32, same counts
  and scores in grid 1). The original adds 0x180 again on the empty path: its group end is not available there, so it was
  set inside the nonempty path, and the form "consumed by both paths" is refused by that one instruction.
- **Rejected under the census's own test:** FBM 30 / 34 change the priority but damage the empty path (one wrong instruction;
  same size, 416 B). FBM 32 keeps FBM 2's constant order and adds the same damage (9 lines against FBM 2's 9 by the linked count
  10 against 9).

## Grid 4: the ordinary `&=` with the set-up in other statement orders, and the group end set after the word's clear

The census's own combination is refused (above), and FBM 12's split read stays diagnostic (FBM12-Q1, default A). Grid 4 asks what FBM 12
changes in the compiler's terms (the constant 0x7FFFFFFF made ahead of the 24-bit mask) and reaches the same with the ordinary
first-word clear: the mask is set by a statement **after** `bits[0] &= 0x7FFFFFFF;` in place of its declaration's initialiser.

New selector (scratch `a27c2c800f`): FBM = 10 x prologue + loop. Prologue 0 = committed (P2 above); 1 = P12; 2 to 9 = no initialisers,
the six set-up statements in a given order, with R = `rec = ...`, C = `bits[0] &= 0x7FFFFFFF`, M = `address_mask = PSX_TAG_ADDR_MASK`,
H = `handlers = Model_draw_mode_handlers`, F = `fns = &handlers[mode * 4]`, E = `end = rec + 2048`: 2 = R C M H F E, 3 = H R C M F E,
4 = R C M E H F, 5 = R H C M F E, 6 = R H F C M E, 7 = R C H F M E, 8 = H F R C M E, 9 = C R M H F E. Loop 0 = in (committed:
`Record *group_end = rec + 32;` then `bits[0] = 0;`), 1 = **set-after** (`Record *group_end;` then `bits[0] = 0; group_end = rec + 32;`),
2 = do-before with `rec = group_end`.

MJS `261217-003121-f512c2` (code-portable route, compared by name; counts and listings on both copies, every row the same on mode01
and mode23; cc1 dumps of 1, 11, 12, 31 on mode01):

| FBM | Prologue | Loop | Lines / score | Left |
|---|---|---|---|---|
| 0, 1 | committed | in, set-after | 8 / 110 | the committed residue (the mask's constant ahead of 0x7FFFFFFF); set-after alone changes nothing |
| 10 | P12 | in | 10 / 63 | FBM 12 of fbmain1: the s5 / s6 swap |
| **11** | P12 | set-after | **2 / 10** | only the two jump-target lines of the by-name comparison |
| 12 | P12 | do-before | 3 / 210 | grid 3's `move s0,s5` on the empty path |
| 20, 30, 40, 50 | orders 2 to 5 (C before M, H before F) | in | 10 / 63 | the same listing as FBM 10: the ordinary `&=` gives P12's constant order |
| **21, 31, 41, 51** | orders 2 to 5 | set-after | **2 / 10** | only the two jump-target lines |
| 60, 61, 80, 81 | orders 6, 8 (the row before the clear) | both | 20 / 668 | the row's `sll`/`addu` ahead of the constants |
| 70, 71 | order 7 (the row between C and M) | both | 18 / 838 | the same class |
| 90, 91 | order 9 (the clear before the record pointer) | in, set-after | 29 / 585, 22 / 545 | the record pointer's load late |

What the FBM 11 dump says (mode01): the mask is pseudo 79, 7 refs, live 62 at local allocation as in FBM 12 (priority 14/62 = 0.2258);
the group end is pseudo 88, 5 refs, live **44** where the committed loop has 45, because its `addiu` now follows the word's clear
(10/44 = 0.2273). 0.2273 passes 0.2258, so the group end goes out first (`greg` order `... 75 88 79 83 84`) and takes s5, the mask s6:
the original's registers, with the empty path untouched (`addiu s0,s0,0x180`), which the do-after / do-before forms could not keep.
Both halves are needed: set-after with the committed prologue leaves the mask at 14/64 = 0.2188 (below 10/44 either way, FBM 1), and
the mask's statement after the clear with the committed loop gives 0.2258 against 10/45 = 0.2222 (FBM 20: the swap).

## Grid 5: the smallest change from the committed body, as plain C

Scratch `fee1e0e262` (on `c23b7cea21`): the committed body with two edits, nothing else moved. `handlers` and `rec` keep their
initialisers; `u32 address_mask;` is declared where it was and set by `address_mask = PSX_TAG_ADDR_MASK;` directly after
`bits[0] &= 0x7FFFFFFF;`; the group end is `Record *group_end;` then `bits[0] = 0; group_end = rec + 32;`. No `NON_MATCHING` wrapper
and no `INCLUDE_ASM`, both copies.

| MJS | What | Result |
|---|---|---|
| `261217-005242-9240fe` | the code-only snapshot's preparation for the first submit | done; the submit that waited on it was stopped in the pane, and the trial went out again as the one job below |
| `261217-005655-018533` | `ninja`, `tools/diff.py` on both walks (linked), the full `make check` | `diff: Map_walk_models_mode01 (main/world_draw): MATCH`, `diff: Map_walk_models_mode23 (main/world_draw): MATCH`, `CHECK HEAD fee1e0e2620e1998edcdd16fba6f96ad1838fe4c exit 0` |

## Result

Both walks are MATCHING in plain C: commit `0b651412da` (the grid 5 text), rows in `docs/naming/main-80010000.md` by `0cbf73f4cd`.
The functests `src/pc/functest/Map_walk_models_mode01.c` and `Map_walk_models_mode23.c` stay as they are.

- **The first differing decision**, for the record the census asked for: global allocation's order of the 24-bit mask and the
  group end. In the old body the mask's priority was 14/64 = 0.2188 against the group end's 10/45 = 0.2222, which gave the
  original's registers but only because the constant 0x7FFFFFFF was made after the mask (the 9-line residue). With the mask set
  after the first word's clear its life is 62 (0.2258) and the constants come in the original's order; with the group end set
  after the word's clear its life is 44 (0.2273), so it still goes out first. Either edit alone leaves 8 or 10 lines (grid 4).
- **The forms and the rules.** No split read of the first word (FBM12-Q1 stays at its default A: FBM 12 is not used), no parked
  constant (L2 is not used; TAILCENSUS-Q2's fallback was not needed), no early pointer, no extra local. The two edits move one
  constant assignment and one address computation, both of locals, past one store each; no read of memory and no call moves
  ([M7]: the statement-order device covers orders that move reads or calls). The mask local is [M20]'s (non-const, set once,
  the reason in its comment); it is set once by a statement where it was set once by its initialiser.
- **Refused on the way (not to be repeated):** the group end consumed by both paths (FBM 30 to 35: cse turns the empty path's
  `rec += 32` into `move s0,s5`); the set-up with the row ahead of the clear (orders 6 to 8) or the clear ahead of the record
  pointer (order 9).
