# st1d St1d_step_burst_then_fade, 0x80102B54 (520 bytes): Ca/0u shape to plain C (m7-st1dburstshape1)

tailtool1 rank 9 (`hard-m7-tailtool1.md`) put cell Ca/0u (cc1 2.7.2-cdk, aspsx 2.56, -G 0) one line closer than the project
compiler. The project compiler stays as it is (gate D1); the cell was only a shape to read. Counts below are `tools/diff.py
St1d_step_burst_then_fade --nonmatching --by-name` lines (a trial driver swaps the `#ifdef NON_MATCHING` body per variant;
scratch only, not committed). Every run is an MJS job.

## Step 1: the cell against the project compiler (BASE body, rev 8ecfb09860, MJS 261216-165009-39f1aa)

| Body | Compiler | Lines | Bytes |
| --- | --- | ---: | ---: |
| BASE (`row_index` u32, `rec + 0x180 + i*8`) | project 2.7.2-psx | 42 | 512 / 520 |
| BASE | Ca/0u 2.7.2-cdk | 86 | 476 / 520 |

(MJS 261216-163629-bcc2c7, the first try, built no expected objects; rerun as above.)

What the target does that neither compiler does with the BASE C:

- The row offset `(f52 & 7) * 10` is computed **twice** (target words at 0x2938-0x2950: `sll/addu/sll` into v1 for
  the `.idx` read, then again into v0 for the `.pos` copy). Both compilers share one copy (CSE), three instructions short; the
  project build makes up part of that elsewhere (net 8 B short), Ca does not (44 B short).
- The spawn point is read as `lhu 0x180(a0)` with `a0 = rec + i*8` (the 0x180 folded into the load); the project build adds
  0x180 into the base and loads at 0/2/4.
- Ca/0u differs in other ways that do not help: a 0x20 frame (target 0x28), s0/s1 swapped, the `move v1,v0` copy of
  the counter dropped. Nothing Ca does is closer in the parts that matter; its one-line lead in tailtool1 is noise.
- The st0b burst match (`hard-m7-st0bburstshape1.md`) also came from reading the row twice instead of keeping a pointer.

## Step 2: hand forms (project compiler)

| Form | Change against BASE | Lines | Bytes | MJS |
| --- | --- | ---: | ---: | --- |
| 00base | BASE | 42 | 512 | 261216-165009-39f1aa |
| 02c2only | case-2 store order only | 36 | 512 | same |
| 03c2pt .. 10posptr | point offset forms, mask/state forms (8 variants) | 26 each | 508 | same |
| **01fm40** | `.idx` read with `[sub->f52 & 7]` before a separate `u8 row_index = sub->f52 & 7` (the second row computation), point address `rec + i * sizeof(SVECTOR) + 0x180`, `f00 &= 0xFD; state++` | **8** | **520** | same |
| 11u16 | 01fm40 with a u16 row byte | 8 | 520 | same |
| 20fm40, 22comma | case-2 spellings | 8 | 520 | 261216-165912-ac08c0 |
| 21swap, 25comma2, 26bit | case-2 spellings | 14 | 520 | same |
| 23plus, 24full | case-2 spellings | 12 | 520 | same |
| 30pair .. 40tempsrev | case-2 temporaries, pointer, comma, casts (11 variants) | 12 or 14 | 520 | 261216-170835-3218f4 |
| 41stp1 | `u8 st = state + 1; f00 &= 0xFD; state = st;` | 8 | 520 | same |
| 50s32temps, 52stv, 53u32st, 54neg, 55int | s32/u32 temporaries, `~0x2` | 12 each | 520 | 261216-173710-8fc10b |
| 51flfirst | `u8 fl = f00 & 0xFD; state++; f00 = fl;` | 15 | 520 | same |
| 60base, 61brk, 62not, 63alias, 68tlocal, 71ptrs, 72volfl | 01fm40; `break` early, `!Fade_timer`, an alias pointer, the timer in a local, pointers to both fields, both values in locals | 8 each | 520 | 261216-185049-5eb370 (rev 9e536563a4) |
| 64assign, 65pluseq, 66both, 67stfirst, 70s32st, 73brkst | `x = x op y` spellings, `+= 1`, `state` read first, s32 state | 12 each | 520 | same |
| 69dowhile | the `f00` store in a `do {} while (0)` | 19 | 512 | same |

01fm40 is committed (b54d825ab9): FUNCTIONAL, 42 -> 8 lines, at the exact 520 B. The 8 left are one register swap in case
2: the target loads `state` into v1 and `f00` into v0 and stores `f00` first with the `state` store in the jump's delay
slot; every C order tried gives the swapped pair (v0 state, v1 f00), or 12-15 lines when the stores reorder.

## Step 2b: permuter

Run 1 at da0c6467b0 (bfc2e5b799's body; that commit only parenthesises `(sizeof(SVECTOR))`, which the permuter's
pycparser import otherwise read as a cast, `conversion to non-scalar type requested`: MJS 261216-174756-58bb70 /
261216-180624-01d46f): preparation 261216-181030-86ce94 (start score 40, both linked checks MATCH), search
261216-181149-4e8caa (30 min, 4 cores): no improvement, best 40 (only ties of the start, output-40-1 and output-40-2).

Run 2: seeded with the 41stp1 case-2 form (`u8 st = state + 1; f00 &= 0xFD; state = st;`) so the search starts elsewhere (rev d218de0af5): preparation 261216-190530-eabcfe (start score 40, same as run 1), search
261216-191754-79924a (30 min, 4 cores, 55,703 iterations): no improvement, best 40 (13,286 ties of the start, next 42).

## Result

No match. The committed body (b54d825ab9, kept by bfc2e5b799) stays FUNCTIONAL at the exact 520 B with 8 differing lines, down
from 42: one v0/v1 swap of the `f00`/`state` pair in case 2. The Ca/0u cell gave no usable shape; the gain came from the st0b
precedent (the row computed twice). Next idea for a later try: the swap looks like a register-allocation tie on the two loads of
the same record; a form that makes `f00`'s pseudo live longer (used after the `state` store) may flip it.
