# m7-nearobjshape1 r1: `Nearobj_pick_screen_centre` (F117), hand forms seeded from the cc1 2.6.3 Da/32u shape

Task m7-nearobjshape1 r1 (lane lane6, 2026-12-16, BASE `662149c504`). Seed: tailtool1's compiler matrix
(`docs/hard/hard-m7-tailtool1.md`, ranked trial 14: cell Da/32u, cc1 2.6.3-psx, aspsx 2.56, -G32, unsigned char, 355 -> 327 on
its equal-offset metric). Method: `docs/hard/hard-m7-clsring1.md`. Earlier forms: `docs/hard/hard-m7-nearobj1.md` (not repeated
here) and the logs `grep -l Nearobj_pick_screen_centre docs/hard/hard-m7-*.md` names. No asm, no bytes.

Figures are `tools/diff.py Nearobj_pick_screen_centre --nonmatching --unit main/nearobj_collide --by-name` in MJS (differing
lines, built / expected bytes 1,444, score). Each form is a whole replacement of the function's region (its externs to `#undef ABS`).

## Result

Committed `e561827409` (+ `[sym]` rename `a019393a67`): **40 lines, 1,444 B (the exact size), score 390**, against the BASE
body's 167 lines, 1,420 B, score 7,361. It is m7-nearobj1's best rule-clean form `04_w2_pad_idxA_ps1ops` (4 real lines: cc1 sets
s1/s0 before s6/s7/s3 in the record's set-up; the other 36 are symbol-name and jump-offset lines that `--nonmatching --by-name`
always shows). No match; F117 stays FUNCTIONAL (its body is PC-only, so the frame-pad and D7 devices it keeps decide nothing).
Permuter (two jobs, below): no gain.

**Two recipes, two counts.** The trials above and below build only the function's expected object
(`ninja expected/us/main/src/main/nearobj_collide.c.o`, then `--by-name`). After a full build (`make expected && ninja`) the
same body counts **56 lines, score 470** (by address and by name alike), BASE **173 lines, score 7,271**: the full link
resolves more symbol and jump-target lines, so the gap between the recipes is constant noise, not code. Measured at the tip
`edabdafa4f` in `261216-130537-bfeaa1` (40 / 56) and at BASE `662149c504` in `261216-130540-cc619e` (167 / 173); an earlier
BASE job `261216-123804-72ed2c` was lost (farm unreachable, 902 s). The extentlint fix `edabdafa4f` (PL_WORK view by `->`,
`u32` class shift, PS1-layout tags) left both counts unchanged. The source comment cites the full-build count.

## Step 1: the Da/32u cell is not a better shape

| MJS job | Body | Pa/32u (project compiler) | Da/32u (cc1 2.6.3-psx) |
|---|---|---|---|
| `261216-091913-829878` | BASE body | 167 lines, 1,420 B, 7,361 | 158 lines, 1,416 B, 7,416 |
| `261216-093245-9dd354` | f04 (= nearobj1 `04_w2_pad_idxA_ps1ops`) | 40 lines, 1,444 B, 390 | 90 lines, 1,444 B, 1,830 |

(`261216-091913-829878`'s f04 rows failed to compile: my form text had an `incompatible types` assignment, fixed for the next job.)

Side by side (target lines marked in one diff and clean in the other): on the BASE body the 2.6.3 output gets 11 target lines
right that the project compiler gets wrong, all in one place: the scratch-register choice (t7 against t8) of the GTE rotation /
translation load block (`gte_ctc2_rt` / `gte_ctc2_tr` from the scratchpad), plus one address add. That is a temporary picked by
the macro's register pressure, not an allocation or order the C can copy, and f04 already gets it right under the project
compiler. On f04, 2.6.3 gets no target line right that the project compiler misses and 47 more lines wrong. As in clsring1,
tailtool1's gain is its equal-offset metric, not a closer shape.

## Step 2: hand forms for the project compiler

All variants are f04 with the named change (project compiler).

| MJS job | Form | Lines | Size (B) | Score |
|---|---|---|---|---|
| `261216-093245-9dd354` | f05 (form text not kept: the trial file was overwritten by the next batch) | 87 | 1,424 | 3,265 |
| | f06 (form text not kept) | 43 | 1,440 | 500 |
| | f07 (form text not kept) | 60 | 1,444 | 544 |
| `261216-094629-779bc2` | f08: top-tested `while` | 54 | 1,440 | 925 |
| | f09: one `for` with both steps | 54 | 1,440 | 925 |
| | f10: `off = 0` before `flp =` | 56 | 1,444 | 615 |
| | f11: flp/off set before the mode test | 40 | 1,444 | 630 |
| | f12: `mode = 0;` then `if` | 49 | 1,444 | 445 |
| | f13: initialisers in the declarations | 63 | 1,444 | 1,007 |
| | f14: f09 with `off` first | 56 | 1,440 | 930 |
| | f15: `for (;;)` with a `break` test | 40 | 1,444 | 390 (same code as f04) |
| `261216-100037-4ced80` | g01/g04/g05/g08/g09: `for (i = 0; i < 1; i++)` over `D_800B51B0` (byte index, pointer-plus, typed cast index, `i == 0`, mixed) | 83 | 1,400 | 3,122 |
| | g02/g10: the same with `s32 i` | 98 | 1,412 | 3,487 |
| | g03: g01 with a flag pointer set at the loop top | 48 | 1,428 | 1,485 |
| | g06: `off` loop over `&D_800B51B0[off]` | 43 | 1,432 | 1,145 |
| | g07: reference only, the refused `__asm__` alias extern (nearobj1's `16_for_u32_plarr`) | 36 | 1,444 | 180 |

g07 confirms the 0-real-diff shape: the only difference from f04 is how the player record's address is formed (a typed
array of PL_WORK at D_800B51B0 indexed by a `u32 i` loop). Every rule-clean spelling over `extern u8 D_800B51B0[]`
(g01-g06) loses the loop's shape; the global retype stays the lever (nearobj1, "Carried lever").

## Step 3: permuter on the committed form

Two searches at `a019393a67` (`tools/permute_farm.py`, MJS, 1,800 s each; preparations `261216-101536-8539a0` plain and
`261216-101540-23dddc` `--type-passes`): plain search `261216-104338-8298f5` base 11,888 -> best 11,276; type-passes search
`261216-104346-da1cc8` base 11,888 -> best 11,392 (permuter scores, not diff.py lines). None of the leading outputs is usable:

- 11,276 (plain): hoists the scratchpad address out of the `include/gte.h` rotation/translation macros into a local and moves
  one GTE `RTPS` command across a statement (outside `include/gte.h`, and a GTE order change).
- 11,278 (plain): deletes the whole per-object projection block (changes behaviour).
- 11,392 (type-passes): reuses `bestB` as the second index (drops `idxB`: changes behaviour), reorders two `gte_ctc2` loads
  and hoists the scratchpad address as above.

No rule-clean, behaviour-preserving gain: the committed f04 form stays.

## Carried

- The lever stays nearobj1's: retype `D_800B51B0` to `extern PL_WORK D_800B51B0[]` in its own struct-work task (every unit's
  `make check`); then F117 is the g07 shape without the alias extern.
