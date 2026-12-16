# m7-f060fm1: F060 main `Stage_idx_apply_choices` (1068 B), the pair read and the register rotation

Task m7-f060fm1 r1 (2026-12-07, lane `swfix`). The function stays **FUNCTIONAL**; its committed body is not changed.

**Result.** No byte-identical form exists inside the brief's limits (one device, the `PS1_GET_BYTE_PAIR_HALF` request read, and
the plain `IdxRecord .d` store). The cause of the register rotation is now known in figures, and six byte-identical forms were
found that need two more things the brief does not admit (below, "Byte-identical forms"). They are recorded here, not committed.

All figures are `tools/diff.py Stage_idx_apply_choices` differing lines on the linked build (the body compiled without its
`#ifdef NON_MATCHING` guard), measured in MJS jobs. 66 forms, about 70 minutes; no permuter run (the cause was found by
reading cc1's own allocation figures, so a random search had nothing left to find).

## The cause: global allocation priority of the three loop counters

cc1 (2.7.2) gives the saved registers out in the order of each pseudo's priority, `floor(log2(refs)) * refs / live length`,
where `refs` counts every use and set weighted by the loop depth it stands at (1 outside loops, +1 per `for`/`while`/`do`
around it) and `live length` is the number of instructions it is live over. The figures come from cc1's `-dl`/`-dg` dumps of
the function (MJS `261207-033701-363787`, `261207-034406-d063a0`).

The target's registers say: the table loops' innermost counter and the walk's block counter are one variable (`k`, `$s3`),
the table's middle counter and the walk's slot counter are one variable (`j`, `$s4`), the table's outer counter (`i`, `$s5`)
is used nowhere else, and the key row cursor (`$s2`) comes before all three. A counter of the walk that were a variable of
its own would cross no call and take a free temporary register, so the reuse is certain. With that mapping (`k` outer, `j`
inner in the walk) every plain form gives:

| pseudo | refs | live length | priority | target order | plain forms' order |
|---|---|---|---|---|---|
| key row cursor | 11 | 18 | 1.83 | 1st (`$s2`) | 1st |
| `k` (table inner + walk blocks) | 26 | 113 | 0.920 | 2nd (`$s3`) | 4th (`$s5`) |
| `j` (table middle + walk slots) | 28 | 106 | 1.057 | 3rd (`$s4`) | 2nd (`$s3`) |
| `i` (table outer) | 9 | 27 | 1.000 | 4th (`$s5`) | 3rd (`$s4`) |

The target needs `k` above `j` above `i`: with the other figures as they are, `k` needs **30 weighted references or more**
(120 / 113 = 1.062 against `j`'s 1.057), four more than any plain form gives. `k`'s 26 are: the table loop 15 (set 3, `k++` 8,
test 4) and the walk 11 (set 1, `k >> 4` 2, the copy into the record counter 2, `k += 16` 4, test 2). Every one of them is in
the target's code; nothing else in the target reads `k`.

26 structural rewrites leave all three figures unchanged to the digit (do/while and while loops for either walk loop and
for the table loops, `continue`, an if chain for the `switch`, `goto` for the early return, `j + k` for `k + j`,
`j << 1`, `base` set before the stage 6 block: MJS `261207-034406-d063a0`). Only something that changes the loop depth
`k`'s references stand at, or the length `j` and `i` are live over, moves the order, and no plain C was found that does
either. The mapping `i` outer, `j` inner (the committed body's, 12 lines) is the lowest plain count only because it leaves
`k` unshared (15 refs over 13 instructions); it can never match, the walk's block counter being `$s5` there.

## The halfword store

The target keeps the address of record 0's halfword (`IdxRecord .d`) in a register ahead of both walk loops and adds the
record offset to it. The plain `.d` store (`((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].d = v`) addresses each store through
the literal and the index register instead: 76 lines, 1084 B. The same through a `const` record pointer local or through
`(IDX + (k + j))->d` gives the same 76 lines. Two cast-free forms give exactly the committed cast store's code:

- `(&((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].d)[(k + j) * 6] = v;` (the address of record 0's `.d`, indexed in halfwords);
- `u16 *const status = &((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].d;` then `status[(k + j) * 6] = v;` (the [M10] named
  constant local: the target does keep this constant in its own register ahead of the loops).

Both index past record 0 by a stride of six halfwords (C7's "across record boundaries"), without a byte cast. Whether either
counts as the "honest `.d` store" is not for a coder to decide: question 2 below.

## Byte-identical forms (not committed)

`do { S; } while (0);` puts a pair of loop notes around `S`, so flow weights the references inside it one deeper while the
code stays the same. Four more weighted references for `k`, placed where nothing else is weighted with them, give a linked
**MATCH** (MJS `261207-041046-203c5a`, all six):

| form | request read | halfword store | wrapper | result |
|---|---|---|---|---|
| `y-ll-cast` | pair macro | byte-offset cast (refused) | walk: `do { do { k += 16; } while (0); } while (0);` | MATCH |
| `y-ll-fld` | pair macro | `(&IDX[0].d)[(k + j) * 6]` | the same | MATCH |
| `y-ll-u16c` | pair macro | `status[(k + j) * 6]`, `u16 *const status` | the same | MATCH |
| `y-l-ti2-cast` | pair macro | byte-offset cast (refused) | walk: `do { k += 16; } while (0);`, table: `do { do { k = 0; } while (0); } while (0);` | MATCH |
| `y-l-ti2-fld` | pair macro | `(&IDX[0].d)[(k + j) * 6]` | the same | MATCH |
| `y-l-ti2-u16c` | pair macro | `status[(k + j) * 6]`, `u16 *const status` | the same | MATCH |

The smallest, `y-ll-fld`, differs from the committed body in: the request test
`if (PS1_GET_BYTE_PAIR_HALF(Stage_downtown_setup_request[0], Stage_city_hall_setup_request[0]) != 0)`; `s32 grp, stage, i, j, k;` (`grp` first: the two spill
slots); the walk on `k` (blocks) and `j` (slots) with the record number `k + j`; the three halfword stores as above; and the
walk's outer loop written

```c
    for (k = 0; k < 0x800;) {
        bits = base[k >> 4];
        for (j = 0; j < 16; j++) {
            ...
        }
        do {
            do {
                k += 16;
            } while (0);
        } while (0);
    }
```

That wrapper is a scheduling device ([M1]; class `F1` in [P3] is the one-statement `do { S; } while (0);`, here used twice,
one inside the other). The brief admits one device, the pair read, so nothing of the body was committed ([C22]). Wrappers at
other places do not work: around the table's innermost loop the weights of the two table cursors move too (26 lines), around
`bits = base[k >> 4]` the `base` pointer's weight moves (8 lines), around the walk's `k = 0` the hoisted constants move
(9 to 16 lines), around the table's `k++` the increment leaves the call's delay slot (3 lines); a single wrapper around
`k += 16` alone gives 28 references (24 lines), with the table's `k = 0` wrapped once as well 29.

## Questions for the user (through the orchestrator)

1. **F060-Q1.** May `Stage_idx_apply_choices` go FAKEMATCH with the doubled `do { do { k += 16; } while (0); } while (0);`
   beside the pair read (`FAKEMATCH(ps1-split, F1, edited body)`)? (a) yes, as `y-ll-*`; (b) no: it stays FUNCTIONAL for good
   (the cause is the original's unknown loop-depth weighting, no plain form reaches it). Recommendation: (b) unless a doubled
   F1 is acceptable as a class, since nothing in the game's logic explains it.
2. **F060-Q2** (only if Q1 is (a)). Which halfword store: (a) `(&IDX[0].d)[(k + j) * 6]`, (b) the [M10] constant local
   `u16 *const status`, (c) neither (then no match: the plain `.d` store is 76 lines).

## Forms measured (differing lines; size when not 1068 B)

MJS `261207-031501-60a2f8` (pair read, `grp, stage` order unless said; `XY` = walk outer `X`, inner `Y`):
- cast store, `ij` 12; `ik` 16; `ji` 19; `jk` 21; `ki` 23; `kj` 24.
- `kj`, store `(&IDX[0].d)[...]` 24; `u16 *const status` 24; plain `.d` 76 (1084 B); `(IDX + n)->d` 76 (1084 B);
  `IdxRecord *const idx` 76 (1084 B).
- `kj` cast, declaration `k, j, i` 24; `stage, grp` 28; a record counter of its own (`n = k`, `n++`) 91 (984 B).

MJS `261207-034406-d063a0` (cast store; each for `kj` and for `ij`; figures `kj` / `ij`):
- base 24 / 12; outer do-while 24 / 12; inner do-while 24 / 12; both do-while 24 / 12; both while 24 / 12.
- table loops as do-while 24 / 12; the table's `k` loop alone as do-while 24 / 12.
- `continue` for record 0: 24 / 12; `goto out` for the early return 24 / 12; `j + k` 24 / 12; `j << 1` 24 / 12.
- an if chain for the `switch` 48 / 37 (1056 B); `base` set before the stage 6 block 64 / 52.

MJS `261207-035711-782932` (`kj`, one wrapper around the table's innermost loop):
- wrapper around the `for (k ...)` statement: cast 26; `(&IDX[0].d)[...]` 26; `status` 26; plain `.d` 78 (1084 B).
- `k = 0` outside that wrapper 26; wrapper around the loop's body statement only 26 (score 365).

MJS `261207-040403-ab8921` (`kj`, cast unless said; walk wrappers: I = `k = 0`, B = `bits = ...`, L = `k += 16`; T = the
table's `k = 0`):
- I+B+L: cast 16; `(&IDX[0].d)[...]` 16; `status` 16. I+B+L+T 16. B+L+T 8. I+L+T 9. L alone 24. The walk as do-while with
  no wrapper 24.

MJS `261207-040733-c02dd7` (`kj`; `Tinc` = wrapper around the table's `k++`):
- L+Tinc: cast 3; `(&IDX[0].d)[...]` 3; `status` 3; with a `for` outer loop 3. L+T+Tinc 3. T+Tinc 22.

MJS `261207-041046-203c5a`: the six MATCH forms above.

Harness and dump runs with no form of their own: `261207-032107-24ead6`, `261207-032527-fcbf9c` (dump filter empty),
`261207-033701-363787` (first allocation figures, `kj`), `261207-035307-33b8f3` (the RTL lines of the three counters).

## Carried
- The earlier logs' "register allocation only" is this priority order; a later attempt should start from the table above,
  not from another permuter run (`docs/hard/hard-m7-permsweep4.md:70` reached 745).
- The committed body's comment ("no read macro on this branch yet") is stale since [M36]; left as it is (the body was not
  to be edited without a match).
