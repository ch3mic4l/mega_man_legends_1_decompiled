# m7-fbmain2: main `Moji_build_window_prims` (F091) and `Hud_draw_weapon_gauge` (F094), fburn levers

BASE `871a454188` (the mml1-1.0 merge was empty: the branch already held it), lane `decomp`, 2026-12-08. Levers from the read-only
prep notes `levers-F091.md` / `levers-F094.md` (fburn, 2026-12-07; not in git). Every figure below is from an MJS job: each batch is a
throwaway commit on the local branch `fbmain2-try` (never merged) holding a splice harness that replaces the function's `NON_MATCHING`
block with one form, then runs `tools/diff.py --nonmatching` on it (score = the tool's score; "lines" = its differing lines). The
batch jobs that name `D_80097F78` add `D_80097F78 = 0x80097F78;` to `config/symbols.us.main.txt` in the job before `make`.

Batch jobs: A 261208-052730-ce41fb, B 261208-052733-12a884, C 261208-054017-9402e0, D 261208-060435-068f7f,
E 261208-061116-ffa668 (also the linked proof below).

## F091 Moji_build_window_prims (556 B, leaf, no frame)

Forms are named flat part (F) + gradient columns (G) + opening (P) + loop pointer (L):
- F0 `Moji_window_colours[colour * 6 + k]` (committed); F1 `entry = colour * 6` after the `|= 2` store and the six splat symbols
  `Moji_window_colours`, `D_80097F6D`..`D_80097F71` indexed by it (L4); F2 typed `MojiWindowColour { u8 rgb0[3], rgb1[3]; }`
  (L4's one-symbol alternative); F3 six symbols indexed by `colour * 6` without the local; F4 `entry` with one symbol.
- G0 the committed `Gradient *gradient = Moji_window_colours + 12`; G1 column 0 `Moji_window_colours[12 + i * 4]`, columns 1-3
  `Moji_window_gradients_col1/7A/7B[i * 4]`; G2 one symbol `u8 D_80097F78[][4]`, `[i][0..3]` (L3 one base); G6 the same as typed
  `MojiGradient { u8 a, b, c, d; }` records; G3 L3 mixed: `D_80097F78[i][0]`, `Moji_window_gradients_col1[i * 4]`, `Moji_window_gradients_col2[i * 4]`,
  `D_80097F78[i][3]`; G5 four flat `u8[]` symbols `[i * 4]`; G7 L3 mixed with row types: `D_80097F78[i][0]`, `Moji_window_gradients_col1[i][0]`,
  `Moji_window_gradients_col2[i][0]`, `D_80097F78[i][3]` (all three `u8 [][4]`); G8 G7 with G6's typed records for columns 0/3; G9 four row symbols
  `D_80097F78..7B[i][0]`.
- P0 the committed opening; P1 `q = p + 0x18` kept for `prim[1]`, `p += 0x30`; P2 `p += 0x30`, `prim[1] = p - 0x18`; P5 `q` with
  `*ptr = q + 0x18`; P6 P1 with the roles of the two names swapped.
- L: the loop's allocation in a loop-local `u32 g` instead of the function's `p`.

| Form | Lines | Score | Bytes | Job |
| --- | --- | --- | --- | --- |
| F0G0 (committed body) | 50 | 2965 | 552 | A |
| F1G0 / F2G0 / F4G0 | 48 | 2850 | 548 | A |
| F3G0 | 50 | 2965 | 552 | A |
| F1G1 / F2G1 / F3G1 | 99 | 5490 | 584 | A |
| F0G2 / F0G6 | 54 | 1035 | 552 | B |
| F1G2, F1G6, F2G2, F2G6, F3G2, F3G6 | 51 | 720 | 548 | B |
| F1G3 (L3 mixed, flat `[i * 4]` for columns 1/2) | 69 | 2805 | 572 | B |
| F1G5 | 99 | 5490 | 584 | B |
| F1G2P1 / F1G2P2 / F1G3P1 | 57 / 57 / 75 | 635 / 850 / 2725 | 548 / 552 / 572 | C |
| F1G7, F1G8, F2G7, F3G7 (L3 mixed, row types) | 48 | 700 | **556** | C |
| F1G7P1, F2G7P1, F3G7P1 / F1G7P2 | 58 / 58 | 640 / 855 | 556 / 560 | C |
| F1G9 | 44 | 570 | 560 | C |
| F1G2P1L | 29 | 385 | 548 | D |
| **F1G7P0L, F1G7P1L, F1G7P5L, F1G7P6L, F2G7P0L, F2G7P1L** | **15** | **75** | 556 | D |
| F1G7P2L / F1G9P0L / F1G9P1L | 26 / 25 / 25 | 290 / 265 / 265 | 560 | D |
| F1G6P0L, F2G2P0L, F2G6P0L, F2G6P1L, F3G6P0L (one base) | 29 | 385 | 548 | E |

The 15 lines of the G7+L forms are all relocation-spelling lines (`i` in the listing: the scratch object names `%hi(Moji_window_gradients_col1)`,
the expected object the raw address). **Linked proof (job E):** F2G7P0L written as plain C (the `#ifdef` removed), the symbol
`D_80097F78` added to the job's symbols file, `ninja`, then `tools/diff.py Moji_build_window_prims`: **MATCH**, and `make check`
green in the same job (exit 0). Not committed: it is L3's mixed form (see the question below).

What the forms show:
- The flat colours: L4 (an index local or a typed 6-byte record) removes the dead address pseudos; F1, F2 and F3 give the same code
  once the loop is right, so the typed F2 is enough.
- The loop's allocation pointer must be its own variable (L): with one `p` for the opening and the loop, `p` is one pseudo live
  across the whole function, which shifts every loop register by one (G7 700 -> 75). The target uses `$v0` for the opening's
  pointer and `$v1` for the loop's.
- The columns: cc1 derives a giv from another only when both share a base symbol. With one base (G2/G6) it forms column 3 and
  derives the other three from it (-1, -2, -3): 548 B. The target forms column 3 (`D_80097F7B`), column 2 (`Moji_window_gradients_col2`) and column 1
  (`Moji_window_gradients_col1`) each from its own `lui/addiu`, and derives only column 0 from column 3 (`addiu a2,t0,-3`). That takes column 0 and
  column 3 through one base and columns 1 and 2 through two other bases, each strength-reduced as a row of 4 (G7). Flat `u8[]`
  bases with `[i * 4]` are not strength-reduced (G3, G5: 572-584 B). L1 (a negative index off `D_80097F7B`) was not tried (out of
  scope).

Landed (`f4b59413dd`): FUNCTIONAL F2G6P0L, the best form without the mixed view: typed `MojiWindowColour` and `MojiGradient`
records, the new symbol `Moji_window_gradients = 0x80097F78` (`config/symbols.us.main.txt`), the loop-local allocation; 29 lines,
score 385, 548 B (from 50 lines, 2965). The PS1 build keeps `INCLUDE_ASM`, so the new symbol only adds a label inside `.sdata`;
`make check` decides that it moves no byte.

**Question F091-Q1 (ruling needed).** The only byte-identical form found reads columns 1 and 2 of the 4x4 gradient table through
`Moji_window_gradients_col1` and `Moji_window_gradients_col2` declared as `u8 [][4]` (rows of 4 that start one and two bytes into the table), and columns 0 and 3
through the table's own symbol at 0x80097F78. Those two symbols are the original's own relocation targets (the target's
`lui/addiu` name them), but the row view of them is an overlapping view of the one table, which [M1] lists as a device ("an
overlapping or fake record view used only for its address"). Options: (a) admit it as MATCHING ([M3]: unsized `[]` externs at
addresses the asm relocates against); (b) a FAKEMATCH class scoped to this function (e.g. `column-view`), functest kept;
(c) keep FUNCTIONAL (the landed F2G6P0L form). Recommendation: (b), because the original's relocations prove that its source
addressed columns 1 and 2 through bases other than column 0's, while the C type of those bases is our reconstruction, not
attested.

## F094 Hud_draw_weapon_gauge (520 B, frame 0x38)

L6 (read only): `config/compilers.yaml` gives main plain `-O2` (no `-fno-schedule-insns`), so the first scheduling pass runs and
the empty load-delay slot after `lb $a0,0x170($s0)` is real evidence, as the note assumed.

Base B0 = frameslot1's 43-line form (`(s16)x` at every call but the last, no `x2`) + fablepass2's defaults in the else arm
(`x = 0x118; y = 0xBE;`). `u` = with the committed `s32 unused[2]` frame slot (its sibling note stands).

| Form | Lines | Score | Bytes | Job |
| --- | --- | --- | --- | --- |
| committed body (`x2`, `x = 0x118` before the if) | 62 | 1338 | 504 | C |
| B0 / B0 with `(u32)i << 3` | 59 | 1043 | 516 | A |
| **B0u** | **41** | **905** | 516 | C |
| L1a/L1b/L1c probes: a real `do { } while (v == 0x7FFF && rec[0] == 0xEE)` around the slot read + table read / the whole lookup / the table read | 89 / 102 / 89 | 2443 / 2963 / 1853 | 544 / 540 / 544 | A |
| L1d probe: the same loop with `i` stepping | 94 | 2608 | 568 | C |
| L3 `static inline` helper (Weapon_get_slot_max_charge's body) / helper before `p` / `p = pl + i * 8` | 58 / 59 / 58 | 1263 / 1043 / 1263 | 516 | A |
| L3a helper reads `D_800B51B0` itself | 57 | 1658 | 524 | A |
| L3b helper with an early `return 0x7FFF` | 64 | 1313 | 516 | A |
| L3c second inline for the fill | 58 | 1263 | 516 | A |
| L3t helper takes the table as a parameter / + `unused` | 58 / 40 | 1263 / 1125 | 516 | C |
| L3u, L3bu, L3cu, L3vu (+ `unused`) | 40 / 46 / 40 / 41 | 1125 / 1175 / 1125 / 905 | 516 | A, C |
| L4a / L4b the lookup written twice through a macro / + `unused` | 73 / 59 / 41 | 2913 / 1043 / 905 | 520 / 516 / 516 | A, C |
| L5a/L5b/L5d `r` before the table read, test on the assignment / L5c the fill computed in the else arm / L5au | 59 / 85 / 41 | 1043 / 2793 / 905 | 516 / 508 / 516 | A, C |
| D1/D4/D5 probes, scope deviation (L2's shape, outside the brief; orchestrator accepted 2026-12-08 as measurement only; not a candidate form; further L2 work needs the user's ruling): `do { } while (0)` around the lookup to the end / around the lookup / `for (;;) { ...; break; }` to the end | 33 | 705 | 516 | D |
| D2/D6 probes, scope deviation (L2's shape, outside the brief; orchestrator accepted 2026-12-08 as measurement only; not a candidate form; further L2 work needs the user's ruling): the same ending before the last call | 43 | 1770 | 516 | D |

What the forms show:
- B0u matches everything but the lookup block: the target loads the table address into `$a2` and 0x7FFF into `$a3` right after the
  first call, before `lb $a0,0x170($s0)`, and indexes the table with `addu $v1,$v1,$a2`; every form here folds the address into
  `%lo(Weapon_slot_stat_tables)($at)` and loads 0x7FFF at the compare.
- L1: a real loop around the table read hoists `li 0x7FFF` to exactly the target's place (L1c: `li a2,0x7fff` then `lb a0,0x170`),
  but also moves the slot and table loads out of the loop with it, and never puts the table address in a register. The target's
  slot read stays after the constants, which fits a loop whose body also holds a call (memory loads cannot move past it) better
  than a lookup-only loop.
- Permitted diagnostics: the brief authorized L1 alone as a diagnostic (L1a-L1d above, jobs A and C). The D probes (D1/D2/D4/D5/D6,
  job D, MJS 261208-060435-068f7f) have L2's shape, which the brief put out of scope pending a user ruling: they are a disclosed scope
  deviation, not an authorized diagnostic. The orchestrator accepted them on 2026-12-08 as measurements only; they are not candidate
  forms, no L2 form is in the landed code, and any further L2 work needs the user's ruling.
- What the D measurements show (kept as evidence only): the one-pass loops hoist neither constant; gcc 2.7 drops the loop of a
  `while (0)` / `break`-only body before loop optimisation. This is no basis for skipping the ruling: L2 stays out of scope.
- L3 (inline helper), L4 (double read) and L5 (order) leave the lookup as it is: none changes the address folding.

Landed (`332f563db7`): FUNCTIONAL B0u, 41 lines, score 905, 516 B in its batch (39 lines, score 895 as measured at `f4b59413dd`, MJS 261208-061640-c27bb9; from 62 lines, 1338, 504 B).

## Permuter

From the landed bodies at `f4b59413dd`, `tools/permute.sh FUNC --unit main/game_800485E4 --time 30m --cores 8` (MJS, portable search):
- F094: preparation 261208-061645-a98035, search 261208-063326-f6376b; permuter base 782, best 387 with `extern volatile` on
  `Weapon_slot_stat_tables` plus a one-use local `u32 *new_var = Weapon_slot_stat_tables` set before the `rec[0xD]` test (refused: `volatile` for the scheduler
  and an address held across a call, [P13]); 713 with the same local alone (refused, the same reason; frameslot1's function-top
  `tbls` form). The other hits (717-757) rewrite the lookup in ways no better. Nothing committable.
- F091: preparation 261208-061648-26bc88, search 261208-063335-3f6cef; permuter base 386, no output better than the start.
