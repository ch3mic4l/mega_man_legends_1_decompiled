# m7-lane6gap1 (lane 6, r1): the extern gaps of four main FUNCTIONALs

(Continues `docs/hard/hard-m7-lane6.md` and `docs/hard/hard-m7-lane6big16.md`.) Each of the four functions was logged as "not matchable at `-G32`"
because of a global the asm addresses by `lui` while the C reaches it otherwise. Part 1 measured three ways out. The figures are
`tools/diff.py FUNC --nonmatching` (lines, size) at `18a73367` with only the change named; nothing below is committed except the two MATCHes.

- **(a) `-G0`**: the function compiled at `-G0` (as a probe; a real cut is a D1 gate), with the extern as a scalar of its real type.
- **(b) `-G32`, real size**: the extern declared with its real size (`.extern sym,size`: at most 32 B is `gp_rel`, more is absolute).
- **(c) other**: a maspsx rule or a per-symbol list.

| function | global | before | (a) `-G0` | (b) `-G32` real size | neighbours |
|---|---|---|---|---|---|
| `Chase_step_toward_object` | `Chase_object_probe_vector` (3 words) | 22 lines | 21 lines | **MATCH** with `s32 [3]` | none (the extern has no other user in the file) |
| `func_800364B0` | `Chase_player_probe_vector` (3 words) | 29 lines | 14 lines | **MATCH** with `s32 [3]` | none |
| `Title_draw_backdrop` | `D_80098934` (one word) | 36 lines (984 / 988 B) | 3 lines, score 15: only the relocation names differ, so a match once cut | 13 lines as a scalar (`gp_rel`, the asm is absolute); `[9]` or a struct over it: 36 lines (cc1 keeps the address in a register); a size over 32 B would be false (`Sound_queue_tail` is a symbol of its own) | `D_80098934` has 37 users in main, every access absolute |
| `func_8005ACA8` | `D_80098934` | 78 lines | 64 lines | 64 lines (`gp_rel` scalar) | as above |
| `func_8002EE90` | `Pool_player_in_use` (one word) | 151 lines (153 at `-G0` as before) | 120 lines | 126 lines (`gp_rel` scalar) | `func_8002EA50` in the same file: 90 lines at `-G32`, 86 at `-G0` |

**Why (b) works for two and not for the others.** `Chase_step_toward_object` and `func_800364B0` pass the vector's *address*. With an unsized
`[]` cc1 CSEs the address into a saved register (`s2`); an extern of known size makes it emit `lui`/`addiu` at each use, which is the
asm. The other three *load* a one-word global at each use: cc1 at `-G32` makes that `gp_rel` because the word is 4 bytes, and the asm
uses `lui`/`lw`. No honest declaration of a 4-byte word is absolute at `-G32`, so (b) cannot close them.

**(c), what it would take.**
1. A `-G0` cut per function (D1 gate, as for `func_8001FE38` and the others in `docs/compiler.md`): moves the function into a file of
   its own at `-G0`. `Title_draw_backdrop` matches; `func_8005ACA8` and `func_8002EE90` gain 14 and 31 lines but stay FUNCTIONAL (the
   rest is register allocation and scheduling).
2. A maspsx rule (D1 gate): an absolute access for these words would need evidence from real ASPSX that the original saw them as
   absolute, then a re-measure of all of main (the 37 users of `D_80098934` include functions that MATCH today).
3. A per-symbol absolute list in the maspsx patch: possible, but it states a fact the build cannot check. Not recommended.

Recommendation: keep the real-size form for address-taken vectors (done here). The per-use word loads need the `-G0` cut for
`Title_draw_backdrop`; the other two do not match even then.

## Part 2: lane6big16's list continued

The main FUNCTIONALs by size that no `hard-m7-lane6big*` row covers yet, at most 60 min by hand each, then one farm permuter run
(`tools/permute_farm.py --time 30m`) on the best form. The figures are `tools/diff.py FUNC --nonmatching` scores. "Before" is the committed FUNCTIONAL C,
and "best" is the best form found by hand or by the permuter. The best forms are not committed: each function keeps its FUNCTIONAL C.

| function | size | before | best | residue |
|---|---|---|---|---|
| `Nearobj_pick_nearest` | 928 B | FUNCTIONAL | **MATCH** (457f9b93) | |
| `func_80033A28` | 856 B | FUNCTIONAL | **MATCH** (d6c0ac62) | |
| `func_8004E304` | 388 B | FUNCTIONAL | **MATCH** (918bbf18) | the smallest of the seven box tests that share one head; its form carried over to the siblings below |
| `func_8004E490` | 704 B | 6725 | 235 by hand, 100 permuter | register allocation: x0 and the radius swap registers (`t0`/`t2`); the permuter's form reuses x0's register for the last product |
| `func_8004E750` | 704 B | 6575 | 340 | as `func_8004E490` (mirror image) |
| `func_8004EA10` | 704 B | 6250 | 305 | as `func_8004E490` |
| `func_8004ECD0` | 704 B | 6540 | 430 | as `func_8004E490` |
| `func_8004EF90` | 448 B | 5800 | 1410 by hand, 355 permuter | scheduling: the order of the scratchpad loads and stores around the abs tests |
| `func_8004F150` | 764 B | 9085 | 2590 by hand, 1555 permuter | the head's load order and an extra `move` before the four clamps; the permuter found no shape for either |
| `func_8004FF14` | 724 B | 6106 | 70 by hand and permuter | only the order of two multiplies: the asm computes dx*dz before dx*dx; cc1 schedules dx*dx first whatever the source order (8 orderings tried) |
| `func_800501E8` | 536 B | 3622 | 260 by hand, 95 permuter | case 0's three loads are scheduled in a different order, and three registers rotate (`a0`/`a1`/`v0` against the asm's `a1`/`v1`/`a0`) |
| `func_8001B89C` | 688 B | 4394 | 1265 by hand (`volatile` request pointer, an unsigned `switch`), 720 permuter | the loader's known `-O2` effect (`docs/compiler.md`, "-fno-expensive-optimizations, observed and not adopted"): cc1 keeps `Cd_result`'s address in `s0` across the three `Cd_control_b_retry` calls where the asm rebuilds it each time. Without `volatile` cc1 also merges the two file-table lookups (1865). Under the flag (probe only) this form gives 795; `docs/hard.md` has 162 with another form. Not a new D1 question: the user decided on the flag on 2026-09-30 |
| `Actor_action_step` | 660 B | FUNCTIONAL | **MATCH** (fcdd6233) | the position copies are `SVECTOR` then `VECTOR` struct assignments (the asm's `lwl`/`lwr` then aligned word moves), and the byte pair +9/+0xA is one masked word test |
| `func_80040818` | 724 B | 4169 | 4169 (three hand variants: 4294, 5724, 5489) | an extra saved register (`s3`: frame 0x40 against 0x38) and the arms' scheduling (the scratchpad load, the stores of d, the merged ±1 tail) |
| `func_80033F04` | 696 B | 3563 (780 B) | 3563; 40 lines with one single-member struct per scalar, permuter 180 (`docs/hard-ptrorder.md`, not redone) | an extern effect: the asm reaches every field of the scratch globals (`D_8009857C` matrix, `D_800985FC`..`D_8009864C` vectors) `gp_rel`, at its own address; with the real `MATRIX`/`VECTOR` types each field is `sym+offset`, which the maspsx patch keeps absolute (`lui`/`%lo`, 21 extra instructions; `docs/compiler.md`, "`sym+offset`", an assumption no ASPSX fixture covers). Separate scalars match the addressing but split objects the code also passes whole (`ApplyMatrix(&D_8009857C, ...)`) |
| `func_800371A0` | 672 B | FUNCTIONAL (11050, 328 B) | **MATCH** (af7ff86b) | the three 0x28-byte record copies go through a byte-aligned struct: cc1 then emits the asm's run-time alignment test (an `lwl`/`lwr` loop beside an aligned word loop); a word-aligned struct gives only the aligned loop |
| `Actor_try_weapon_request` | 664 B | FUNCTIONAL | **MATCH** (aa5da965) | the 12-byte row struct for `Weapon_attack_rows` (an unsized byte table indexed * 12 leaves an unused stack slot) and the request narrowed once to an `s16` local |
| `func_80038648` | 588 B | 3763 (628 B) | 395 by hand (permuter 455, only with a duplicated tail) | scheduling at the tail: the asm loads `0x200` into `v1` and all three arguments before the last global stores, ours keeps `0x200` in `v0` behind them (all 24 orders of the four last stores tried). The `gp_rel` store to `D_80098678[0]` needs the extern at its real size (`s32 [4]`); that costs `func_8003A264` one line, so it waits for the match |

**Forms that closed most of the gap** (the same for the whole box-test family, `func_8004E304` to `func_800501E8`):
- abs as a ternary (`d < 0 ? -d : d`), with `s32` temporaries rather than `s16`;
- sign tests inverted to `d <= 0`, with the `else` arm taking the positive value; this alone took `func_800501E8` from 1015 to 545
  and fixed its size (524 against 536 B);
- the switch arms load x before z, and the shared tail does the subtractions once;
- the normal path first: the early-return condition is written as the `if`, and the rest follows it.

Outside the family: a table of fixed-size rows as an array of a struct of that size (`Actor_try_weapon_request`), and record copies as struct
assignments of the record's own alignment (`Actor_action_step`, `func_800371A0`).

**Common cause.** The near misses (below 500) are register allocation and instruction order inside one basic block; no source shape
tried moves them, and nothing points at a compiler setting. The exception is `func_8001B89C`, whose residue is the argument-CSE effect
that `-fno-expensive-optimizations` removes. That flag is an existing, decided item (not adopted, 2026-09-30), so it raises no new
question. One residue is an extern effect: `func_80033F04`'s field accesses are `gp_rel` in the asm and absolute in our build, because
the maspsx patch keeps `sym+offset` on an `.extern` absolute (an assumption, `docs/compiler.md`). A real ASPSX fixture for
`sym+offset` on a small `.extern` would settle it; until then it is one function and raises no D1 question on its own.
