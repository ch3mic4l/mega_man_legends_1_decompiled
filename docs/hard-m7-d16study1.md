# m7-d16study1: what the 1262 D16 sites are

Lane mml-coder2, base `3326cc971`, measured 2026-11-09. A measurement only: every edit was made in the worktree and reverted, and nothing under
`src/` or `include/` is committed. D16 (`cast-wide-store`) is the devicelint rule from `m7-pytestfix1`: a hand-written cast store wider than the
field it names. No whole class turned out to be a false positive, so D16 did not change.

Changed since (m7-pytestfix1 r2): D16 now reads union membership along the accessed member chain instead of by field name, so the census is 1290 sites (28 added, 0 removed; rows in `docs/hard-m7-pytestfix1.md`). This study's figures stay those of the 1262.

## Summary

| Class | What it is | Sites | Functions with one | What it needs |
|---|---|---|---|---|
| **A1** | a real pair, constant value, no sign the offset is one word | 402 | 203 | the existing macro |
| **A2** | as A1, but the same offset is read or stored as one word elsewhere | 407 | 256 | the macro is allowed; whether the pair is real is a question |
| **A-neg** | as A, but the low half is negative for a signed field | 17 | 17 | a ruling on the macro's limit |
| **B** | the span holds a pad or a byte-array tail | 13 | 7 | a typing pass (6 sites); the other 7 are really class C |
| **C-wide** | constant word over 3 or 4 fields | 79 | 62 | no macro today: a ruling |
| **C-wide-computed** | computed word over 3 or 4 fields | 23 | 20 | no macro form exists |
| **C-prim** | GPU primitive colour and code word | 9 | 4 | no macro today: a ruling |
| **E** | a pair of fields holding one computed word | 312 | 238 | the macro cannot take the value: a ruling or real word types |

Class E is new: the brief did not list it, and it is the largest class after A.

- 1262 sites sit in 675 functions and 135 files; 287 functions hold more than one site. 349 functions hold only A1/A2 sites (147 only A1),
  12 more become A-only if A-neg is allowed, 307 hold a C or E site, and 7 hold B and no C or E.
- **Class A keeps matching.** A macro rewrite over all 349 all-A functions left 340 unchanged (319 `MATCH`, 21 with the same relocation-name lines
  as the unmodified file). Of the 9 the rewriter skipped, 3 were done by hand and also held; 6 are unmeasured.
- **B:** the 6 typed-tail sites all match. **C:** plain field stores match 0 of 4; a four-field macro would match 4 of 4 but needs a ruling. **E:** a macro
  matched where the value splits into halves (2 of 3) and a word view matched 2 of 2, but a fake view is a listed device.
- **Estimate:** a sweep of A is about 4 to 6 lane-hours, B 1 to 2. These are judgements, not timed sweeps.

## Options for the user

| Option | Effect on the census | Expected MATCHING loss |
|---|---|---|
| **1. Sweep all now, under today's rulings** | to 0 | C and E have no allowed form: **about 308 functions go FUNCTIONAL** (307 with C or E, plus `func_80017C30`), or 320 if A-neg is refused too |
| **2. Sweep A now, B later; C and E wait for rulings** (recommended) | 1262 to 453, then 447 after the B typing pass | **0 expected**: 343 of the 343 measured functions held |
| **3. Leave until touched** | stays at 1262; D16 fires only on functions a range changes | 0 now; each later touch pays for its own fix, and a touched C or E function has no allowed form |

Recommendation: option 2, including A2. Then the user rules on the four questions below, because 307 functions depend on them and no sweep can settle them.

### Questions for the user
1. **A2 (407 sites):** the macros' limits do not exclude them, but at these offsets the halves may not be real fields. +0x44 is read as one word 69 times, +0xBC 27 times.
   Sweep them with the macro now, or hold them for a typing pass?
2. **A-neg (17 sites):** may the macro take an unsigned literal for a low half that is negative in a signed field (for example `0x8000` on the `s16` `f37C`)? 5 of 5 samples hold.
3. **C-wide (79 sites) and C-prim (9, most of them computed values):** allow a named four-field macro, built like the pair macros, for the constant ones? 2026-11-08 refused `STG_CLEAR_WORD`, so this is a new ruling.
4. **E (312 sites) and C-wide-computed (23):** what is the honest form for a word stored over two fields? The field really is a word for some object kinds and two halves for others.
   Earlier rulings refused unions at f38 and f15C and fake record views. The candidates are per-object-kind record types (real typing work) or leaving these functions as they are.

## Step 1: classification

A scratch script reused the D16 walker's own code path, so it saw exactly the 1262 sites of `tools/devicelint.py --tree src/main src/ovl src/logo`. It is not committed.
Widths: 811 word stores, 451 halfword stores. Forms: 1,132 `(u8 *)base + K`, 130 `&base->field`. Operators: 1,215 `=`, 34 `+=`, 11 `-=`, 2 `|=`. 953 values are constants, 742 of them zero.

The tests, applied in this order:
- **C-prim:** the record is a primitive type, or the first field is `r0` or `u0`.
- **B:** the span includes a non-plain member (a pad), a gap, or an element of a non-MATRIX array.
- **C-wide, C-wide-computed:** covers anything but two equal fields. The value decides which.
- **E:** a pair, but the value is not a constant or the operator is compound.
- **A-neg:** a constant pair whose low half has the sign bit set and whose low field is not unsigned.
- **A1, A2:** the remaining constant pairs. **A2** means the same (record, offset, width) is read through a cast in MATCHING code, or has an E store in the census.

MATRIX constants are in A: `m[0][2]` with `m[1][0]` are adjacent real elements.

Class E by value: variable 87, word arithmetic or compound 77, other computed 48, field read 44, address (`PS1_A`) 41, `rand()` 15.

### What E shows
At many offsets the shared `StgRec` types do not fit every object kind. +0x44 has 1,870 narrow uses of `f44` and 1,312 of `f46`, and also 69 word reads. +0x18 is a position half in some objects
and looks like a primitive colour word in others (`0xFFDFDFE0`, `c + (c << 8) + (c << 16) + 0x2E000000`). +0x374 and +0x380 hold addresses (`PS1_A`) in some objects. A macro would name two halves that do not exist there.

### What D16 does not flag
There are 5,144 wide cast stores in MATCHING code. Sweeping the 1262 does not make that code free of them:

| Stores | Why D16 leaves them |
|---|---|
| 1,797 | another shape, such as a raw byte pointer `rec + 0x94`, with no record known |
| 1,481 | offset form covering one field, or past the known layout |
| 369 | member form: equal width, a whole object, a union, a pad or unknown |
| 169 | offset form whose span includes a pad (the real pool of the brief's class B) |
| 66 | offset form with an unknown base record |

Some of the 169 may be pairs once typed; none were measured here.

### Per overlay

| Overlay | Sites | Functions | A1 | A2 | A-neg | B | C-wide | C-wide-computed | C-prim | E |
|---|---|---|---|---|---|---|---|---|---|---|
| st05 | 165 | 81 | 75 | 49 | 2 | 0 | 11 | 3 | 0 | 25 |
| st09 | 99 | 55 | 60 | 17 | 0 | 0 | 1 | 0 | 0 | 21 |
| st00 | 81 | 52 | 47 | 6 | 2 | 0 | 2 | 1 | 0 | 23 |
| st03 | 76 | 34 | 37 | 25 | 3 | 0 | 0 | 0 | 0 | 11 |
| st06 | 66 | 40 | 8 | 19 | 0 | 0 | 20 | 5 | 0 | 14 |
| st1a | 66 | 46 | 12 | 28 | 0 | 1 | 2 | 1 | 0 | 22 |
| st08 | 63 | 28 | 8 | 37 | 1 | 0 | 0 | 0 | 0 | 17 |
| st10 | 63 | 34 | 9 | 26 | 1 | 0 | 4 | 2 | 0 | 21 |
| st19 | 56 | 29 | 7 | 27 | 0 | 0 | 1 | 1 | 0 | 20 |
| st14 | 46 | 26 | 15 | 14 | 0 | 0 | 3 | 5 | 0 | 9 |
| st0b | 43 | 24 | 15 | 8 | 0 | 0 | 6 | 0 | 0 | 14 |
| st0e | 43 | 21 | 7 | 28 | 0 | 0 | 2 | 1 | 0 | 5 |
| main | 41 | 13 | 25 | 0 | 0 | 7 | 1 | 0 | 8 | 0 |
| st0c | 38 | 19 | 9 | 12 | 1 | 0 | 4 | 0 | 0 | 12 |
| st1d | 36 | 18 | 17 | 7 | 0 | 0 | 0 | 0 | 0 | 12 |
| st17 | 33 | 19 | 8 | 6 | 2 | 0 | 5 | 1 | 0 | 11 |
| st04 | 32 | 16 | 9 | 16 | 0 | 0 | 2 | 1 | 0 | 4 |
| st0a | 31 | 21 | 11 | 4 | 0 | 0 | 4 | 0 | 0 | 12 |
| st11 | 28 | 15 | 8 | 9 | 1 | 0 | 2 | 0 | 0 | 8 |
| st13 | 27 | 18 | 6 | 11 | 1 | 0 | 0 | 0 | 0 | 9 |
| st1b | 26 | 17 | 2 | 8 | 1 | 5 | 2 | 2 | 0 | 6 |
| st12 | 21 | 13 | 2 | 11 | 1 | 0 | 0 | 0 | 0 | 7 |
| st0d | 20 | 9 | 0 | 14 | 0 | 0 | 2 | 0 | 0 | 4 |
| st02 | 16 | 7 | 0 | 10 | 0 | 0 | 0 | 0 | 0 | 6 |
| st16 | 12 | 3 | 0 | 5 | 0 | 0 | 0 | 0 | 0 | 7 |
| shl_09 | 9 | 4 | 5 | 2 | 0 | 0 | 0 | 0 | 0 | 2 |
| st07 | 7 | 3 | 0 | 5 | 0 | 0 | 0 | 0 | 0 | 2 |
| st15 | 6 | 3 | 0 | 0 | 0 | 0 | 5 | 0 | 0 | 1 |
| shl_02 | 3 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 3 |
| shl_0b | 2 | 1 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 1 |
| shl_0c | 2 | 1 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 1 |
| st18 | 2 | 1 | 0 | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| shl_08 | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| shl_0d | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| st01 | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 |

## Step 2: measured samples

Each change was made in the source and checked with `tools/diff.py FUNC --unit UNIT -m`. A negative control (a changed constant) showed a 4 B difference, so edits do reach the object.
Diffs ran against a stale linked ELF, the tool's "by name" mode, where some functions show relocation-name lines even unmodified. Those lines score 5 each. "Same as baseline" means the same line count and score as the unmodified file.

### Class A, 12 functions (10 sampled, 2 from main)

| Class | Unit | Function | Size | Sites | Result |
|---|---|---|---|---|---|
| A1 | st06/text_8010FF90 | `func_80110AF0` | 180 | 1 | MATCH |
| A1 | st17/text_80102D3C | `func_80103520` | 404 | 3 | MATCH |
| A1 | st0e/text_8010148C | `func_80105B60` | 524 | 1 | MATCH |
| A1 | st1a/text_80127AE4 | `func_801284E0` | 656 | 4 | MATCH |
| A1 | st0c/text | `func_80102568` | 884 | 1 | MATCH |
| A2 | st0e/text_80109094 | `func_80109C8C` | 116 | 3 | MATCH |
| A2 | st03/text_80111524 | `func_801132F8` | 180 | 3 | MATCH |
| A2 | st19/text_8010B7F4 | `func_8010D804` | 208 | 1 | MATCH |
| A2 | st12/text | `func_801017AC` | 292 | 1 | MATCH |
| A2 | st0c/text_80105868 | `func_80108CDC` | 452 | 1 | MATCH |
| A, main | main/game_80064060 | `Card_choose_card` | 312 | 1 | MATCH (with `#include "ovl/stgrec.h"` added) |
| A, main | main/game_80064060 | `func_80066F40` | 564 | 3 | MATCH (same) |

**Full pass:** the rewriter ran over all 349 all-A functions (653 sites): 319 `MATCH`, 21 same as baseline, 9 skipped by rewriter limits (6 complex base expressions, 2 MATRIX, 1 cast base).
By hand: `func_8010F600` (MATRIX) MATCH, `func_800D8F50` (MATRIX) same as baseline, `func_801005F4` (cast base) MATCH. The 6 complex-base functions are unmeasured.

**Expected to stay MATCHING: all of them.** Confidence is high, and it comes from the full pass rather than the 12 samples, which alone would only bound the failure rate near 22%. With a constant value the macro folds to the same store.
Limits of this result: no linked `make check` with the edits applied, no PC build of the rewritten functions, and the 156 A sites in mixed functions were not run.

### Class A-neg, 5 functions

The macro with an unsigned literal: `func_80105F14`, `func_8010EAB4`, `func_8010452C`, `func_80113AF4` MATCH; `func_8010B838` same as baseline (22 lines, score 110).

### Class B, all 7 functions (the brief asked for 10; only 7 exist)

| Function | Form tried | Result |
|---|---|---|
| st1b `func_80109084`, `func_801090D0`, `func_80109228`, `func_80109358`, `func_801093EC` | a throwaway typed tail (`u16 flags; u8 pad2[6]; u16 timer`) through `(T *)obj->f4E0` | MATCH, all 5 |
| st1a `func_80116780` | a throwaway typed tail with `u32 f10` | MATCH |
| main `func_80017C30` (7 sites) | a four-field macro over `b4` and `pad5[0..2]` | same as baseline (2 lines) |
| main `func_80017C30` | plain byte stores | 11 lines, 636 B against 612 |

Expect the 6 tail sites to stay MATCHING; they are the whole population. Each is a one-use cast view, which the existing `((StgTabRec *)obj->f4E0)` code in st1b sets as precedent, but a reviewer should confirm it.
`func_80017C30` is class C in practice: `b4` is read as a byte elsewhere, so it cannot become a word field.

### Class C, 5 functions

| Function | Store | Plain field stores | Four-field macro (needs a ruling) | Existing typed view (`StgStepHdl`) |
|---|---|---|---|---|
| st05 `func_80101330` | word 0 over `f0C..f0F` | 4 lines, 188 B against 176 | MATCH | 2 lines, 172 B against 176 |
| st05 `func_80124CAC` | word 0 over `fA4..fA7` | 4 lines, 392 B against 380 | MATCH | MATCH |
| st05 `func_80102BDC` | `PS1_A(...)` over `fA4..fA7` | none written | no macro form | MATCH |
| main `Island_map_reset` | word 0 over `step` and `spare1[3]` | 14 lines, 88 B against 64 | same as baseline (6 lines) | none exists |
| main `func_8005E9F8` | primitive colour word, `poly->r0` | 8 lines, 192 B against 176 | MATCH | none exists |

Plain fields: 0 of 4. A named macro: 4 of 4, by construction, since it is the same store. A view: 2 of 3, and its one miss shows that a typed view is not always the same to the compiler as the cast it replaces.
From these, plain C keeps nothing: **without a ruling, expect every C function to leave MATCHING.**

### Class E, 4 functions (not requested; added because the class is large)

| Function | Form | Result |
|---|---|---|
| st00 `func_801133B4` (`f44 = v`) | macro with `v & 0xFFFF`, `(u32)v >> 16` | 12 lines, 168 B against 152 |
| st00 `func_8011308C` (`f44 = y << 16`) | macro with low 0, high `y` | MATCH |
| st00 `func_80104864` (`+0x34A = rand()`) | a `u16` local, then the byte-pair macro | MATCH |
| st00 `func_80112C84` (`f44 += K`) | throwaway word view | MATCH |
| st00 `func_801133B4` | throwaway word view | MATCH |

The two macro matches do not settle the honesty question: naming a 16.16 value's halves, or adding a local to split `rand()`, may be devices themselves. A throwaway view over `StgRec` is a listed device (an overlapping or fake record view).

## Step 3: cost and splitting

**Sweep A (809 sites), about 4 to 6 lane-hours for one lane:** harden the rewriter (comment and base-expression cases), rewrite, update the comments that describe each cast, `make check` per batch, the lints and the review fixes.
**B (6 tail sites), 1 to 2 lane-hours.** The figures are my judgement from this session; compiles took 0 to 1 s per file. A-neg adds under an hour once ruled.

Before the sweep, one piece of header work: the macros are in `include/ovl/stgrec.h`, while main's 25 A1 sites need them too. The samples compiled with that header included, but a shared header is the cleaner home. That is a separate commit.

For several lanes, split by file: the top 30 of the 135 files hold 712 of the 1262 sites.

| File | Sites | Functions | A1+A2 | A-neg | B | C (all) | E |
|---|---|---|---|---|---|---|---|
| `ovl/st05/text_8011A194.c` | 65 | 35 | 50 | 0 | 0 | 3 | 12 |
| `ovl/st05/text.c` | 43 | 15 | 34 | 0 | 0 | 9 | 0 |
| `ovl/st08/text_8010B248.c` | 37 | 15 | 31 | 0 | 0 | 0 | 6 |
| `ovl/st0b/text_8010A110.c` | 36 | 19 | 20 | 0 | 0 | 3 | 13 |
| `ovl/st0e/text_8010148C.c` | 28 | 11 | 25 | 0 | 0 | 1 | 2 |
| `ovl/st09/text.c` | 27 | 15 | 19 | 0 | 0 | 0 | 8 |
| `ovl/st19/text_8010B7F4.c` | 26 | 12 | 21 | 0 | 0 | 0 | 5 |
| `main/game_80064060.c` | 25 | 8 | 25 | 0 | 0 | 0 | 0 |
| `ovl/st10/text_8010C1E8.c` | 25 | 9 | 17 | 1 | 0 | 0 | 7 |
| `ovl/st05/text_801060D4.c` | 24 | 10 | 19 | 2 | 0 | 2 | 1 |
| `ovl/st06/text_80117290.c` | 24 | 15 | 12 | 0 | 0 | 6 | 6 |
| `ovl/st03/text_801048E0.c` | 23 | 9 | 21 | 2 | 0 | 0 | 0 |
| `ovl/st03/text_8010EC54.c` | 22 | 10 | 16 | 0 | 0 | 0 | 6 |
| `ovl/st09/text_8010A13C.c` | 22 | 10 | 17 | 0 | 0 | 0 | 5 |
| `ovl/st0c/text_80109B1C.c` | 22 | 9 | 12 | 1 | 0 | 0 | 9 |
| `ovl/st00/text_80111718.c` | 21 | 19 | 5 | 0 | 0 | 2 | 14 |
| `ovl/st1d/text_801033E4.c` | 21 | 9 | 13 | 0 | 0 | 0 | 8 |
| `ovl/st14/text_801011D4.c` | 20 | 12 | 17 | 0 | 0 | 0 | 3 |
| `ovl/st10/text_80108C68.c` | 19 | 14 | 8 | 0 | 0 | 0 | 11 |
| `ovl/st17/text_8010C36C.c` | 19 | 10 | 10 | 1 | 0 | 0 | 8 |
| `ovl/st1a/text_80124060.c` | 18 | 15 | 16 | 0 | 0 | 0 | 2 |
| `ovl/st00/text_80106B10.c` | 17 | 7 | 17 | 0 | 0 | 0 | 0 |
| `ovl/st08/text_801077AC.c` | 17 | 9 | 10 | 1 | 0 | 0 | 6 |
| `ovl/st0d/text_80104C9C.c` | 17 | 6 | 13 | 0 | 0 | 0 | 4 |
| `ovl/st00/text_8010A9C8.c` | 16 | 9 | 14 | 0 | 0 | 0 | 2 |
| `ovl/st03/text_80111524.c` | 16 | 7 | 16 | 0 | 0 | 0 | 0 |
| `ovl/st04/text_801094D8.c` | 16 | 5 | 12 | 0 | 0 | 0 | 4 |
| `ovl/st19/text_80107898.c` | 16 | 9 | 7 | 0 | 0 | 0 | 9 |
| `ovl/st09/text_801059D4.c` | 15 | 10 | 13 | 0 | 0 | 0 | 2 |
| `ovl/st11/text_80107EF8.c` | 15 | 7 | 10 | 1 | 0 | 0 | 4 |
